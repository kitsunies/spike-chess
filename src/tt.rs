use crate::types::Move;

pub const BOUND_NONE: u8 = 0;
pub const BOUND_EXACT: u8 = 1;
pub const BOUND_LOWER: u8 = 2; // Beta cutoff (fail-high)
pub const BOUND_UPPER: u8 = 3; // Alpha fail-low

pub const MATE_SCORE: i32 = 30_000;
pub const MATE_THRESHOLD: i32 = 29_000;

/// Compact 16-byte cache-friendly Transposition Table entry.
#[derive(Copy, Clone, Default)]
#[repr(C, align(16))]
pub struct TTEntry {
    pub key32: u32,
    pub best_move: Move,
    pub score: i16,
    pub static_eval: i16,
    pub depth: u8,
    pub bound_age: u8, // bits 0..2 = bound, bits 2..8 = generation
    pub _pad: [u8; 4],
}

impl TTEntry {
    #[inline(always)]
    pub fn bound(&self) -> u8 {
        self.bound_age & 3
    }

    #[inline(always)]
    pub fn age(&self) -> u8 {
        self.bound_age >> 2
    }
}

pub struct TranspositionTable {
    entries: Vec<TTEntry>,
    mask: usize,
    age: u8,
}

impl TranspositionTable {
    pub fn new_mb(mb: usize) -> Self {
        let bytes = mb.max(1) * 1024 * 1024;
        let entry_size = std::mem::size_of::<TTEntry>();
        let mut count = (bytes / entry_size).max(1024);
        count = count.next_power_of_two() >> 1;
        if count < 1024 {
            count = 1024;
        }
        TranspositionTable {
            entries: vec![TTEntry::default(); count],
            mask: count - 1,
            age: 0,
        }
    }

    pub fn clear(&mut self) {
        self.entries.fill(TTEntry::default());
        self.age = 0;
    }

    pub fn new_search(&mut self) {
        self.age = (self.age + 1) & 63;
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
        let entry = unsafe { *self.entries.get_unchecked(idx) };
        let key32 = (hash >> 32) as u32;
        if entry.bound() != BOUND_NONE && entry.key32 == key32 {
            Some(entry)
        } else {
            None
        }
    }

    #[inline(always)]
    pub fn store(
        &mut self,
        hash: u64,
        best_move: Move,
        score: i32,
        static_eval: i32,
        depth: i32,
        bound: u8,
        ply: usize,
    ) {
        let idx = (hash as usize) & self.mask;
        let key32 = (hash >> 32) as u32;
        let d = depth.clamp(0, 255) as u8;

        let slot = unsafe { self.entries.get_unchecked_mut(idx) };

        // Replacement policy: always overwrite empty, stale generation, same position (if deeper/exact),
        // or shallower entries.
        let replace = slot.bound() == BOUND_NONE
            || slot.age() != self.age
            || slot.key32 == key32
            || bound == BOUND_EXACT
            || d + 2 >= slot.depth;

        if replace {
            let stored_move = if !best_move.is_null() || slot.key32 != key32 {
                best_move
            } else {
                slot.best_move
            };
            slot.key32 = key32;
            slot.best_move = stored_move;
            slot.score = score_to_tt(score, ply) as i16;
            slot.static_eval = static_eval.clamp(-30_000, 30_000) as i16;
            slot.depth = d;
            slot.bound_age = (bound & 3) | (self.age << 2);
        }
    }

    pub fn hashfull_permille(&self) -> usize {
        let sample = 1000.min(self.entries.len());
        let mut used = 0;
        for i in 0..sample {
            if self.entries[i].bound() != BOUND_NONE && self.entries[i].age() == self.age {
                used += 1;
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
