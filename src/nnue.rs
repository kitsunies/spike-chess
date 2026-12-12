//! Quantized Multi-Bucket Perspective NNUE: (768 -> 512)x2 -> 8 output buckets (SCReLU).
//!
//! Architecture (Torch / Viridithas inspired):
//! - Input: 768 features per perspective (2 colors x 6 piece types x 64 squares)
//! - Feature Transformer: 768 -> 512 (`i16`, QA = 255), updated incrementally in O(1) via AVX2 SIMD
//! - Activation: Squared Clipped ReLU (SCReLU): clamp(x, 0, QA)^2
//! - Output Layer: 8 material-phase buckets (`(popcnt - 2) / 4`), quantized `i16` (QB = 64, SCALE = 400)
//! - Supports runtime loading via UCI `EvalFile` OR compile-time embedding via `--features embed-nnue`.

use crate::board::Board;
use crate::search::MAX_PLY;
use crate::types::{Color, Move, Piece, pop_lsb};
use std::sync::{Arc, OnceLock, RwLock};

pub const INPUT_SIZE: usize = 768;
pub const HIDDEN_SIZE: usize = 512;
pub const OUTPUT_BUCKETS: usize = 8;
pub const QA: i32 = 255;
pub const QB: i32 = 64;
pub const SCALE: i32 = 400;

pub const PAYLOAD_I16_COUNT: usize =
    INPUT_SIZE * HIDDEN_SIZE + HIDDEN_SIZE + OUTPUT_BUCKETS * (2 * HIDDEN_SIZE + 1);
pub const PAYLOAD_BYTES: usize = PAYLOAD_I16_COUNT * 2;

#[repr(C, align(32))]
pub struct NnueNetwork {
    pub ft_weights: [[i16; HIDDEN_SIZE]; INPUT_SIZE],
    pub ft_bias: [i16; HIDDEN_SIZE],
    pub out_weights: [[[i16; HIDDEN_SIZE]; 2]; OUTPUT_BUCKETS],
    pub out_bias: [i16; OUTPUT_BUCKETS],
}

#[derive(Clone)]
#[repr(C, align(32))]
pub struct Accumulator {
    pub vals: [[i16; HIDDEN_SIZE]; 2],
}

impl Default for Accumulator {
    fn default() -> Self {
        Accumulator {
            vals: [[0; HIDDEN_SIZE]; 2],
        }
    }
}

static LOADED_NET: RwLock<Option<Arc<NnueNetwork>>> = RwLock::new(None);
#[cfg(feature = "embed-nnue")]
static EMBEDDED_NET: OnceLock<Arc<NnueNetwork>> = OnceLock::new();
#[cfg(not(feature = "embed-nnue"))]
#[allow(dead_code)]
static _UNUSED_ONCE: OnceLock<()> = OnceLock::new();

fn parse_bytes(bytes: &[u8]) -> Result<Arc<NnueNetwork>, String> {
    if bytes.len() < PAYLOAD_BYTES {
        return Err(format!(
            "NNUE file too small: got {} bytes, expected at least {} bytes",
            bytes.len(),
            PAYLOAD_BYTES
        ));
    }

    let mut net = Box::new(NnueNetwork {
        ft_weights: [[0; HIDDEN_SIZE]; INPUT_SIZE],
        ft_bias: [0; HIDDEN_SIZE],
        out_weights: [[[0; HIDDEN_SIZE]; 2]; OUTPUT_BUCKETS],
        out_bias: [0; OUTPUT_BUCKETS],
    });

    let mut off = 0usize;
    let read_i16 = |b: &[u8], o: &mut usize| -> i16 {
        let v = i16::from_le_bytes([b[*o], b[*o + 1]]);
        *o += 2;
        v
    };

    for i in 0..INPUT_SIZE {
        for j in 0..HIDDEN_SIZE {
            net.ft_weights[i][j] = read_i16(bytes, &mut off);
        }
    }
    for j in 0..HIDDEN_SIZE {
        net.ft_bias[j] = read_i16(bytes, &mut off);
    }
    for b in 0..OUTPUT_BUCKETS {
        for p in 0..2 {
            for j in 0..HIDDEN_SIZE {
                net.out_weights[b][p][j] = read_i16(bytes, &mut off);
            }
        }
        net.out_bias[b] = read_i16(bytes, &mut off);
    }

    Ok(Arc::from(net))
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

#[inline(always)]
fn feature_index(perspective: usize, piece_color: usize, piece: usize, sq: usize) -> usize {
    let rel_color = if perspective == piece_color { 0 } else { 1 };
    let rel_sq = if perspective == 0 { sq } else { sq ^ 56 };
    rel_color * 384 + piece * 64 + rel_sq
}

#[inline(always)]
pub fn output_bucket(piece_count: u32) -> usize {
    ((piece_count.saturating_sub(2)) / 4).min((OUTPUT_BUCKETS - 1) as u32) as usize
}

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn vec_add_i16(dst: &mut [i16; HIDDEN_SIZE], delta: &[i16; HIDDEN_SIZE]) {
    use core::arch::x86_64::*;
    unsafe {
        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a = _mm256_load_si256(dst.as_ptr().add(i) as *const __m256i);
            let b = _mm256_load_si256(delta.as_ptr().add(i) as *const __m256i);
            _mm256_store_si256(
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
            let a = _mm256_load_si256(dst.as_ptr().add(i) as *const __m256i);
            let b = _mm256_load_si256(delta.as_ptr().add(i) as *const __m256i);
            _mm256_store_si256(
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
            let a = _mm256_load_si256(dst.as_ptr().add(i) as *const __m256i);
            let s = _mm256_load_si256(sub_v.as_ptr().add(i) as *const __m256i);
            let ad = _mm256_load_si256(add_v.as_ptr().add(i) as *const __m256i);
            let res = _mm256_add_epi16(_mm256_sub_epi16(a, s), ad);
            _mm256_store_si256(dst.as_mut_ptr().add(i) as *mut __m256i, res);
            i += 16;
        }
    }
}

#[inline(always)]
fn add_feature(acc: &mut Accumulator, net: &NnueNetwork, c: usize, p: usize, sq: usize) {
    let wi = feature_index(0, c, p, sq);
    let bi = feature_index(1, c, p, sq);
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_add_i16(&mut acc.vals[0], &net.ft_weights[wi]);
        vec_add_i16(&mut acc.vals[1], &net.ft_weights[bi]);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        acc.vals[0][j] = acc.vals[0][j].wrapping_add(net.ft_weights[wi][j]);
        acc.vals[1][j] = acc.vals[1][j].wrapping_add(net.ft_weights[bi][j]);
    }
}

#[inline(always)]
fn sub_feature(acc: &mut Accumulator, net: &NnueNetwork, c: usize, p: usize, sq: usize) {
    let wi = feature_index(0, c, p, sq);
    let bi = feature_index(1, c, p, sq);
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_sub_i16(&mut acc.vals[0], &net.ft_weights[wi]);
        vec_sub_i16(&mut acc.vals[1], &net.ft_weights[bi]);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        acc.vals[0][j] = acc.vals[0][j].wrapping_sub(net.ft_weights[wi][j]);
        acc.vals[1][j] = acc.vals[1][j].wrapping_sub(net.ft_weights[bi][j]);
    }
}

#[inline(always)]
fn move_feature(
    acc: &mut Accumulator,
    net: &NnueNetwork,
    c: usize,
    p_from: usize,
    from: usize,
    p_to: usize,
    to: usize,
) {
    let wf = feature_index(0, c, p_from, from);
    let wt = feature_index(0, c, p_to, to);
    let bf = feature_index(1, c, p_from, from);
    let bt = feature_index(1, c, p_to, to);
    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    unsafe {
        vec_sub_add_i16(&mut acc.vals[0], &net.ft_weights[wf], &net.ft_weights[wt]);
        vec_sub_add_i16(&mut acc.vals[1], &net.ft_weights[bf], &net.ft_weights[bt]);
    }
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    for j in 0..HIDDEN_SIZE {
        acc.vals[0][j] = acc.vals[0][j]
            .wrapping_sub(net.ft_weights[wf][j])
            .wrapping_add(net.ft_weights[wt][j]);
        acc.vals[1][j] = acc.vals[1][j]
            .wrapping_sub(net.ft_weights[bf][j])
            .wrapping_add(net.ft_weights[bt][j]);
    }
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
            let a0 = _mm256_load_si256(acc.as_ptr().add(i) as *const __m256i);
            let w0 = _mm256_load_si256(weights.as_ptr().add(i) as *const __m256i);
            let c0 = _mm256_min_epi16(_mm256_max_epi16(a0, zero), max_v);
            let p0 = _mm256_mullo_epi16(c0, w0);
            sum0 = _mm256_add_epi32(sum0, _mm256_madd_epi16(c0, p0));

            let a1 = _mm256_load_si256(acc.as_ptr().add(i + 16) as *const __m256i);
            let w1 = _mm256_load_si256(weights.as_ptr().add(i + 16) as *const __m256i);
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
    ply: usize,
}

#[allow(dead_code)]
impl NnueState {
    pub fn new() -> Self {
        NnueState {
            net: None,
            stack: vec![Accumulator::default(); MAX_PLY + 8],
            ply: 0,
        }
    }

    pub fn refresh(&mut self, board: &Board) {
        self.net = get_network();
        self.ply = 0;
        let Some(ref net) = self.net else { return };
        let acc = &mut self.stack[0];
        acc.vals[0] = net.ft_bias;
        acc.vals[1] = net.ft_bias;
        for c in 0..2 {
            for p in 0..6 {
                let mut bb = board.pieces[p] & board.colors[c];
                while bb != 0 {
                    let sq = pop_lsb(&mut bb);
                    add_feature(acc, net, c, p, sq);
                }
            }
        }
    }

    #[inline(always)]
    pub fn is_active(&self) -> bool {
        self.net.is_some()
    }

    #[inline]
    pub fn push_move(&mut self, board: &Board, m: Move) {
        let Some(ref net) = self.net else { return };
        let next_ply = self.ply + 1;
        self.stack[next_ply] = self.stack[self.ply].clone();
        let acc = &mut self.stack[next_ply];

        let us = board.side;
        let them = us.flip();
        let us_i = us.index();
        let them_i = them.index();
        let from = m.from_sq();
        let to = m.to_sq();
        let flags = m.flags();
        let moved = board.mailbox[from];

        if flags == Move::FLAG_EP_CAPTURE {
            let cap_sq = if us == Color::White { to - 8 } else { to + 8 };
            sub_feature(acc, net, them_i, Piece::Pawn.index(), cap_sq);
        } else {
            let cap = board.mailbox[to];
            if cap != Piece::None {
                sub_feature(acc, net, them_i, cap.index(), to);
            }
        }

        let dest_piece = if m.is_promotion() {
            m.promo_piece()
        } else {
            moved
        };
        move_feature(acc, net, us_i, moved.index(), from, dest_piece.index(), to);

        if flags == Move::FLAG_KING_CASTLE {
            let (rf, rt) = if us == Color::White { (7, 5) } else { (63, 61) };
            move_feature(acc, net, us_i, Piece::Rook.index(), rf, Piece::Rook.index(), rt);
        } else if flags == Move::FLAG_QUEEN_CASTLE {
            let (rf, rt) = if us == Color::White { (0, 3) } else { (56, 59) };
            move_feature(acc, net, us_i, Piece::Rook.index(), rf, Piece::Rook.index(), rt);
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
    let mut acc = Accumulator {
        vals: [net.ft_bias, net.ft_bias],
    };
    for c in 0..2 {
        for p in 0..6 {
            let mut bb = board.pieces[p] & board.colors[c];
            while bb != 0 {
                let sq = pop_lsb(&mut bb);
                add_feature(&mut acc, &net, c, p, sq);
            }
        }
    }
    Some(eval_from_acc(&acc, &net, board.side, board.occ().count_ones()))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::movegen::generate_all;
    use crate::types::MoveList;

    fn verify_incremental_rec(board: &mut Board, state: &mut NnueState, depth: u32) -> usize {
        let inc = state.evaluate(board).unwrap();
        let fresh = evaluate_nnue(board).unwrap();
        assert_eq!(inc, fresh, "Incremental NNUE mismatch on FEN {}", board.to_fen());
        if depth == 0 {
            return 1;
        }
        let mut list = MoveList::new();
        generate_all(board, &mut list);
        let mut count = 1;
        for &m in list.as_slice() {
            state.push_move(board, m);
            if board.make_move(m) {
                count += verify_incremental_rec(board, state, depth - 1);
                board.unmake_move(m);
            }
            state.pop_move();
        }
        count
    }

    #[test]
    fn incremental_matches_fresh_across_tricky_positions() {
        if load_from_file("spike_gen1.nnue").is_err() {
            return;
        }
        let fens = [
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        ];
        let mut total = 0;
        for fen in fens {
            let mut b = Board::from_fen(fen).unwrap();
            let mut st = NnueState::new();
            st.refresh(&b);
            total += verify_incremental_rec(&mut b, &mut st, 2);
        }
        println!("Verified {total} incremental NNUE positions with 0 cp drift!");
    }
}
