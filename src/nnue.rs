//! Quantized King-Bucketed Perspective NNUE with Horizontal Mirroring & AVX2 SIMD.
//!
//! Supports TWO formats seamlessly in one binary:
//! 1. Legacy v1 (headerless, 803,856 bytes): 1 king bucket, (768 -> 512)x2 -> 8 output buckets.
//! 2. SPK2 v2 (16-byte header + payload): `king_buckets` in {1, 4} with horizontal mirroring
//!    (`if own_king_file >= 4 { mirror all squares via sq ^ 7 }`), (768*KB -> 512)x2 -> 8 buckets.
//!
//! Incremental O(1) AVX2 accumulator updates on ~92% of moves; automatic per-perspective refresh
//! via an L1-resident Finny Table (cached accumulator snapshots per `(perspective, king_bucket, mirror)`)
//! ONLY when a king crosses into a new king bucket or flips horizontal mirror side.

use crate::board::Board;
use crate::search::MAX_PLY;
use crate::types::{Color, Move, Piece, pop_lsb};
use std::sync::{Arc, OnceLock, RwLock};

pub const BASE_INPUT_SIZE: usize = 768;
#[cfg(feature = "hidden-1024")]
pub const HIDDEN_SIZE: usize = 1024;
#[cfg(all(not(feature = "hidden-1024"), feature = "hidden-768"))]
pub const HIDDEN_SIZE: usize = 768;
#[cfg(all(not(feature = "hidden-1024"), not(feature = "hidden-768")))]
pub const HIDDEN_SIZE: usize = 512;
pub const MAX_KING_BUCKETS: usize = 8;
pub const OUTPUT_BUCKETS: usize = 8;
pub const QA: i32 = 255;
pub const QB: i32 = 64;
pub const SCALE: i32 = 400;

const _: () = assert!(HIDDEN_SIZE % 128 == 0);

pub const SPK2_MAGIC: &[u8; 4] = b"SPK2";
pub const SPK2_HEADER_BYTES: usize = 16;

pub const LEGACY_PAYLOAD_BYTES: usize =
    (BASE_INPUT_SIZE * HIDDEN_SIZE + HIDDEN_SIZE + OUTPUT_BUCKETS * (2 * HIDDEN_SIZE + 1)) * 2;

/// Map a perspective-relative king square (after horizontal mirroring onto files a..d)
/// to a king bucket (supports `king_buckets` in {1, 4, 8}):
/// - `kb=4`:
///   0: back-rank flank (a1,b1,a2,b2), 1: back-rank center (c1,d1,c2,d2),
///   2: ranks 3..4, 3: ranks 5..8
/// - `kb=8`:
///   0: a1,b1 (castled corner), 1: c1,d1 (back-rank center),
///   2: a2,b2 (luft flank),     3: c2,d2 (rank-2 center),
///   4: a3..b4 (mid flank),     5: c3..d4 (mid center),
///   6: ranks 5..6,             7: ranks 7..8
#[inline(always)]
pub fn king_bucket_and_mirror(perspective: usize, king_sq: usize, king_buckets: usize) -> (usize, usize) {
    if king_buckets <= 1 {
        return (0, 0);
    }
    let rel_sq = if perspective == 0 { king_sq } else { king_sq ^ 56 };
    let file = rel_sq & 7;
    let rank = rel_sq >> 3;
    let mirror = if file >= 4 { 7 } else { 0 };
    let mfile = file ^ mirror; // 0..3
    let bucket = if king_buckets >= 8 {
        if rank == 0 {
            if mfile <= 1 { 0 } else { 1 }
        } else if rank == 1 {
            if mfile <= 1 { 2 } else { 3 }
        } else if rank <= 3 {
            if mfile <= 1 { 4 } else { 5 }
        } else if rank <= 5 {
            6
        } else {
            7
        }
    } else if rank <= 1 {
        if mfile <= 1 { 0 } else { 1 }
    } else if rank <= 3 {
        2
    } else {
        3
    };
    (bucket.min(king_buckets - 1), mirror)
}

#[inline(always)]
pub fn feature_index(
    perspective: usize,
    king_bucket: usize,
    mirror: usize,
    piece_color: usize,
    piece: usize,
    sq: usize,
) -> usize {
    let rel_color = if perspective == piece_color { 0 } else { 1 };
    let rel_sq = (if perspective == 0 { sq } else { sq ^ 56 }) ^ mirror;
    king_bucket * BASE_INPUT_SIZE + rel_color * 384 + piece * 64 + rel_sq
}

#[inline(always)]
pub fn output_bucket(piece_count: u32) -> usize {
    ((piece_count.saturating_sub(2)) / 4).min((OUTPUT_BUCKETS - 1) as u32) as usize
}

#[derive(Clone)]
#[repr(C, align(32))]
pub struct AlignedRow(pub [i16; HIDDEN_SIZE]);

#[repr(C, align(32))]
pub struct NnueNetwork {
    pub king_buckets: usize,
    pub ft_weights: Vec<AlignedRow>, // len = king_buckets * 768, 32-byte aligned!
    pub ft_bias: [i16; HIDDEN_SIZE],
    pub out_weights: [[[i16; HIDDEN_SIZE]; 2]; OUTPUT_BUCKETS],
    pub out_bias: [i16; OUTPUT_BUCKETS],
}

#[derive(Clone)]
#[repr(C, align(32))]
pub struct Accumulator {
    pub vals: [[i16; HIDDEN_SIZE]; 2],
    pub kb: [u8; 2],
    pub mirror: [u8; 2],
}

impl Default for Accumulator {
    fn default() -> Self {
        Accumulator {
            vals: [[0; HIDDEN_SIZE]; 2],
            kb: [0; 2],
            mirror: [0; 2],
        }
    }
}

static LOADED_NET: RwLock<Option<Arc<NnueNetwork>>> = RwLock::new(None);
#[cfg(feature = "embed-nnue")]
static EMBEDDED_NET: OnceLock<Arc<NnueNetwork>> = OnceLock::new();
#[cfg(not(feature = "embed-nnue"))]
#[allow(dead_code)]
static _UNUSED_ONCE: OnceLock<()> = OnceLock::new();

pub fn parse_bytes(bytes: &[u8]) -> Result<Arc<NnueNetwork>, String> {
    let (king_buckets, mut off) = if bytes.len() >= SPK2_HEADER_BYTES && &bytes[0..4] == SPK2_MAGIC {
        let kb = u16::from_le_bytes([bytes[4], bytes[5]]) as usize;
        let hid = u16::from_le_bytes([bytes[6], bytes[7]]) as usize;
        let ob = u16::from_le_bytes([bytes[8], bytes[9]]) as usize;
        if hid != HIDDEN_SIZE
            || ob != OUTPUT_BUCKETS
            || (kb != 1 && kb != 4 && kb != 8)
        {
            return Err(format!(
                "Unsupported SPK2 dims: kb={kb}, hidden={hid}, out_buckets={ob} (compiled hidden={HIDDEN_SIZE})"
            ));
        }
        (kb, SPK2_HEADER_BYTES)
    } else if bytes.len() >= LEGACY_PAYLOAD_BYTES {
        (1usize, 0usize)
    } else {
        return Err(format!(
            "NNUE file too small: got {} bytes, expected >= {LEGACY_PAYLOAD_BYTES}",
            bytes.len()
        ));
    };

    let input_total = king_buckets * BASE_INPUT_SIZE;
    let payload_i16 = input_total * HIDDEN_SIZE + HIDDEN_SIZE + OUTPUT_BUCKETS * (2 * HIDDEN_SIZE + 1);
    let expected_len = off + payload_i16 * 2;
    if bytes.len() < expected_len {
        return Err(format!(
            "NNUE file truncated: got {} bytes, expected >= {expected_len}",
            bytes.len()
        ));
    }

    let read_i16 = |b: &[u8], o: &mut usize| -> i16 {
        let v = i16::from_le_bytes([b[*o], b[*o + 1]]);
        *o += 2;
        v
    };

    let mut ft_weights = vec![AlignedRow([0i16; HIDDEN_SIZE]); input_total];
    for row in ft_weights.iter_mut() {
        for j in 0..HIDDEN_SIZE {
            row.0[j] = read_i16(bytes, &mut off);
        }
    }
    let mut ft_bias = [0i16; HIDDEN_SIZE];
    for j in 0..HIDDEN_SIZE {
        ft_bias[j] = read_i16(bytes, &mut off);
    }
    let mut out_weights = [[[0i16; HIDDEN_SIZE]; 2]; OUTPUT_BUCKETS];
    let mut out_bias = [0i16; OUTPUT_BUCKETS];
    for b in 0..OUTPUT_BUCKETS {
        for p in 0..2 {
            for j in 0..HIDDEN_SIZE {
                out_weights[b][p][j] = read_i16(bytes, &mut off);
            }
        }
        out_bias[b] = read_i16(bytes, &mut off);
    }

    Ok(Arc::new(NnueNetwork {
        king_buckets,
        ft_weights,
        ft_bias,
        out_weights,
        out_bias,
    }))
}

pub fn get_network() -> Option<Arc<NnueNetwork>> {
    if let Ok(guard) = LOADED_NET.read()
        && let Some(ref net) = *guard
    {
        return Some(net.clone());
    }
    #[cfg(feature = "embed-nnue")]
    {
        let net = EMBEDDED_NET.get_or_init(|| {
            const RAW: &[u8] = include_bytes!("../nets/spike.nnue");
            parse_bytes(RAW).expect("valid embedded nets/spike.nnue")
        });
        return Some(net.clone());
    }
    #[cfg(not(feature = "embed-nnue"))]
    None
}

pub fn load_from_file(path: &str) -> Result<(), String> {
    let bytes = std::fs::read(path).map_err(|e| format!("Failed to read NNUE file: {e}"))?;
    let net = parse_bytes(&bytes)?;
    let mut guard = LOADED_NET.write().map_err(|_| "NNUE lock poisoned")?;
    *guard = Some(net);
    Ok(())
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn vec_add_i16(dst: &mut [i16; HIDDEN_SIZE], delta: &[i16; HIDDEN_SIZE]) {
    use core::arch::x86_64::*;
    unsafe {
        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a = _mm256_loadu_si256(dst.as_ptr().add(i) as *const __m256i);
            let b = _mm256_loadu_si256(delta.as_ptr().add(i) as *const __m256i);
            _mm256_storeu_si256(
                dst.as_mut_ptr().add(i) as *mut __m256i,
                _mm256_add_epi16(a, b),
            );
            i += 16;
        }
    }
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn vec_sub_i16(dst: &mut [i16; HIDDEN_SIZE], delta: &[i16; HIDDEN_SIZE]) {
    use core::arch::x86_64::*;
    unsafe {
        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a = _mm256_loadu_si256(dst.as_ptr().add(i) as *const __m256i);
            let b = _mm256_loadu_si256(delta.as_ptr().add(i) as *const __m256i);
            _mm256_storeu_si256(
                dst.as_mut_ptr().add(i) as *mut __m256i,
                _mm256_sub_epi16(a, b),
            );
            i += 16;
        }
    }
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn vec_sub_add_i16(
    dst: &mut [i16; HIDDEN_SIZE],
    sub_v: &[i16; HIDDEN_SIZE],
    add_v: &[i16; HIDDEN_SIZE],
) {
    use core::arch::x86_64::*;
    unsafe {
        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a = _mm256_loadu_si256(dst.as_ptr().add(i) as *const __m256i);
            let s = _mm256_loadu_si256(sub_v.as_ptr().add(i) as *const __m256i);
            let ad = _mm256_loadu_si256(add_v.as_ptr().add(i) as *const __m256i);
            let res = _mm256_add_epi16(_mm256_sub_epi16(a, s), ad);
            _mm256_storeu_si256(dst.as_mut_ptr().add(i) as *mut __m256i, res);
            i += 16;
        }
    }
}

#[inline(always)]
fn add_row(dst: &mut [i16; HIDDEN_SIZE], row: &[i16; HIDDEN_SIZE]) {
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_add_i16(dst, row);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        dst[j] = dst[j].wrapping_add(row[j]);
    }
}

#[inline(always)]
fn sub_row(dst: &mut [i16; HIDDEN_SIZE], row: &[i16; HIDDEN_SIZE]) {
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_sub_i16(dst, row);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        dst[j] = dst[j].wrapping_sub(row[j]);
    }
}

#[inline(always)]
fn sub_add_row(
    dst: &mut [i16; HIDDEN_SIZE],
    sub_v: &[i16; HIDDEN_SIZE],
    add_v: &[i16; HIDDEN_SIZE],
) {
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_sub_add_i16(dst, sub_v, add_v);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        dst[j] = dst[j].wrapping_sub(sub_v[j]).wrapping_add(add_v[j]);
    }
}

fn refresh_perspective(acc: &mut Accumulator, net: &NnueNetwork, board: &Board, persp: usize) {
    let color = if persp == 0 { Color::White } else { Color::Black };
    let ksq = board.king_sq(color);
    let (kb, mirror) = king_bucket_and_mirror(persp, ksq, net.king_buckets);
    acc.kb[persp] = kb as u8;
    acc.mirror[persp] = mirror as u8;
    acc.vals[persp] = net.ft_bias;
    for c in 0..2 {
        for p in 0..6 {
            let mut bb = board.pieces[p] & board.colors[c];
            while bb != 0 {
                let sq = pop_lsb(&mut bb);
                let idx = feature_index(persp, kb, mirror, c, p, sq);
                add_row(&mut acc.vals[persp], &net.ft_weights[idx].0);
            }
        }
    }
}

/// Cached accumulator snapshot for a single `(perspective, king_bucket, mirror_side)` slot.
#[repr(C, align(32))]
struct FinnyEntry {
    acc: [i16; HIDDEN_SIZE],
    pieces: [u64; 6],
    colors: [u64; 2],
}

/// L1-resident (~17 KiB) Finny Table accelerating king-bucket / horizontal-mirror refreshes
/// by diffing against the last board state cached in each `(perspective, king_bucket, mirror)` slot.
#[repr(C, align(32))]
struct FinnyTable {
    entries: [[[FinnyEntry; 2]; MAX_KING_BUCKETS]; 2],
    net_ptr: usize,
}

impl FinnyTable {
    fn new_boxed() -> Box<Self> {
        let layout = std::alloc::Layout::new::<Self>();
        // SAFETY: `FinnyTable` consists solely of plain integer arrays and `usize` with
        // `#[repr(C, align(32))]`. All-zeroes is a valid representation, and `net_ptr == 0`
        // guarantees lazy initialization to `net.ft_bias` on first refresh without placing
        // ~18 KiB on the thread stack.
        unsafe {
            let ptr = std::alloc::alloc_zeroed(layout) as *mut Self;
            if ptr.is_null() {
                std::alloc::handle_alloc_error(layout);
            }
            Box::from_raw(ptr)
        }
    }

    #[inline]
    fn ensure_network(&mut self, net: &Arc<NnueNetwork>) {
        let ptr = Arc::as_ptr(net) as usize;
        if self.net_ptr != ptr {
            self.reset(net, ptr);
        }
    }

    #[cold]
    fn reset(&mut self, net: &NnueNetwork, ptr: usize) {
        for p in 0..2 {
            for kb in 0..MAX_KING_BUCKETS {
                for m in 0..2 {
                    let entry = &mut self.entries[p][kb][m];
                    entry.acc = net.ft_bias;
                    entry.pieces = [0; 6];
                    entry.colors = [0; 2];
                }
            }
        }
        self.net_ptr = ptr;
    }
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn apply_finny_diff_avx2(
    entry_acc: &mut [i16; HIDDEN_SIZE],
    dst_acc: &mut [i16; HIDDEN_SIZE],
    ft_weights: &[AlignedRow],
    adds: &[usize],
    rems: &[usize],
) {
    use core::arch::x86_64::*;
    unsafe {
        let ep = entry_acc.as_mut_ptr();
        let dp = dst_acc.as_mut_ptr();
        let mut chunk = 0;
        while chunk < HIDDEN_SIZE {
            let mut r0 = _mm256_loadu_si256(ep.add(chunk) as *const __m256i);
            let mut r1 = _mm256_loadu_si256(ep.add(chunk + 16) as *const __m256i);
            let mut r2 = _mm256_loadu_si256(ep.add(chunk + 32) as *const __m256i);
            let mut r3 = _mm256_loadu_si256(ep.add(chunk + 48) as *const __m256i);
            let mut r4 = _mm256_loadu_si256(ep.add(chunk + 64) as *const __m256i);
            let mut r5 = _mm256_loadu_si256(ep.add(chunk + 80) as *const __m256i);
            let mut r6 = _mm256_loadu_si256(ep.add(chunk + 96) as *const __m256i);
            let mut r7 = _mm256_loadu_si256(ep.add(chunk + 112) as *const __m256i);

            for &idx in adds {
                let wp = ft_weights[idx].0.as_ptr();
                r0 = _mm256_add_epi16(r0, _mm256_loadu_si256(wp.add(chunk) as *const __m256i));
                r1 = _mm256_add_epi16(r1, _mm256_loadu_si256(wp.add(chunk + 16) as *const __m256i));
                r2 = _mm256_add_epi16(r2, _mm256_loadu_si256(wp.add(chunk + 32) as *const __m256i));
                r3 = _mm256_add_epi16(r3, _mm256_loadu_si256(wp.add(chunk + 48) as *const __m256i));
                r4 = _mm256_add_epi16(r4, _mm256_loadu_si256(wp.add(chunk + 64) as *const __m256i));
                r5 = _mm256_add_epi16(r5, _mm256_loadu_si256(wp.add(chunk + 80) as *const __m256i));
                r6 = _mm256_add_epi16(r6, _mm256_loadu_si256(wp.add(chunk + 96) as *const __m256i));
                r7 = _mm256_add_epi16(r7, _mm256_loadu_si256(wp.add(chunk + 112) as *const __m256i));
            }

            for &idx in rems {
                let wp = ft_weights[idx].0.as_ptr();
                r0 = _mm256_sub_epi16(r0, _mm256_loadu_si256(wp.add(chunk) as *const __m256i));
                r1 = _mm256_sub_epi16(r1, _mm256_loadu_si256(wp.add(chunk + 16) as *const __m256i));
                r2 = _mm256_sub_epi16(r2, _mm256_loadu_si256(wp.add(chunk + 32) as *const __m256i));
                r3 = _mm256_sub_epi16(r3, _mm256_loadu_si256(wp.add(chunk + 48) as *const __m256i));
                r4 = _mm256_sub_epi16(r4, _mm256_loadu_si256(wp.add(chunk + 64) as *const __m256i));
                r5 = _mm256_sub_epi16(r5, _mm256_loadu_si256(wp.add(chunk + 80) as *const __m256i));
                r6 = _mm256_sub_epi16(r6, _mm256_loadu_si256(wp.add(chunk + 96) as *const __m256i));
                r7 = _mm256_sub_epi16(r7, _mm256_loadu_si256(wp.add(chunk + 112) as *const __m256i));
            }

            _mm256_storeu_si256(ep.add(chunk) as *mut __m256i, r0);
            _mm256_storeu_si256(ep.add(chunk + 16) as *mut __m256i, r1);
            _mm256_storeu_si256(ep.add(chunk + 32) as *mut __m256i, r2);
            _mm256_storeu_si256(ep.add(chunk + 48) as *mut __m256i, r3);
            _mm256_storeu_si256(ep.add(chunk + 64) as *mut __m256i, r4);
            _mm256_storeu_si256(ep.add(chunk + 80) as *mut __m256i, r5);
            _mm256_storeu_si256(ep.add(chunk + 96) as *mut __m256i, r6);
            _mm256_storeu_si256(ep.add(chunk + 112) as *mut __m256i, r7);

            _mm256_storeu_si256(dp.add(chunk) as *mut __m256i, r0);
            _mm256_storeu_si256(dp.add(chunk + 16) as *mut __m256i, r1);
            _mm256_storeu_si256(dp.add(chunk + 32) as *mut __m256i, r2);
            _mm256_storeu_si256(dp.add(chunk + 48) as *mut __m256i, r3);
            _mm256_storeu_si256(dp.add(chunk + 64) as *mut __m256i, r4);
            _mm256_storeu_si256(dp.add(chunk + 80) as *mut __m256i, r5);
            _mm256_storeu_si256(dp.add(chunk + 96) as *mut __m256i, r6);
            _mm256_storeu_si256(dp.add(chunk + 112) as *mut __m256i, r7);

            chunk += 128;
        }
    }
}

#[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
#[inline]
fn apply_finny_diff_scalar(
    entry_acc: &mut [i16; HIDDEN_SIZE],
    dst_acc: &mut [i16; HIDDEN_SIZE],
    ft_weights: &[AlignedRow],
    adds: &[usize],
    rems: &[usize],
) {
    let pairs = adds.len().min(rems.len());
    for i in 0..pairs {
        sub_add_row(entry_acc, &ft_weights[rems[i]].0, &ft_weights[adds[i]].0);
    }
    for &idx in &adds[pairs..] {
        add_row(entry_acc, &ft_weights[idx].0);
    }
    for &idx in &rems[pairs..] {
        sub_row(entry_acc, &ft_weights[idx].0);
    }
    *dst_acc = *entry_acc;
}

#[inline]
fn refresh_perspective_finny(
    acc: &mut Accumulator,
    finny: &mut FinnyTable,
    net: &Arc<NnueNetwork>,
    board: &Board,
    persp: usize,
) {
    finny.ensure_network(net);

    let color = if persp == 0 { Color::White } else { Color::Black };
    let ksq = board.king_sq(color);
    let (kb, mirror) = king_bucket_and_mirror(persp, ksq, net.king_buckets);
    let mirror_idx = usize::from(mirror != 0);

    acc.kb[persp] = kb as u8;
    acc.mirror[persp] = mirror as u8;

    let entry = &mut finny.entries[persp][kb][mirror_idx];

    let mut add_idx = [0usize; 64];
    let mut rem_idx = [0usize; 64];
    let mut n_add = 0usize;
    let mut n_rem = 0usize;

    for c in 0..2 {
        let old_c = entry.colors[c];
        let new_c = board.colors[c];
        for p in 0..6 {
            let old_bb = entry.pieces[p] & old_c;
            let new_bb = board.pieces[p] & new_c;
            let mut added = new_bb & !old_bb;
            let mut removed = old_bb & !new_bb;
            while added != 0 {
                let sq = pop_lsb(&mut added);
                add_idx[n_add] = feature_index(persp, kb, mirror, c, p, sq);
                n_add += 1;
            }
            while removed != 0 {
                let sq = pop_lsb(&mut removed);
                rem_idx[n_rem] = feature_index(persp, kb, mirror, c, p, sq);
                n_rem += 1;
            }
        }
    }

    if n_add == 0 && n_rem == 0 {
        acc.vals[persp] = entry.acc;
        return;
    }

    entry.pieces = board.pieces;
    entry.colors = board.colors;

    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        apply_finny_diff_avx2(
            &mut entry.acc,
            &mut acc.vals[persp],
            &net.ft_weights,
            &add_idx[..n_add],
            &rem_idx[..n_rem],
        );
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    apply_finny_diff_scalar(
        &mut entry.acc,
        &mut acc.vals[persp],
        &net.ft_weights,
        &add_idx[..n_add],
        &rem_idx[..n_rem],
    );
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn screlu_dot_avx2(acc: &[i16; HIDDEN_SIZE], weights: &[i16; HIDDEN_SIZE]) -> i32 {
    use core::arch::x86_64::*;
    unsafe {
        let zero = _mm256_setzero_si256();
        let max_v = _mm256_set1_epi16(QA as i16);
        let mut sum0 = _mm256_setzero_si256();
        let mut sum1 = _mm256_setzero_si256();

        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a0 = _mm256_loadu_si256(acc.as_ptr().add(i) as *const __m256i);
            let w0 = _mm256_loadu_si256(weights.as_ptr().add(i) as *const __m256i);
            let c0 = _mm256_min_epi16(_mm256_max_epi16(a0, zero), max_v);
            let p0 = _mm256_mullo_epi16(c0, w0);
            sum0 = _mm256_add_epi32(sum0, _mm256_madd_epi16(c0, p0));

            let a1 = _mm256_loadu_si256(acc.as_ptr().add(i + 16) as *const __m256i);
            let w1 = _mm256_loadu_si256(weights.as_ptr().add(i + 16) as *const __m256i);
            let c1 = _mm256_min_epi16(_mm256_max_epi16(a1, zero), max_v);
            let p1 = _mm256_mullo_epi16(c1, w1);
            sum1 = _mm256_add_epi32(sum1, _mm256_madd_epi16(c1, p1));

            i += 32;
        }

        let sum = _mm256_add_epi32(sum0, sum1);
        let lo = _mm256_castsi256_si128(sum);
        let hi = _mm256_extracti128_si256(sum, 1);
        let s128 = _mm_add_epi32(lo, hi);
        let shuf = _mm_shuffle_epi32(s128, 0b01_00_11_10);
        let s64 = _mm_add_epi32(s128, shuf);
        let shuf2 = _mm_shuffle_epi32(s64, 0b00_00_00_01);
        let s32 = _mm_add_epi32(s64, shuf2);
        _mm_cvtsi128_si32(s32)
    }
}

#[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
#[inline]
fn screlu_dot_scalar(acc: &[i16; HIDDEN_SIZE], weights: &[i16; HIDDEN_SIZE]) -> i32 {
    let mut sum = 0i32;
    for i in 0..HIDDEN_SIZE {
        let c = (acc[i] as i32).clamp(0, QA);
        sum += c * c * (weights[i] as i32);
    }
    sum
}

#[inline]
fn eval_from_acc(acc: &Accumulator, net: &NnueNetwork, side: Color, piece_count: u32) -> i32 {
    let bucket = output_bucket(piece_count);
    let (us_acc, them_acc) = if side == Color::White {
        (&acc.vals[0], &acc.vals[1])
    } else {
        (&acc.vals[1], &acc.vals[0])
    };
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    let sum = unsafe {
        screlu_dot_avx2(us_acc, &net.out_weights[bucket][0])
            + screlu_dot_avx2(them_acc, &net.out_weights[bucket][1])
    };
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    let sum = screlu_dot_scalar(us_acc, &net.out_weights[bucket][0])
        + screlu_dot_scalar(them_acc, &net.out_weights[bucket][1]);

    (sum / QA + net.out_bias[bucket] as i32) * SCALE / (QA * QB)
}

#[allow(dead_code)]
pub struct NnueState {
    net: Option<Arc<NnueNetwork>>,
    stack: Vec<Accumulator>,
    finny: Box<FinnyTable>,
    ply: usize,
}

#[allow(dead_code)]
impl NnueState {
    pub fn new() -> Self {
        NnueState {
            net: None,
            stack: vec![Accumulator::default(); MAX_PLY + 8],
            finny: FinnyTable::new_boxed(),
            ply: 0,
        }
    }

    pub fn refresh(&mut self, board: &Board) {
        self.net = get_network();
        self.ply = 0;
        let Some(ref net) = self.net else {
            self.finny.net_ptr = 0;
            return;
        };
        let acc = &mut self.stack[0];
        refresh_perspective_finny(acc, &mut self.finny, net, board, 0);
        refresh_perspective_finny(acc, &mut self.finny, net, board, 1);
    }

    #[inline(always)]
    pub fn is_active(&self) -> bool {
        self.net.is_some()
    }

    /// Call AFTER `board.make_move(m)` succeeds, passing pre-move `moved` piece and `captured` piece!
    /// Uses fast incremental AVX2 updates unless the moving king crossed a king-bucket / mirror boundary,
    /// in which case the L1-resident Finny Table diffs only changed pieces for that perspective.
    #[inline]
    pub fn push_after_move(&mut self, board_after: &Board, m: Move, moved: Piece, captured: Piece) {
        let Some(ref net) = self.net else { return };
        let next_ply = self.ply + 1;

        let us = board_after.side.flip(); // side that just moved
        let them = board_after.side;
        let us_i = us.index();
        let them_i = them.index();
        let from = m.from_sq();
        let to = m.to_sq();
        let flags = m.flags();

        let (prev_slice, next_slice) = self.stack.split_at_mut(next_ply);
        let prev = &prev_slice[self.ply];
        let acc = &mut next_slice[0];

        // Check if our own perspective needs a Finny refresh due to king bucket or mirror flip
        let refresh_us = if moved == Piece::King && net.king_buckets > 1 {
            let (new_kb, new_m) = king_bucket_and_mirror(us_i, to, net.king_buckets);
            new_kb as u8 != prev.kb[us_i] || new_m as u8 != prev.mirror[us_i]
        } else {
            false
        };

        if refresh_us {
            acc.vals[them_i] = prev.vals[them_i];
            acc.kb[them_i] = prev.kb[them_i];
            acc.mirror[them_i] = prev.mirror[them_i];
        } else {
            *acc = prev.clone();
        }

        let dest_piece = if m.is_promotion() {
            m.promo_piece()
        } else {
            moved
        };

        for persp in 0..2 {
            if persp == us_i && refresh_us {
                refresh_perspective_finny(acc, &mut self.finny, net, board_after, persp);
                continue;
            }
            let kb = acc.kb[persp] as usize;
            let mirror = acc.mirror[persp] as usize;

            // Remove captured piece
            if flags == Move::FLAG_EP_CAPTURE {
                let cap_sq = if us == Color::White { to - 8 } else { to + 8 };
                let idx = feature_index(persp, kb, mirror, them_i, Piece::Pawn.index(), cap_sq);
                sub_row(&mut acc.vals[persp], &net.ft_weights[idx].0);
            } else if captured != Piece::None {
                let idx = feature_index(persp, kb, mirror, them_i, captured.index(), to);
                sub_row(&mut acc.vals[persp], &net.ft_weights[idx].0);
            }

            // Move / promote own piece
            let idx_from = feature_index(persp, kb, mirror, us_i, moved.index(), from);
            let idx_to = feature_index(persp, kb, mirror, us_i, dest_piece.index(), to);
            sub_add_row(
                &mut acc.vals[persp],
                &net.ft_weights[idx_from].0,
                &net.ft_weights[idx_to].0,
            );

            // Castling rook move
            if flags == Move::FLAG_KING_CASTLE {
                let (rf, rt) = if us == Color::White { (7, 5) } else { (63, 61) };
                let r_from = feature_index(persp, kb, mirror, us_i, Piece::Rook.index(), rf);
                let r_to = feature_index(persp, kb, mirror, us_i, Piece::Rook.index(), rt);
                sub_add_row(
                    &mut acc.vals[persp],
                    &net.ft_weights[r_from].0,
                    &net.ft_weights[r_to].0,
                );
            } else if flags == Move::FLAG_QUEEN_CASTLE {
                let (rf, rt) = if us == Color::White { (0, 3) } else { (56, 59) };
                let r_from = feature_index(persp, kb, mirror, us_i, Piece::Rook.index(), rf);
                let r_to = feature_index(persp, kb, mirror, us_i, Piece::Rook.index(), rt);
                sub_add_row(
                    &mut acc.vals[persp],
                    &net.ft_weights[r_from].0,
                    &net.ft_weights[r_to].0,
                );
            }
        }

        self.ply = next_ply;
    }

    #[inline(always)]
    pub fn pop_move(&mut self) {
        if self.net.is_some() && self.ply > 0 {
            self.ply -= 1;
        }
    }

    #[inline(always)]
    pub fn evaluate(&self, board: &Board) -> Option<i32> {
        let net = self.net.as_ref()?;
        Some(eval_from_acc(
            &self.stack[self.ply],
            net,
            board.side,
            board.occ().count_ones(),
        ))
    }
}

pub fn evaluate_nnue(board: &Board) -> Option<i32> {
    let net = get_network()?;
    let mut acc = Accumulator::default();
    refresh_perspective(&mut acc, &net, board, 0);
    refresh_perspective(&mut acc, &net, board, 1);
    Some(eval_from_acc(&acc, &net, board.side, board.occ().count_ones()))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::movegen::generate_all;
    use crate::types::MoveList;
    use std::sync::Mutex;

    static TEST_NET_LOCK: Mutex<()> = Mutex::new(());

    fn make_synthetic_spk2(kb: usize, mut seed: u64) -> Arc<NnueNetwork> {
        let mut raw = Vec::new();
        raw.extend_from_slice(SPK2_MAGIC);
        raw.extend_from_slice(&(kb as u16).to_le_bytes());
        raw.extend_from_slice(&(HIDDEN_SIZE as u16).to_le_bytes());
        raw.extend_from_slice(&(OUTPUT_BUCKETS as u16).to_le_bytes());
        raw.extend_from_slice(&[0u8; 6]);
        let mut next_i16 = |lim: i32| -> i16 {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            ((seed as i64 % (2 * lim as i64 + 1)) - lim as i64) as i16
        };
        for _ in 0..(kb * BASE_INPUT_SIZE * HIDDEN_SIZE) {
            raw.extend_from_slice(&next_i16(40).to_le_bytes());
        }
        for _ in 0..HIDDEN_SIZE {
            raw.extend_from_slice(&next_i16(30).to_le_bytes());
        }
        for _ in 0..OUTPUT_BUCKETS {
            for _ in 0..(2 * HIDDEN_SIZE) {
                raw.extend_from_slice(&next_i16(30).to_le_bytes());
            }
            raw.extend_from_slice(&next_i16(200).to_le_bytes());
        }
        parse_bytes(&raw).expect("valid synthetic SPK2")
    }

    struct VerifyStats {
        positions: usize,
        finny_refreshes: usize,
        castles: usize,
        ep_captures: usize,
        promotions: usize,
        mirror_flips: usize,
    }

    fn assert_exact_accumulator_match(board: &Board, state: &NnueState) {
        let net = state.net.as_ref().expect("active network in NnueState");
        let mut fresh_acc = Accumulator::default();
        refresh_perspective(&mut fresh_acc, net, board, 0);
        refresh_perspective(&mut fresh_acc, net, board, 1);

        let cur = &state.stack[state.ply];
        assert_eq!(
            cur.kb,
            fresh_acc.kb,
            "King bucket mismatch on FEN {}",
            board.to_fen()
        );
        assert_eq!(
            cur.mirror,
            fresh_acc.mirror,
            "Mirror side mismatch on FEN {}",
            board.to_fen()
        );
        for persp in 0..2 {
            assert_eq!(
                cur.vals[persp],
                fresh_acc.vals[persp],
                "Accumulator i16 mismatch (persp={persp}) on FEN {}",
                board.to_fen()
            );
        }

        let inc = state.evaluate(board).unwrap();
        let fresh = eval_from_acc(&fresh_acc, net, board.side, board.occ().count_ones());
        assert_eq!(
            inc,
            fresh,
            "Incremental NNUE eval mismatch on FEN {}",
            board.to_fen()
        );
    }

    fn verify_incremental_rec(
        board: &mut Board,
        state: &mut NnueState,
        depth: u32,
        stats: &mut VerifyStats,
    ) {
        assert_exact_accumulator_match(board, state);
        stats.positions += 1;
        if depth == 0 {
            return;
        }
        let mut list = MoveList::new();
        generate_all(board, &mut list);
        for &m in list.as_slice() {
            let moved = board.mailbox[m.from_sq()];
            let cap = if m.is_ep() {
                Piece::Pawn
            } else {
                board.mailbox[m.to_sq()]
            };
            let us_i = board.side.index();
            let prev_kb = state.stack[state.ply].kb[us_i];
            let prev_mirror = state.stack[state.ply].mirror[us_i];

            if board.make_move(m) {
                if m.flags() == Move::FLAG_KING_CASTLE || m.flags() == Move::FLAG_QUEEN_CASTLE {
                    stats.castles += 1;
                }
                if m.is_ep() {
                    stats.ep_captures += 1;
                }
                if m.is_promotion() {
                    stats.promotions += 1;
                }
                state.push_after_move(board, m, moved, cap);
                if moved == Piece::King {
                    let cur = &state.stack[state.ply];
                    if cur.kb[us_i] != prev_kb || cur.mirror[us_i] != prev_mirror {
                        stats.finny_refreshes += 1;
                    }
                    if cur.mirror[us_i] != prev_mirror {
                        stats.mirror_flips += 1;
                    }
                }
                verify_incremental_rec(board, state, depth - 1, stats);
                state.pop_move();
                board.unmake_move(m);
            }
        }
    }

    #[test]
    fn incremental_matches_fresh_on_spk2_king_buckets() {
        let _guard = TEST_NET_LOCK.lock().unwrap();
        assert!(
            std::mem::size_of::<NnueState>() <= 128,
            "NnueState should keep FinnyTable boxed off the stack (got {} bytes)",
            std::mem::size_of::<NnueState>()
        );
        assert_eq!(std::mem::align_of::<FinnyEntry>(), 32);
        assert_eq!(std::mem::align_of::<FinnyTable>(), 32);

        let net_a = make_synthetic_spk2(4, 0x1234_5678_9ABC_DEF0);
        *LOADED_NET.write().unwrap() = Some(net_a.clone());

        // Positions covering O-O, O-O-O, mirror crossings (d<->e), all 4 king buckets,
        // en passant captures, and promotions — all reusing one hot NnueState / FinnyTable!
        let fens = [
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            "r3k2r/1P4P1/8/3pP3/8/8/1p4p1/R3K2R w KQkq d6 0 1",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            "8/8/3k4/8/4K3/8/8/8 w - - 0 1",
            "4k3/8/8/3K4/8/8/8/8 w - - 0 1",
        ];

        let mut st = NnueState::new();
        let mut stats = VerifyStats {
            positions: 0,
            finny_refreshes: 0,
            castles: 0,
            ep_captures: 0,
            promotions: 0,
            mirror_flips: 0,
        };

        for (i, fen) in fens.iter().enumerate() {
            let mut b = Board::from_fen(fen).unwrap();
            st.refresh(&b);
            assert_eq!(st.finny.net_ptr, Arc::as_ptr(&net_a) as usize);
            let depth = if i == 0 { 3 } else { 2 };
            verify_incremental_rec(&mut b, &mut st, depth, &mut stats);
            // Re-refresh the same position immediately to test 0-diff Finny cache hit path
            st.refresh(&b);
            assert_exact_accumulator_match(&b, &st);
        }

        assert!(
            stats.positions > 5_000,
            "Expected thousands of verified positions, got {}",
            stats.positions
        );
        assert!(stats.finny_refreshes > 100, "Expected many Finny refreshes, got {}", stats.finny_refreshes);
        assert!(stats.castles > 0, "Expected castling moves tested");
        assert!(stats.ep_captures > 0, "Expected en passant captures tested");
        assert!(stats.promotions > 0, "Expected promotions tested");
        assert!(stats.mirror_flips > 0, "Expected horizontal mirror flips tested");

        // Runtime network pointer switch test: swap in a completely different 4-bucket SPK2 network
        // into the SAME warm NnueState and verify FinnyTable invalidates & stays 0-diff exact!
        let net_b = make_synthetic_spk2(4, 0xCAFE_BABE_DEAD_BEEF);
        assert_ne!(Arc::as_ptr(&net_a) as usize, Arc::as_ptr(&net_b) as usize);
        *LOADED_NET.write().unwrap() = Some(net_b.clone());

        let mut switch_stats = VerifyStats {
            positions: 0,
            finny_refreshes: 0,
            castles: 0,
            ep_captures: 0,
            promotions: 0,
            mirror_flips: 0,
        };
        for fen in [fens[0], fens[2]] {
            let mut b = Board::from_fen(fen).unwrap();
            st.refresh(&b);
            assert_eq!(st.finny.net_ptr, Arc::as_ptr(&net_b) as usize);
            verify_incremental_rec(&mut b, &mut st, 2, &mut switch_stats);
        }
        assert!(switch_stats.positions > 500);
        assert!(switch_stats.finny_refreshes > 0);

        // Also test runtime switch to a 1-king-bucket SPK2 network
        let net_kb1 = make_synthetic_spk2(1, 0x0123_4567_89AB_CDEF);
        *LOADED_NET.write().unwrap() = Some(net_kb1.clone());
        let mut b_kb1 = Board::from_fen(fens[0]).unwrap();
        st.refresh(&b_kb1);
        assert_eq!(st.finny.net_ptr, Arc::as_ptr(&net_kb1) as usize);
        let mut kb1_stats = VerifyStats {
            positions: 0,
            finny_refreshes: 0,
            castles: 0,
            ep_captures: 0,
            promotions: 0,
            mirror_flips: 0,
        };
        verify_incremental_rec(&mut b_kb1, &mut st, 2, &mut kb1_stats);
        assert!(kb1_stats.positions > 500);

        // Restore LOADED_NET to None and verify refresh against embedded network (if enabled) or None
        *LOADED_NET.write().unwrap() = None;
        let b_restore = Board::from_fen(fens[0]).unwrap();
        st.refresh(&b_restore);
        if st.is_active() {
            assert_exact_accumulator_match(&b_restore, &st);
        } else {
            assert_eq!(st.finny.net_ptr, 0);
        }

        // Micro-benchmark: Finny Table refresh vs brute-force full refresh on 32-piece Kiwipete
        // toggling between two nearby positions that flip horizontal mirror / king bucket (Kd1 <-> Kf1 / O-O)
        {
            use std::hint::black_box;
            use std::time::Instant;

            let b1 = Board::from_fen(
                "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            )
            .unwrap();
            let b2 = Board::from_fen(
                "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R2K3R b kq - 1 1",
            )
            .unwrap();
            let b3 = Board::from_fen(
                "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R4RK1 b kq - 1 1",
            )
            .unwrap();
            let b4 = Board::from_fen(
                "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/2KR3R b kq - 1 1",
            )
            .unwrap();
            let boards = [&b1, &b2, &b3, &b4];

            let mut acc_brute = Accumulator::default();
            let mut acc_finny = Accumulator::default();
            let mut finny = FinnyTable::new_boxed();
            // Warm up Finny slots for all 4 boards
            for b in &boards {
                refresh_perspective_finny(&mut acc_finny, &mut finny, &net_b, b, 0);
            }

            let iters = 50_000usize;
            let t0 = Instant::now();
            let mut sink_b = 0i64;
            for i in 0..iters {
                refresh_perspective(&mut acc_brute, &net_b, boards[i & 3], 0);
                sink_b += black_box(acc_brute.vals[0][0]) as i64;
            }
            let brute_ns = t0.elapsed().as_nanos() as f64 / iters as f64;

            let t1 = Instant::now();
            let mut sink_f = 0i64;
            for i in 0..iters {
                refresh_perspective_finny(&mut acc_finny, &mut finny, &net_b, boards[i & 3], 0);
                sink_f += black_box(acc_finny.vals[0][0]) as i64;
            }
            let finny_ns = t1.elapsed().as_nanos() as f64 / iters as f64;
            assert_eq!(sink_b, sink_f);

            // Pure non-zero diff benchmark: alternate 2 boards in the SAME (kb=1, mirror=0) slot
            // differing by a castling rook+king move (4 feature updates every single refresh)
            let pair = [&b2, &b4];
            let t2 = Instant::now();
            let mut sink_b2 = 0i64;
            for i in 0..iters {
                refresh_perspective(&mut acc_brute, &net_b, pair[i & 1], 0);
                sink_b2 += black_box(acc_brute.vals[0][0]) as i64;
            }
            let brute_diff_ns = t2.elapsed().as_nanos() as f64 / iters as f64;

            let t3 = Instant::now();
            let mut sink_f2 = 0i64;
            for i in 0..iters {
                refresh_perspective_finny(&mut acc_finny, &mut finny, &net_b, pair[i & 1], 0);
                sink_f2 += black_box(acc_finny.vals[0][0]) as i64;
            }
            let finny_diff_ns = t3.elapsed().as_nanos() as f64 / iters as f64;
            assert_eq!(sink_b2, sink_f2);

            println!(
                "Finny micro-bench (32-piece Kiwipete, {iters} refreshes): mixed-4-state brute={brute_ns:.1}ns vs finny={finny_ns:.1}ns ({:.2}x); always-4-feature-diff brute={brute_diff_ns:.1}ns vs finny={finny_diff_ns:.1}ns ({:.2}x)",
                brute_ns / finny_ns.max(0.1),
                brute_diff_ns / finny_diff_ns.max(0.1),
            );
        }

        println!(
            "Verified {} positions ({} Finny refreshes, {} mirror flips, {} castles, {} EP, {} promos) + runtime net switch with 0 i16 / 0 cp drift!",
            stats.positions + switch_stats.positions + kb1_stats.positions,
            stats.finny_refreshes + switch_stats.finny_refreshes,
            stats.mirror_flips + switch_stats.mirror_flips,
            stats.castles + switch_stats.castles,
            stats.ep_captures + switch_stats.ep_captures,
            stats.promotions + switch_stats.promotions,
        );
    }
}
