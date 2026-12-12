use std::sync::OnceLock;

pub const FILE_A: u64 = 0x0101_0101_0101_0101;
pub const FILE_B: u64 = FILE_A << 1;
pub const FILE_G: u64 = FILE_A << 6;
pub const FILE_H: u64 = FILE_A << 7;
pub const NOT_FILE_A: u64 = !FILE_A;
pub const NOT_FILE_H: u64 = !FILE_H;
pub const NOT_FILE_AB: u64 = !(FILE_A | FILE_B);
pub const NOT_FILE_GH: u64 = !(FILE_G | FILE_H);

pub const RANK_1: u64 = 0x0000_0000_0000_00FF;
pub const RANK_2: u64 = RANK_1 << 8;
pub const RANK_3: u64 = RANK_1 << 16;
#[allow(dead_code)]
pub const RANK_4: u64 = RANK_1 << 24;
#[allow(dead_code)]
pub const RANK_5: u64 = RANK_1 << 32;
pub const RANK_6: u64 = RANK_1 << 40;
pub const RANK_7: u64 = RANK_1 << 48;
#[allow(dead_code)]
pub const RANK_8: u64 = RANK_1 << 56;

#[derive(Copy, Clone)]
#[allow(dead_code)]
pub struct MagicEntry {
    pub mask: u64,
    pub magic: u64,
    pub shift: u32,
    pub offset: usize,
}

#[allow(dead_code)]
pub struct AttackTables {
    pub pawn: [[u64; 64]; 2],
    pub knight: [u64; 64],
    pub king: [u64; 64],
    pub rook_entries: [MagicEntry; 64],
    pub bishop_entries: [MagicEntry; 64],
    pub rook_attacks: Vec<u64>,
    pub bishop_attacks: Vec<u64>,
    pub between: [[u64; 64]; 64],
    pub line: [[u64; 64]; 64],
    pub passed_mask: [[u64; 64]; 2],
    pub adjacent_files: [u64; 8],
    pub file_mask: [u64; 8],
}

static TABLES: OnceLock<AttackTables> = OnceLock::new();

#[inline(always)]
pub fn tables() -> &'static AttackTables {
    TABLES.get_or_init(init_tables)
}

#[inline(always)]
pub fn pawn_attacks(color: usize, sq: usize) -> u64 {
    unsafe { *tables().pawn.get_unchecked(color).get_unchecked(sq) }
}

#[inline(always)]
pub fn knight_attacks(sq: usize) -> u64 {
    unsafe { *tables().knight.get_unchecked(sq) }
}

#[inline(always)]
pub fn king_attacks(sq: usize) -> u64 {
    unsafe { *tables().king.get_unchecked(sq) }
}

#[inline(always)]
pub fn rook_attacks(sq: usize, occ: u64) -> u64 {
    let t = tables();
    unsafe {
        let e = t.rook_entries.get_unchecked(sq);
        #[cfg(all(target_arch = "x86_64", target_feature = "bmi2"))]
        let idx = core::arch::x86_64::_pext_u64(occ, e.mask) as usize;
        #[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
        let idx = (((occ & e.mask).wrapping_mul(e.magic)) >> e.shift) as usize;
        *t.rook_attacks.get_unchecked(e.offset + idx)
    }
}

#[inline(always)]
pub fn bishop_attacks(sq: usize, occ: u64) -> u64 {
    let t = tables();
    unsafe {
        let e = t.bishop_entries.get_unchecked(sq);
        #[cfg(all(target_arch = "x86_64", target_feature = "bmi2"))]
        let idx = core::arch::x86_64::_pext_u64(occ, e.mask) as usize;
        #[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
        let idx = (((occ & e.mask).wrapping_mul(e.magic)) >> e.shift) as usize;
        *t.bishop_attacks.get_unchecked(e.offset + idx)
    }
}

#[inline(always)]
pub fn queen_attacks(sq: usize, occ: u64) -> u64 {
    rook_attacks(sq, occ) | bishop_attacks(sq, occ)
}

fn rook_mask(sq: usize) -> u64 {
    let r = (sq / 8) as i32;
    let f = (sq % 8) as i32;
    let mut m = 0u64;
    for rr in (r + 1)..7 {
        m |= 1u64 << (rr * 8 + f);
    }
    for rr in (1..r).rev() {
        m |= 1u64 << (rr * 8 + f);
    }
    for ff in (f + 1)..7 {
        m |= 1u64 << (r * 8 + ff);
    }
    for ff in (1..f).rev() {
        m |= 1u64 << (r * 8 + ff);
    }
    m
}

fn bishop_mask(sq: usize) -> u64 {
    let r = (sq / 8) as i32;
    let f = (sq % 8) as i32;
    let mut m = 0u64;
    for (dr, df) in [(1, 1), (1, -1), (-1, 1), (-1, -1)] {
        let mut rr = r + dr;
        let mut ff = f + df;
        while rr > 0 && rr < 7 && ff > 0 && ff < 7 {
            m |= 1u64 << (rr * 8 + ff);
            rr += dr;
            ff += df;
        }
    }
    m
}

fn rook_attacks_slow(sq: usize, occ: u64) -> u64 {
    let r = (sq / 8) as i32;
    let f = (sq % 8) as i32;
    let mut a = 0u64;
    for (dr, df) in [(1, 0), (-1, 0), (0, 1), (0, -1)] {
        let mut rr = r + dr;
        let mut ff = f + df;
        while (0..8).contains(&rr) && (0..8).contains(&ff) {
            let bit = 1u64 << (rr * 8 + ff);
            a |= bit;
            if (occ & bit) != 0 {
                break;
            }
            rr += dr;
            ff += df;
        }
    }
    a
}

fn bishop_attacks_slow(sq: usize, occ: u64) -> u64 {
    let r = (sq / 8) as i32;
    let f = (sq % 8) as i32;
    let mut a = 0u64;
    for (dr, df) in [(1, 1), (1, -1), (-1, 1), (-1, -1)] {
        let mut rr = r + dr;
        let mut ff = f + df;
        while (0..8).contains(&rr) && (0..8).contains(&ff) {
            let bit = 1u64 << (rr * 8 + ff);
            a |= bit;
            if (occ & bit) != 0 {
                break;
            }
            rr += dr;
            ff += df;
        }
    }
    a
}

#[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
fn rng_next(state: &mut u64) -> u64 {
    let mut x = *state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    x.wrapping_mul(0x2545_F491_4F6C_DD1D)
}

#[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
fn random_sparse(state: &mut u64) -> u64 {
    rng_next(state) & rng_next(state) & rng_next(state)
}

fn build_slider_tables(is_rook: bool) -> ([MagicEntry; 64], Vec<u64>) {
    let mut entries = [MagicEntry {
        mask: 0,
        magic: 0,
        shift: 0,
        offset: 0,
    }; 64];
    let mut table = Vec::with_capacity(if is_rook { 102_400 } else { 5_248 });
    #[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
    let mut seed = if is_rook {
        0x1234_5678_9ABC_DEF0u64
    } else {
        0x0FED_CBA9_8765_4321u64
    };

    for sq in 0..64 {
        let mask = if is_rook {
            rook_mask(sq)
        } else {
            bishop_mask(sq)
        };
        let bits = mask.count_ones();
        let size = 1usize << bits;
        let offset = table.len();

        #[cfg(all(target_arch = "x86_64", target_feature = "bmi2"))]
        {
            table.resize(offset + size, 0u64);
            let mut sub = 0u64;
            loop {
                let idx = unsafe { core::arch::x86_64::_pext_u64(sub, mask) } as usize;
                let atk = if is_rook {
                    rook_attacks_slow(sq, sub)
                } else {
                    bishop_attacks_slow(sq, sub)
                };
                table[offset + idx] = atk;
                sub = sub.wrapping_sub(mask) & mask;
                if sub == 0 {
                    break;
                }
            }
            entries[sq] = MagicEntry {
                mask,
                magic: 0,
                shift: 64 - bits,
                offset,
            };
        }

        #[cfg(not(all(target_arch = "x86_64", target_feature = "bmi2")))]
        {
            let shift = 64 - bits;
            let mut occupancies = Vec::with_capacity(size);
            let mut attacks = Vec::with_capacity(size);
            let mut sub = 0u64;
            loop {
                occupancies.push(sub);
                attacks.push(if is_rook {
                    rook_attacks_slow(sq, sub)
                } else {
                    bishop_attacks_slow(sq, sub)
                });
                sub = sub.wrapping_sub(mask) & mask;
                if sub == 0 {
                    break;
                }
            }

            let mut used = vec![0u64; size];
            let mut epoch = vec![0u32; size];
            let mut cur_epoch = 0u32;
            let magic = loop {
                let cand = random_sparse(&mut seed);
                if (mask.wrapping_mul(cand) & 0xFF00_0000_0000_0000).count_ones() < 6 {
                    continue;
                }
                cur_epoch = cur_epoch.wrapping_add(1);
                if cur_epoch == 0 {
                    epoch.fill(0);
                    cur_epoch = 1;
                }
                let mut ok = true;
                for i in 0..size {
                    let idx = (occupancies[i].wrapping_mul(cand) >> shift) as usize;
                    if epoch[idx] != cur_epoch {
                        epoch[idx] = cur_epoch;
                        used[idx] = attacks[i];
                    } else if used[idx] != attacks[i] {
                        ok = false;
                        break;
                    }
                }
                if ok {
                    break cand;
                }
            };

            table.extend_from_slice(&used);
            entries[sq] = MagicEntry {
                mask,
                magic,
                shift,
                offset,
            };
        }
    }

    (entries, table)
}

fn init_tables() -> AttackTables {
    let mut pawn = [[0u64; 64]; 2];
    let mut knight = [0u64; 64];
    let mut king = [0u64; 64];

    for sq in 0..64 {
        let bb = 1u64 << sq;
        pawn[0][sq] = ((bb & NOT_FILE_A) << 7) | ((bb & NOT_FILE_H) << 9);
        pawn[1][sq] = ((bb & NOT_FILE_H) >> 7) | ((bb & NOT_FILE_A) >> 9);

        knight[sq] = ((bb & NOT_FILE_H) << 17)
            | ((bb & NOT_FILE_A) << 15)
            | ((bb & NOT_FILE_GH) << 10)
            | ((bb & NOT_FILE_AB) << 6)
            | ((bb & NOT_FILE_A) >> 17)
            | ((bb & NOT_FILE_H) >> 15)
            | ((bb & NOT_FILE_AB) >> 10)
            | ((bb & NOT_FILE_GH) >> 6);

        king[sq] = (bb << 8)
            | (bb >> 8)
            | ((bb & NOT_FILE_H) << 1)
            | ((bb & NOT_FILE_A) >> 1)
            | ((bb & NOT_FILE_H) << 9)
            | ((bb & NOT_FILE_A) << 7)
            | ((bb & NOT_FILE_H) >> 7)
            | ((bb & NOT_FILE_A) >> 9);
    }

    let (rook_entries, rook_attacks) = build_slider_tables(true);
    let (bishop_entries, bishop_attacks) = build_slider_tables(false);

    let mut between = [[0u64; 64]; 64];
    let mut line = [[0u64; 64]; 64];
    for a in 0..64 {
        let ba = 1u64 << a;
        let ra0 = rook_attacks_slow(a, 0);
        let bi0 = bishop_attacks_slow(a, 0);
        for b in 0..64 {
            let bb = 1u64 << b;
            if (ra0 & bb) != 0 {
                line[a][b] = (ra0 & rook_attacks_slow(b, 0)) | ba | bb;
                between[a][b] = rook_attacks_slow(a, bb) & rook_attacks_slow(b, ba);
            } else if (bi0 & bb) != 0 {
                line[a][b] = (bi0 & bishop_attacks_slow(b, 0)) | ba | bb;
                between[a][b] = bishop_attacks_slow(a, bb) & bishop_attacks_slow(b, ba);
            }
        }
    }

    let mut file_mask = [0u64; 8];
    let mut adjacent_files = [0u64; 8];
    for f in 0..8 {
        file_mask[f] = FILE_A << f;
    }
    for f in 0..8 {
        if f > 0 {
            adjacent_files[f] |= file_mask[f - 1];
        }
        if f < 7 {
            adjacent_files[f] |= file_mask[f + 1];
        }
    }

    let mut passed_mask = [[0u64; 64]; 2];
    for sq in 0..64 {
        let r = sq / 8;
        let f = sq % 8;
        let files = file_mask[f] | adjacent_files[f];
        let mut w_ranks = 0u64;
        for rr in (r + 1)..8 {
            w_ranks |= RANK_1 << (rr * 8);
        }
        let mut b_ranks = 0u64;
        for rr in 0..r {
            b_ranks |= RANK_1 << (rr * 8);
        }
        passed_mask[0][sq] = files & w_ranks;
        passed_mask[1][sq] = files & b_ranks;
    }

    AttackTables {
        pawn,
        knight,
        king,
        rook_entries,
        bishop_entries,
        rook_attacks,
        bishop_attacks,
        between,
        line,
        passed_mask,
        adjacent_files,
        file_mask,
    }
}
