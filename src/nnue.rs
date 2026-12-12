//! Quantized Perspective NNUE: (768 -> HIDDEN)x2 -> 1 with SCReLU activation.
//!
//! Designed for ultra-fast CPU inference:
//! - Weights quantized to `i16` (QA = 255, QB = 64, SCALE = 400)
//! - Explicit AVX2 SIMD inner loop on x86_64 (16x i16 MACs per cycle) with automatic scalar fallback
//! - Loadable at runtime via `setoption name EvalFile value <path>` or compiled-in via `train/train_nnue.py`.

use crate::board::Board;
use crate::types::{Color, Piece, pop_lsb};
use std::sync::RwLock;

pub const INPUT_SIZE: usize = 768;
pub const HIDDEN_SIZE: usize = 256;
pub const QA: i32 = 255;
pub const QB: i32 = 64;
pub const SCALE: i32 = 400;

#[repr(C, align(32))]
pub struct NnueNetwork {
    pub ft_weights: [[i16; HIDDEN_SIZE]; INPUT_SIZE],
    pub ft_bias: [i16; HIDDEN_SIZE],
    pub out_weights: [[i16; HIDDEN_SIZE]; 2],
    pub out_bias: i16,
}

static LOADED_NET: RwLock<Option<Box<NnueNetwork>>> = RwLock::new(None);

pub fn load_from_file(path: &str) -> Result<(), String> {
    let bytes = std::fs::read(path).map_err(|e| format!("Failed to read NNUE file: {e}"))?;
    let expected = std::mem::size_of::<NnueNetwork>();
    if bytes.len() < expected {
        return Err(format!(
            "NNUE file too small: got {} bytes, expected at least {} bytes",
            bytes.len(),
            expected
        ));
    }

    let mut net = Box::new(NnueNetwork {
        ft_weights: [[0; HIDDEN_SIZE]; INPUT_SIZE],
        ft_bias: [0; HIDDEN_SIZE],
        out_weights: [[0; HIDDEN_SIZE]; 2],
        out_bias: 0,
    });

    let mut off = 0usize;
    let read_i16 = |b: &[u8], o: &mut usize| -> i16 {
        let v = i16::from_le_bytes([b[*o], b[*o + 1]]);
        *o += 2;
        v
    };

    for i in 0..INPUT_SIZE {
        for j in 0..HIDDEN_SIZE {
            net.ft_weights[i][j] = read_i16(&bytes, &mut off);
        }
    }
    for j in 0..HIDDEN_SIZE {
        net.ft_bias[j] = read_i16(&bytes, &mut off);
    }
    for p in 0..2 {
        for j in 0..HIDDEN_SIZE {
            net.out_weights[p][j] = read_i16(&bytes, &mut off);
        }
    }
    net.out_bias = read_i16(&bytes, &mut off);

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

#[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
#[target_feature(enable = "avx2")]
#[inline]
unsafe fn screlu_dot_avx2(acc: &[i16; HIDDEN_SIZE], weights: &[i16; HIDDEN_SIZE]) -> i32 {
    use core::arch::x86_64::*;
    unsafe {
        let zero = _mm256_setzero_si256();
        let max_v = _mm256_set1_epi16(QA as i16);
        let mut sum = _mm256_setzero_si256();

        let mut i = 0;
        while i < HIDDEN_SIZE {
            let a = _mm256_load_si256(acc.as_ptr().add(i) as *const __m256i);
            let w = _mm256_load_si256(weights.as_ptr().add(i) as *const __m256i);
            let clamped = _mm256_min_epi16(_mm256_max_epi16(a, zero), max_v);
            let prod = _mm256_mullo_epi16(clamped, w);
            let sq_acc = _mm256_madd_epi16(clamped, prod);
            sum = _mm256_add_epi32(sum, sq_acc);
            i += 16;
        }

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

pub fn evaluate_nnue(board: &Board) -> Option<i32> {
    let guard = LOADED_NET.read().ok()?;
    let net = guard.as_ref()?;

    #[repr(C, align(32))]
    struct AlignedAcc([i16; HIDDEN_SIZE]);

    let mut white_acc = AlignedAcc(net.ft_bias);
    let mut black_acc = AlignedAcc(net.ft_bias);

    for c in 0..2 {
        for p in 0..6 {
            let mut bb = board.pieces[p] & board.colors[c];
            while bb != 0 {
                let sq = pop_lsb(&mut bb);
                let wi = feature_index(0, c, p, sq);
                let bi = feature_index(1, c, p, sq);
                let ww = &net.ft_weights[wi];
                let bw = &net.ft_weights[bi];
                for j in 0..HIDDEN_SIZE {
                    white_acc.0[j] = white_acc.0[j].wrapping_add(ww[j]);
                    black_acc.0[j] = black_acc.0[j].wrapping_add(bw[j]);
                }
            }
        }
    }

    let (us_acc, them_acc) = if board.side == Color::White {
        (&white_acc.0, &black_acc.0)
    } else {
        (&black_acc.0, &white_acc.0)
    };

    #[cfg(all(target_arch = "x86_64", target_feature = "avx2"))]
    let sum = unsafe {
        screlu_dot_avx2(us_acc, &net.out_weights[0])
            + screlu_dot_avx2(them_acc, &net.out_weights[1])
    };
    #[cfg(not(all(target_arch = "x86_64", target_feature = "avx2")))]
    let sum = screlu_dot_scalar(us_acc, &net.out_weights[0])
        + screlu_dot_scalar(them_acc, &net.out_weights[1]);

    let eval = (sum / QA + net.out_bias as i32) * SCALE / (QA * QB);
    let _ = Piece::Pawn;
    Some(eval)
}
