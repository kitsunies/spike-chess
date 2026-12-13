//! Lock-free shared Transposition Table using Hyatt XOR-key verification.
//! Supports zero-contention Lazy SMP multi-threading across any number of cores.

use crate::types::Move;
use std::sync::atomic::{AtomicU64, Ordering};

pub const BOUND_NONE: u8 = 0;
pub const BOUND_EXACT: u8 = 1;
pub const BOUND_LOWER: u8 = 2; // Beta cutoff (fail-high)
pub const BOUND_UPPER: u8 = 3; // Alpha fail-low

pub const MATE_SCORE: i32 = 30_000;
pub const MATE_THRESHOLD: i32 = 29_000;

#[derive(Copy, Clone, Default)]
pub struct TTEntry {
    pub best_move: Move,
    pub score: i16,
    pub static_eval: i16,
    pub depth: u8,
    pub bound: u8,
    pub age: u8,
}

#[inline(always)]
fn pack_data(best_move: Move, score: i16, static_eval: i16, depth: u8, bound: u8, age: u8) -> u64 {
    let m = best_move.0 as u64;
    let s = (score as u16) as u64;
    let e = (static_eval as u16) as u64;
    let d = depth as u64;
    let ba = ((bound & 3) | ((age & 63) << 2)) as u64;
    m | (s << 16) | (e << 32) | (d << 48) | (ba << 56)
}

#[inline(always)]
fn unpack_data(data: u64) -> TTEntry {
    let best_move = Move((data & 0xFFFF) as u16);
    let score = ((data >> 16) & 0xFFFF) as u16 as i16;
    let static_eval = ((data >> 32) & 0xFFFF) as u16 as i16;
    let depth = ((data >> 48) & 0xFF) as u8;
    let ba = ((data >> 56) & 0xFF) as u8;
    TTEntry {
        best_move,
        score,
        static_eval,
        depth,
        bound: ba & 3,
        age: ba >> 2,
    }
}

#[repr(C, align(16))]
struct AtomicTTSlot {
    key_xor_data: AtomicU64,
    data: AtomicU64,
}

pub struct TranspositionTable {
    entries: Vec<AtomicTTSlot>,
    mask: usize,
    age: std::sync::atomic::AtomicU8,
}

impl TranspositionTable {
    pub fn new_mb(mb: usize) -> Self {
        let bytes = mb.max(1) * 1024 * 1024;
        let entry_size = std::mem::size_of::<AtomicTTSlot>();
        let mut count = (bytes / entry_size).max(1024);
        if !count.is_power_of_two() {
            count = count.next_power_of_two() >> 1;
        }
        if count < 1024 {
            count = 1024;
        }
        let mut entries = Vec::with_capacity(count);
        for _ in 0..count {
            entries.push(AtomicTTSlot {
                key_xor_data: AtomicU64::new(0),
                data: AtomicU64::new(0),
            });
        }
        TranspositionTable {
            entries,
            mask: count - 1,
            age: std::sync::atomic::AtomicU8::new(0),
        }
    }

    pub fn clear(&self) {
        for slot in &self.entries {
            slot.key_xor_data.store(0, Ordering::Relaxed);
            slot.data.store(0, Ordering::Relaxed);
        }
        self.age.store(0, Ordering::Relaxed);
    }

    pub fn new_search(&self) {
        let prev = self.age.load(Ordering::Relaxed);
        self.age.store((prev + 1) & 63, Ordering::Relaxed);
    }

    #[inline(always)]
    pub fn prefetch(&self, hash: u64) {
        #[cfg(target_arch = "x86_64")]
        unsafe {
            let idx = (hash as usize) & self.mask;
            let ptr = self.entries.as_ptr().add(idx) as *const i8;
            core::arch::x86_64::_mm_prefetch(ptr, core::arch::x86_64::_MM_HINT_T0);
        }
        #[cfg(not(target_arch = "x86_64"))]
        let _ = hash;
    }

    #[inline(always)]
    pub fn probe(&self, hash: u64) -> Option<TTEntry> {
        let idx = (hash as usize) & self.mask;
        let slot = unsafe { self.entries.get_unchecked(idx) };
        let data = slot.data.load(Ordering::Relaxed);
        let key = slot.key_xor_data.load(Ordering::Relaxed) ^ data;
        if key == hash && data != 0 {
            let entry = unpack_data(data);
            if entry.bound != BOUND_NONE {
                return Some(entry);
            }
        }
        None
    }

    #[inline(always)]
    pub fn store(
        &self,
        hash: u64,
        best_move: Move,
        score: i32,
        static_eval: i32,
        depth: i32,
        bound: u8,
        ply: usize,
    ) {
        let idx = (hash as usize) & self.mask;
        let slot = unsafe { self.entries.get_unchecked(idx) };
        let cur_age = self.age.load(Ordering::Relaxed);
        let d = depth.clamp(0, 255) as u8;

        let old_data = slot.data.load(Ordering::Relaxed);
        let old_key = slot.key_xor_data.load(Ordering::Relaxed) ^ old_data;
        let old = unpack_data(old_data);

        let same_pos = old_key == hash && old_data != 0;
        // Preserve deep TT bounds when a shallow qsearch/low-depth store hits the same position (L5):
        // refresh only the best move (if non-null) and age.
        if same_pos && bound != BOUND_EXACT && (d as i32) + 4 < (old.depth as i32) {
            let stored_move = if !best_move.is_null() {
                best_move
            } else {
                old.best_move
            };
            let new_data = pack_data(
                stored_move,
                old.score,
                old.static_eval,
                old.depth,
                old.bound,
                cur_age,
            );
            slot.data.store(new_data, Ordering::Relaxed);
            slot.key_xor_data.store(hash ^ new_data, Ordering::Relaxed);
            return;
        }

        let replace = old.bound == BOUND_NONE
            || old.age != cur_age
            || same_pos
            || bound == BOUND_EXACT
            || d + 2 >= old.depth;

        if replace {
            let stored_move = if !best_move.is_null() || !same_pos {
                best_move
            } else {
                old.best_move
            };
            let stored_eval = if static_eval == i16::MIN as i32 {
                i16::MIN
            } else {
                static_eval.clamp(-30_000, 30_000) as i16
            };
            let new_data = pack_data(
                stored_move,
                score_to_tt(score, ply) as i16,
                stored_eval,
                d,
                bound,
                cur_age,
            );
            slot.data.store(new_data, Ordering::Relaxed);
            slot.key_xor_data.store(hash ^ new_data, Ordering::Relaxed);
        }
    }

    pub fn hashfull_permille(&self) -> usize {
        let sample = 1000.min(self.entries.len());
        let cur_age = self.age.load(Ordering::Relaxed);
        let mut used = 0;
        for i in 0..sample {
            let data = self.entries[i].data.load(Ordering::Relaxed);
            if data != 0 {
                let e = unpack_data(data);
                if e.bound != BOUND_NONE && e.age == cur_age {
                    used += 1;
                }
            }
        }
        used
    }
}

#[inline(always)]
pub fn score_to_tt(score: i32, ply: usize) -> i32 {
    if score >= MATE_THRESHOLD {
        score + ply as i32
    } else if score <= -MATE_THRESHOLD {
        score - ply as i32
    } else {
        score
    }
}

#[inline(always)]
pub fn score_from_tt(score: i32, ply: usize) -> i32 {
    if score >= MATE_THRESHOLD {
        score - ply as i32
    } else if score <= -MATE_THRESHOLD {
        score + ply as i32
    } else {
        score
    }
}
