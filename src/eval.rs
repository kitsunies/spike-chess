use crate::attacks::{
    NOT_FILE_A, NOT_FILE_H, RANK_2, RANK_7, bishop_attacks, king_attacks, knight_attacks,
    pawn_attacks, rook_attacks, tables,
};
use crate::board::Board;
use crate::types::{Color, Move, Piece, pop_lsb};

pub const SEE_VAL: [i32; 7] = [100, 320, 330, 500, 950, 20000, 0];

const PHASE_WEIGHT: [i32; 6] = [0, 1, 1, 2, 4, 0];

// Tapered PeSTO material values (MG, EG)
const MG_VALUE: [i32; 6] = [82, 337, 365, 477, 1025, 0];
const EG_VALUE: [i32; 6] = [94, 281, 297, 512, 936, 0];

#[rustfmt::skip]
const MG_PAWN: [i32; 64] = [
      0,   0,   0,   0,   0,   0,   0,   0,
     98, 134,  61,  95,  68, 126,  34, -11,
     -6,   7,  26,  31,  65,  56,  25, -20,
    -14,  13,   6,  21,  23,  12,  17, -23,
    -27,  -2,  -5,  12,  17,   6,  10, -25,
    -26,  -4,  -4, -10,   3,   3,  33, -12,
    -35,  -1, -20, -23, -15,  24,  38, -22,
      0,   0,   0,   0,   0,   0,   0,   0,
];

#[rustfmt::skip]
const EG_PAWN: [i32; 64] = [
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0,
];

#[rustfmt::skip]
const MG_KNIGHT: [i32; 64] = [
   -167, -89, -34, -49,  61, -97, -15,-107,
    -73, -41,  72,  36,  23,  62,   7, -17,
    -47,  60,  37,  65,  84, 129,  73,  44,
     -9,  17,  19,  53,  37,  69,  18,  22,
    -13,   4,  16,  13,  28,  19,  21,  -8,
    -23,  -9,  12,  10,  19,  17,  25, -16,
    -29, -53, -12,  -3,  -1,  18, -14, -19,
   -105, -21, -58, -33, -17, -28, -19, -23,
];

#[rustfmt::skip]
const EG_KNIGHT: [i32; 64] = [
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64,
];

#[rustfmt::skip]
const MG_BISHOP: [i32; 64] = [
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21,
];

#[rustfmt::skip]
const EG_BISHOP: [i32; 64] = [
    -14, -21, -11,  -8,  -7,  -9, -17, -24,
     -8,  -4,   7, -12,  -3, -13,  -4, -14,
      2,  -8,   0,  -1,  -2,   6,   0,   4,
     -3,   9,  12,   9,  14,  10,   3,   2,
     -6,   3,  13,  19,   7,  10,  -3,  -9,
    -12,  -3,   8,  10,  13,   3,  -7, -15,
    -14, -18,  -7,  -1,   4,  -9, -15, -27,
    -23,  -9, -23,  -5,  -9, -16,  -5, -17,
];

#[rustfmt::skip]
const MG_ROOK: [i32; 64] = [
     32,  42,  32,  51,  63,   9,  31,  43,
     27,  32,  58,  62,  80,  67,  26,  44,
     -5,  19,  26,  36,  17,  45,  61,  16,
    -24, -11,   7,  26,  24,  35,  -8, -20,
    -36, -26, -12,  -1,   9,  -7,   6, -23,
    -45, -25, -16, -17,   3,   0,  -5, -33,
    -44, -16, -20,  -9,  -1,  11,  -6, -71,
    -19, -13,   1,  17,  16,   7, -37, -26,
];

#[rustfmt::skip]
const EG_ROOK: [i32; 64] = [
     13,  10,  18,  15,  12,  12,   8,   5,
     11,  13,  13,  11,  -3,   3,   8,   3,
      7,   7,   7,   5,   4,  -3,  -5,  -3,
      4,   3,  13,   1,   2,   1,  -1,   2,
      3,   5,   8,   4,  -5,  -6,  -8, -11,
     -4,   0,  -5,  -1,  -7, -12,  -8, -16,
     -6,  -6,   0,   2,  -9,  -9, -11,  -3,
     -9,   2,   3,  -1,  -5, -13,   4, -20,
];

#[rustfmt::skip]
const MG_QUEEN: [i32; 64] = [
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50,
];

#[rustfmt::skip]
const EG_QUEEN: [i32; 64] = [
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41,
];

#[rustfmt::skip]
const MG_KING: [i32; 64] = [
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14,
];

#[rustfmt::skip]
const EG_KING: [i32; 64] = [
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43,
];

const MG_PST: [[i32; 64]; 6] = [
    MG_PAWN, MG_KNIGHT, MG_BISHOP, MG_ROOK, MG_QUEEN, MG_KING,
];
const EG_PST: [[i32; 64]; 6] = [
    EG_PAWN, EG_KNIGHT, EG_BISHOP, EG_ROOK, EG_QUEEN, EG_KING,
];

const PASSED_MG: [i32; 8] = [0, 5, 10, 20, 42, 78, 130, 0];
const PASSED_EG: [i32; 8] = [0, 10, 22, 44, 76, 130, 210, 0];

// Per-thread Pawn Structure Hash Table (16,384 entries = 512 KB, >95% hit rate!)
const PAWN_TABLE_SIZE: usize = 16_384;
const PAWN_TABLE_MASK: usize = PAWN_TABLE_SIZE - 1;

#[derive(Copy, Clone, Default)]
pub struct PawnEntry {
    pub hash: u64,
    pub mg: i32,
    pub eg: i32,
    pub passed: [u64; 2],
}

pub struct PawnTable {
    entries: Vec<PawnEntry>,
}

impl PawnTable {
    pub fn new() -> Self {
        PawnTable {
            entries: vec![PawnEntry::default(); PAWN_TABLE_SIZE],
        }
    }

    #[inline]
    pub fn probe_or_compute(&mut self, board: &Board) -> PawnEntry {
        let idx = (board.pawn_hash as usize) & PAWN_TABLE_MASK;
        let slot = unsafe { self.entries.get_unchecked_mut(idx) };
        if slot.hash == board.pawn_hash && board.pawn_hash != 0 {
            return *slot;
        }

        let t = tables();
        let wpawns = board.piece_bb(Color::White, Piece::Pawn);
        let bpawns = board.piece_bb(Color::Black, Piece::Pawn);

        let mut mg = [0i32; 2];
        let mut eg = [0i32; 2];
        let mut passed = [0u64; 2];

        for c_idx in 0..2 {
            let own_pawns = if c_idx == 0 { wpawns } else { bpawns };
            let enemy_pawns = if c_idx == 0 { bpawns } else { wpawns };

            // Pawn phalanx (side-by-side pawns on same rank)
            let phalanx = own_pawns & (((own_pawns & NOT_FILE_H) << 1) | ((own_pawns & NOT_FILE_A) >> 1));

            let mut bb = own_pawns;
            while bb != 0 {
                let sq = pop_lsb(&mut bb);
                let bit = 1u64 << sq;
                let pst_sq = if c_idx == 0 { sq ^ 56 } else { sq };
                mg[c_idx] += MG_VALUE[0] + MG_PST[0][pst_sq];
                eg[c_idx] += EG_VALUE[0] + EG_PST[0][pst_sq];

                let f = sq & 7;
                let rel_rank = if c_idx == 0 { sq >> 3 } else { 7 - (sq >> 3) };

                // Passed pawn
                if (t.passed_mask[c_idx][sq] & enemy_pawns) == 0 {
                    passed[c_idx] |= bit;
                    mg[c_idx] += PASSED_MG[rel_rank];
                    eg[c_idx] += PASSED_EG[rel_rank];
                }
                // Isolated pawn
                if (t.adjacent_files[f] & own_pawns) == 0 {
                    mg[c_idx] -= 12;
                    eg[c_idx] -= 15;
                }
                // Doubled pawn
                if (t.file_mask[f] & own_pawns).count_ones() > 1 {
                    mg[c_idx] -= 9;
                    eg[c_idx] -= 15;
                }
                // Protected pawn
                if (pawn_attacks(1 - c_idx, sq) & own_pawns) != 0 {
                    mg[c_idx] += 10;
                    eg[c_idx] += 8;
                }
                // Phalanx bonus
                if (phalanx & bit) != 0 {
                    mg[c_idx] += 5;
                    eg[c_idx] += 4;
                }
            }
        }

        let entry = PawnEntry {
            hash: board.pawn_hash,
            mg: mg[0] - mg[1],
            eg: eg[0] - eg[1],
            passed,
        };
        *slot = entry;
        entry
    }
}

#[inline(always)]
fn center_manhattan(sq: usize) -> i32 {
    let f = (sq & 7) as i32;
    let r = (sq >> 3) as i32;
    let fd = if f < 4 { 3 - f } else { f - 4 };
    let rd = if r < 4 { 3 - r } else { r - 4 };
    fd + rd
}

#[inline(always)]
fn manhattan(a: usize, b: usize) -> i32 {
    let df = ((a & 7) as i32 - (b & 7) as i32).abs();
    let dr = ((a >> 3) as i32 - (b >> 3) as i32).abs();
    df + dr
}

#[inline(always)]
fn chebyshev(a: usize, b: usize) -> i32 {
    let df = ((a & 7) as i32 - (b & 7) as i32).abs();
    let dr = ((a >> 3) as i32 - (b >> 3) as i32).abs();
    df.max(dr)
}

/// Evaluate position (uses NNUE if loaded + compiled with `--features nnue`, else classical).
pub fn evaluate(board: &Board, pawn_table: &mut PawnTable) -> i32 {
    #[cfg(feature = "nnue")]
    if let Some(score) = crate::nnue::evaluate_nnue(board) {
        return score;
    }
    evaluate_classical(board, pawn_table)
}

pub fn evaluate_classical(board: &Board, pawn_table: &mut PawnTable) -> i32 {
    let t = tables();
    let occ = board.occ();

    let pawn_entry = pawn_table.probe_or_compute(board);
    let mut mg = [pawn_entry.mg, 0];
    let mut eg = [pawn_entry.eg, 0];
    let mut phase = 0i32;

    let wpawns = board.piece_bb(Color::White, Piece::Pawn);
    let bpawns = board.piece_bb(Color::Black, Piece::Pawn);
    let all_pawns = wpawns | bpawns;

    // Pawn attacks bitboards for outpost & threat detection
    let wpawn_atks = ((wpawns & NOT_FILE_A) << 7) | ((wpawns & NOT_FILE_H) << 9);
    let bpawn_atks = ((bpawns & NOT_FILE_H) >> 7) | ((bpawns & NOT_FILE_A) >> 9);
    let pawn_atks = [wpawn_atks, bpawn_atks];

    let ksq = [board.king_sq(Color::White), board.king_sq(Color::Black)];
    let king_zone = [
        king_attacks(ksq[0]) | (1u64 << ksq[0]),
        king_attacks(ksq[1]) | (1u64 << ksq[1]),
    ];

    let mut king_attack_weight = [0i32; 2];
    let mut king_attackers = [0i32; 2];

    for c_idx in 0..2 {
        let color = if c_idx == 0 {
            Color::White
        } else {
            Color::Black
        };
        let enemy_idx = 1 - c_idx;
        let own = board.colors[c_idx];
        let own_pawns = if c_idx == 0 { wpawns } else { bpawns };
        let enemy_pawns = if c_idx == 0 { bpawns } else { wpawns };
        let enemy_kzone = king_zone[enemy_idx];
        let safe_mob = !own & !pawn_atks[enemy_idx];

        // Pawn threats on enemy non-pawn pieces
        let enemy_non_pawns = board.colors[enemy_idx] & !enemy_pawns & !board.pieces[Piece::King.index()];
        let threatened = (pawn_atks[c_idx] & enemy_non_pawns).count_ones() as i32;
        mg[c_idx] += threatened * 22;
        eg[c_idx] += threatened * 14;

        // Dynamic passed pawn evaluation (king proximity + unblocked path)
        let mut passers = pawn_entry.passed[c_idx];
        while passers != 0 {
            let sq = pop_lsb(&mut passers);
            let rel_rank = if c_idx == 0 { sq >> 3 } else { 7 - (sq >> 3) };
            if rel_rank >= 3 {
                let weight = (rel_rank as i32 - 2) * (rel_rank as i32 - 2);
                let stop_sq = if c_idx == 0 { sq + 8 } else { sq - 8 };
                // Unblocked passed pawn
                if (occ & (1u64 << stop_sq)) == 0 {
                    mg[c_idx] += weight * 3;
                    eg[c_idx] += weight * 6;
                }
                // King proximity in endgame (own king close, enemy king far)
                let own_dist = chebyshev(ksq[c_idx], stop_sq);
                let enemy_dist = chebyshev(ksq[enemy_idx], stop_sq);
                eg[c_idx] += (enemy_dist * 5 - own_dist * 2) * (rel_rank as i32 - 2);
            }
        }

        // Knights
        let mut knights = board.piece_bb(color, Piece::Knight);
        while knights != 0 {
            let sq = pop_lsb(&mut knights);
            let pst_sq = if c_idx == 0 { sq ^ 56 } else { sq };
            phase += PHASE_WEIGHT[1];
            mg[c_idx] += MG_VALUE[1] + MG_PST[1][pst_sq];
            eg[c_idx] += EG_VALUE[1] + EG_PST[1][pst_sq];

            let atks = knight_attacks(sq);
            let mob = (atks & safe_mob).count_ones() as i32;
            mg[c_idx] += (mob - 4) * 5;
            eg[c_idx] += (mob - 4) * 4;

            // Outpost knight (ranks 4..6, defended by own pawn, not attacked by enemy pawn)
            let rel_rank = if c_idx == 0 { sq >> 3 } else { 7 - (sq >> 3) };
            let bit = 1u64 << sq;
            if (3..=5).contains(&rel_rank)
                && (pawn_atks[c_idx] & bit) != 0
                && (t.passed_mask[c_idx][sq] & t.adjacent_files[sq & 7] & enemy_pawns) == 0
            {
                mg[c_idx] += 24;
                eg[c_idx] += 14;
            }

            if (atks & enemy_kzone) != 0 {
                king_attackers[c_idx] += 1;
                king_attack_weight[c_idx] += 2 * (atks & enemy_kzone).count_ones() as i32;
            }
        }

        // Bishops
        let bishops = board.piece_bb(color, Piece::Bishop);
        if bishops.count_ones() >= 2 {
            mg[c_idx] += 32;
            eg[c_idx] += 50;
        }
        let mut bb = bishops;
        while bb != 0 {
            let sq = pop_lsb(&mut bb);
            let pst_sq = if c_idx == 0 { sq ^ 56 } else { sq };
            phase += PHASE_WEIGHT[2];
            mg[c_idx] += MG_VALUE[2] + MG_PST[2][pst_sq];
            eg[c_idx] += EG_VALUE[2] + EG_PST[2][pst_sq];

            let atks = bishop_attacks(sq, occ);
            let mob = (atks & safe_mob).count_ones() as i32;
            mg[c_idx] += (mob - 6) * 4;
            eg[c_idx] += (mob - 6) * 4;

            if (atks & enemy_kzone) != 0 {
                king_attackers[c_idx] += 1;
                king_attack_weight[c_idx] += 2 * (atks & enemy_kzone).count_ones() as i32;
            }
        }

        // Rooks
        let mut rooks = board.piece_bb(color, Piece::Rook);
        let seventh = if c_idx == 0 { RANK_7 } else { RANK_2 };
        while rooks != 0 {
            let sq = pop_lsb(&mut rooks);
            let pst_sq = if c_idx == 0 { sq ^ 56 } else { sq };
            phase += PHASE_WEIGHT[3];
            mg[c_idx] += MG_VALUE[3] + MG_PST[3][pst_sq];
            eg[c_idx] += EG_VALUE[3] + EG_PST[3][pst_sq];

            let f = sq & 7;
            if (t.file_mask[f] & all_pawns) == 0 {
                mg[c_idx] += 26;
                eg[c_idx] += 12;
            } else if (t.file_mask[f] & own_pawns) == 0 {
                mg[c_idx] += 13;
                eg[c_idx] += 6;
            }
            if ((1u64 << sq) & seventh) != 0 {
                mg[c_idx] += 20;
                eg[c_idx] += 28;
            }

            let atks = rook_attacks(sq, occ);
            let mob = (atks & !own).count_ones() as i32;
            mg[c_idx] += (mob - 7) * 2;
            eg[c_idx] += (mob - 7) * 3;

            if (atks & enemy_kzone) != 0 {
                king_attackers[c_idx] += 1;
                king_attack_weight[c_idx] += 3 * (atks & enemy_kzone).count_ones() as i32;
            }
        }

        // Queens
        let mut queens = board.piece_bb(color, Piece::Queen);
        while queens != 0 {
            let sq = pop_lsb(&mut queens);
            let pst_sq = if c_idx == 0 { sq ^ 56 } else { sq };
            phase += PHASE_WEIGHT[4];
            mg[c_idx] += MG_VALUE[4] + MG_PST[4][pst_sq];
            eg[c_idx] += EG_VALUE[4] + EG_PST[4][pst_sq];

            let atks = rook_attacks(sq, occ) | bishop_attacks(sq, occ);
            let mob = (atks & !own).count_ones() as i32;
            mg[c_idx] += (mob - 14) * 1;
            eg[c_idx] += (mob - 14) * 2;

            if (atks & enemy_kzone) != 0 {
                king_attackers[c_idx] += 1;
                king_attack_weight[c_idx] += 5 * (atks & enemy_kzone).count_ones() as i32;
            }
        }

        // King PST + Pawn Shield + Open File Exposure
        let my_ksq = ksq[c_idx];
        let pst_sq = if c_idx == 0 { my_ksq ^ 56 } else { my_ksq };
        mg[c_idx] += MG_PST[5][pst_sq];
        eg[c_idx] += EG_PST[5][pst_sq];

        let kf = my_ksq & 7;
        let kr = my_ksq >> 3;
        if (c_idx == 0 && kr <= 1) || (c_idx == 1 && kr >= 6) {
            let shield_rank = if c_idx == 0 { kr + 1 } else { kr - 1 };
            let shield_files = t.file_mask[kf] | t.adjacent_files[kf];
            let shield_mask = shield_files & (0xFFu64 << (shield_rank * 8));
            let shield_cnt = (shield_mask & own_pawns).count_ones() as i32;
            mg[c_idx] += shield_cnt * 13;

            if (t.file_mask[kf] & own_pawns) == 0 {
                mg[c_idx] -= 20;
            }
            if (t.file_mask[kf] & all_pawns) == 0 {
                mg[c_idx] -= 12;
            }
        }
    }

    // Quadratic King Safety scaling (when >= 2 enemy pieces coordinate on the king zone)
    for c_idx in 0..2 {
        if king_attackers[c_idx] >= 2 {
            let w = king_attack_weight[c_idx].min(40);
            mg[c_idx] += (w * w) / 4;
        }
    }

    let mg_phase = phase.min(24);
    let eg_phase = 24 - mg_phase;

    let mg_score = mg[0] - mg[1];
    let eg_score = eg[0] - eg[1];

    let mut score = (mg_score * mg_phase + eg_score * eg_phase) / 24;

    // Endgame mop-up: drive losing king to corner & bring winning king close
    if mg_phase <= 6 && eg_score.abs() >= 300 {
        let dist = manhattan(ksq[0], ksq[1]);
        if eg_score > 0 {
            let mopup = center_manhattan(ksq[1]) * 14 + (14 - dist) * 6;
            score += (mopup * eg_phase) / 24;
        } else {
            let mopup = center_manhattan(ksq[0]) * 14 + (14 - dist) * 6;
            score -= (mopup * eg_phase) / 24;
        }
    }

    let tempo = 12;
    if board.side == Color::White {
        score + tempo
    } else {
        -score + tempo
    }
}

#[inline]
fn attackers_to(board: &Board, sq: usize, occ: u64) -> u64 {
    let pawns = (pawn_attacks(1, sq) & board.piece_bb(Color::White, Piece::Pawn))
        | (pawn_attacks(0, sq) & board.piece_bb(Color::Black, Piece::Pawn));
    let knights = knight_attacks(sq) & board.pieces[Piece::Knight.index()];
    let kings = king_attacks(sq) & board.pieces[Piece::King.index()];
    let bq = board.pieces[Piece::Bishop.index()] | board.pieces[Piece::Queen.index()];
    let rq = board.pieces[Piece::Rook.index()] | board.pieces[Piece::Queen.index()];
    (pawns | knights | kings | (bishop_attacks(sq, occ) & bq) | (rook_attacks(sq, occ) & rq)) & occ
}

pub fn see_ge(board: &Board, m: Move, threshold: i32) -> bool {
    let from = m.from_sq();
    let to = m.to_sq();
    let mut next_victim = if m.is_promotion() {
        m.promo_piece()
    } else {
        board.mailbox[from]
    };

    let mut balance = if m.is_ep() {
        SEE_VAL[Piece::Pawn.index()]
    } else {
        SEE_VAL[board.mailbox[to].index()]
    };
    if m.is_promotion() {
        balance += SEE_VAL[m.promo_piece().index()] - SEE_VAL[Piece::Pawn.index()];
    }
    balance -= threshold;

    if balance < 0 {
        return false;
    }

    balance -= SEE_VAL[next_victim.index()];
    if balance >= 0 {
        return true;
    }

    let mut occ = (board.occ() ^ (1u64 << from)) | (1u64 << to);
    if m.is_ep() {
        let cap_sq = if board.side == Color::White {
            to - 8
        } else {
            to + 8
        };
        occ ^= 1u64 << cap_sq;
    }

    let mut attackers = attackers_to(board, to, occ);
    let bq = board.pieces[Piece::Bishop.index()] | board.pieces[Piece::Queen.index()];
    let rq = board.pieces[Piece::Rook.index()] | board.pieces[Piece::Queen.index()];
    let mut stm = board.side.flip();

    loop {
        let my_attackers = attackers & board.colors[stm.index()];
        if my_attackers == 0 {
            break;
        }

        let mut attacker_sq = 64usize;
        let mut attacker_piece = Piece::None;
        for &p in &Piece::ALL {
            let subset = my_attackers & board.pieces[p.index()];
            if subset != 0 {
                attacker_sq = subset.trailing_zeros() as usize;
                attacker_piece = p;
                break;
            }
        }
        if attacker_sq == 64 {
            break;
        }

        occ ^= 1u64 << attacker_sq;
        if attacker_piece == Piece::Pawn
            || attacker_piece == Piece::Bishop
            || attacker_piece == Piece::Queen
        {
            attackers |= bishop_attacks(to, occ) & bq;
        }
        if attacker_piece == Piece::Rook || attacker_piece == Piece::Queen {
            attackers |= rook_attacks(to, occ) & rq;
        }
        attackers &= occ;

        stm = stm.flip();
        balance = -balance - 1 - SEE_VAL[attacker_piece.index()];
        if balance >= 0 {
            if attacker_piece == Piece::King && (attackers & board.colors[stm.index()]) != 0 {
                stm = stm.flip();
            }
            break;
        }
        next_victim = attacker_piece;
        let _ = next_victim;
    }

    stm != board.side
}
