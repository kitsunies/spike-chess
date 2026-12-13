use crate::attacks::{
    NOT_FILE_A, NOT_FILE_H, RANK_2, RANK_3, RANK_6, RANK_7, bishop_attacks, king_attacks,
    knight_attacks, pawn_attacks, queen_attacks, rook_attacks,
};
use crate::board::Board;
use crate::types::{
    CASTLE_BK, CASTLE_BQ, CASTLE_WK, CASTLE_WQ, Color, Move, MoveList, Piece, pop_lsb,
};

#[inline]
fn push_promos(list: &mut MoveList, from: usize, to: usize, is_cap: bool) {
    if is_cap {
        list.push(Move::new(from, to, Move::FLAG_PROMO_CAP_Q));
        list.push(Move::new(from, to, Move::FLAG_PROMO_CAP_N));
        list.push(Move::new(from, to, Move::FLAG_PROMO_CAP_R));
        list.push(Move::new(from, to, Move::FLAG_PROMO_CAP_B));
    } else {
        list.push(Move::new(from, to, Move::FLAG_PROMO_Q));
        list.push(Move::new(from, to, Move::FLAG_PROMO_N));
        list.push(Move::new(from, to, Move::FLAG_PROMO_R));
        list.push(Move::new(from, to, Move::FLAG_PROMO_B));
    }
}

/// Generate all pseudo-legal moves (quiet + tactical + castling + promotions).
pub fn generate_all(board: &Board, list: &mut MoveList) {
    let us = board.side;
    let them = us.flip();
    let own = board.colors[us.index()];
    let enemy = board.colors[them.index()];
    let occ = own | enemy;
    let empty = !occ;

    // 1. Pawns
    let pawns = board.piece_bb(us, Piece::Pawn);
    if us == Color::White {
        let promo_pawns = pawns & RANK_7;
        let normal_pawns = pawns & !RANK_7;

        // Single pushes
        let mut push1 = (normal_pawns << 8) & empty;
        let mut push2 = ((push1 & RANK_3) << 8) & empty;
        while push1 != 0 {
            let to = pop_lsb(&mut push1);
            list.push(Move::new(to - 8, to, Move::FLAG_QUIET));
        }
        while push2 != 0 {
            let to = pop_lsb(&mut push2);
            list.push(Move::new(to - 16, to, Move::FLAG_DOUBLE_PAWN));
        }

        // Captures (non-promo)
        let mut cap_l = ((normal_pawns & NOT_FILE_A) << 7) & enemy;
        let mut cap_r = ((normal_pawns & NOT_FILE_H) << 9) & enemy;
        while cap_l != 0 {
            let to = pop_lsb(&mut cap_l);
            list.push(Move::new(to - 7, to, Move::FLAG_CAPTURE));
        }
        while cap_r != 0 {
            let to = pop_lsb(&mut cap_r);
            list.push(Move::new(to - 9, to, Move::FLAG_CAPTURE));
        }

        // Promotions
        if promo_pawns != 0 {
            let mut pp = (promo_pawns << 8) & empty;
            while pp != 0 {
                let to = pop_lsb(&mut pp);
                push_promos(list, to - 8, to, false);
            }
            let mut pl = ((promo_pawns & NOT_FILE_A) << 7) & enemy;
            while pl != 0 {
                let to = pop_lsb(&mut pl);
                push_promos(list, to - 7, to, true);
            }
            let mut pr = ((promo_pawns & NOT_FILE_H) << 9) & enemy;
            while pr != 0 {
                let to = pop_lsb(&mut pr);
                push_promos(list, to - 9, to, true);
            }
        }
    } else {
        let promo_pawns = pawns & RANK_2;
        let normal_pawns = pawns & !RANK_2;

        let mut push1 = (normal_pawns >> 8) & empty;
        let mut push2 = ((push1 & RANK_6) >> 8) & empty;
        while push1 != 0 {
            let to = pop_lsb(&mut push1);
            list.push(Move::new(to + 8, to, Move::FLAG_QUIET));
        }
        while push2 != 0 {
            let to = pop_lsb(&mut push2);
            list.push(Move::new(to + 16, to, Move::FLAG_DOUBLE_PAWN));
        }

        let mut cap_l = ((normal_pawns & NOT_FILE_H) >> 7) & enemy;
        let mut cap_r = ((normal_pawns & NOT_FILE_A) >> 9) & enemy;
        while cap_l != 0 {
            let to = pop_lsb(&mut cap_l);
            list.push(Move::new(to + 7, to, Move::FLAG_CAPTURE));
        }
        while cap_r != 0 {
            let to = pop_lsb(&mut cap_r);
            list.push(Move::new(to + 9, to, Move::FLAG_CAPTURE));
        }

        if promo_pawns != 0 {
            let mut pp = (promo_pawns >> 8) & empty;
            while pp != 0 {
                let to = pop_lsb(&mut pp);
                push_promos(list, to + 8, to, false);
            }
            let mut pl = ((promo_pawns & NOT_FILE_H) >> 7) & enemy;
            while pl != 0 {
                let to = pop_lsb(&mut pl);
                push_promos(list, to + 7, to, true);
            }
            let mut pr = ((promo_pawns & NOT_FILE_A) >> 9) & enemy;
            while pr != 0 {
                let to = pop_lsb(&mut pr);
                push_promos(list, to + 9, to, true);
            }
        }
    }

    // En passant
    if board.ep_sq < 64 {
        let ep = board.ep_sq as usize;
        let mut attackers = pawn_attacks(them.index(), ep) & pawns;
        while attackers != 0 {
            let from = pop_lsb(&mut attackers);
            list.push(Move::new(from, ep, Move::FLAG_EP_CAPTURE));
        }
    }

    // 2. Knights
    let mut knights = board.piece_bb(us, Piece::Knight);
    while knights != 0 {
        let from = pop_lsb(&mut knights);
        let atks = knight_attacks(from) & !own;
        let mut caps = atks & enemy;
        let mut quiets = atks & empty;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
        while quiets != 0 {
            let to = pop_lsb(&mut quiets);
            list.push(Move::new(from, to, Move::FLAG_QUIET));
        }
    }

    // 3. Bishops
    let mut bishops = board.piece_bb(us, Piece::Bishop);
    while bishops != 0 {
        let from = pop_lsb(&mut bishops);
        let atks = bishop_attacks(from, occ) & !own;
        let mut caps = atks & enemy;
        let mut quiets = atks & empty;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
        while quiets != 0 {
            let to = pop_lsb(&mut quiets);
            list.push(Move::new(from, to, Move::FLAG_QUIET));
        }
    }

    // 4. Rooks
    let mut rooks = board.piece_bb(us, Piece::Rook);
    while rooks != 0 {
        let from = pop_lsb(&mut rooks);
        let atks = rook_attacks(from, occ) & !own;
        let mut caps = atks & enemy;
        let mut quiets = atks & empty;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
        while quiets != 0 {
            let to = pop_lsb(&mut quiets);
            list.push(Move::new(from, to, Move::FLAG_QUIET));
        }
    }

    // 5. Queens
    let mut queens = board.piece_bb(us, Piece::Queen);
    while queens != 0 {
        let from = pop_lsb(&mut queens);
        let atks = queen_attacks(from, occ) & !own;
        let mut caps = atks & enemy;
        let mut quiets = atks & empty;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
        while quiets != 0 {
            let to = pop_lsb(&mut quiets);
            list.push(Move::new(from, to, Move::FLAG_QUIET));
        }
    }

    // 6. King
    let ksq = board.king_sq(us);
    let katks = king_attacks(ksq) & !own;
    let mut kcaps = katks & enemy;
    let mut kquiets = katks & empty;
    while kcaps != 0 {
        let to = pop_lsb(&mut kcaps);
        list.push(Move::new(ksq, to, Move::FLAG_CAPTURE));
    }
    while kquiets != 0 {
        let to = pop_lsb(&mut kquiets);
        list.push(Move::new(ksq, to, Move::FLAG_QUIET));
    }

    // 7. Castling (checks squares are empty and not attacked)
    if us == Color::White {
        if (board.castling & CASTLE_WK) != 0
            && (occ & 0x60) == 0
            && !board.is_sq_attacked(4, Color::Black)
            && !board.is_sq_attacked(5, Color::Black)
            && !board.is_sq_attacked(6, Color::Black)
        {
            list.push(Move::new(4, 6, Move::FLAG_KING_CASTLE));
        }
        if (board.castling & CASTLE_WQ) != 0
            && (occ & 0x0E) == 0
            && !board.is_sq_attacked(4, Color::Black)
            && !board.is_sq_attacked(3, Color::Black)
            && !board.is_sq_attacked(2, Color::Black)
        {
            list.push(Move::new(4, 2, Move::FLAG_QUEEN_CASTLE));
        }
    } else {
        if (board.castling & CASTLE_BK) != 0
            && (occ & (0x60u64 << 56)) == 0
            && !board.is_sq_attacked(60, Color::White)
            && !board.is_sq_attacked(61, Color::White)
            && !board.is_sq_attacked(62, Color::White)
        {
            list.push(Move::new(60, 62, Move::FLAG_KING_CASTLE));
        }
        if (board.castling & CASTLE_BQ) != 0
            && (occ & (0x0Eu64 << 56)) == 0
            && !board.is_sq_attacked(60, Color::White)
            && !board.is_sq_attacked(59, Color::White)
            && !board.is_sq_attacked(58, Color::White)
        {
            list.push(Move::new(60, 58, Move::FLAG_QUEEN_CASTLE));
        }
    }
}

/// Generate tactical moves only (captures + queen promotions) for Quiescence Search.
pub fn generate_tactical(board: &Board, list: &mut MoveList) {
    let us = board.side;
    let them = us.flip();
    let own = board.colors[us.index()];
    let enemy = board.colors[them.index()];
    let occ = own | enemy;
    let empty = !occ;

    let pawns = board.piece_bb(us, Piece::Pawn);
    if us == Color::White {
        let promo_pawns = pawns & RANK_7;
        let normal_pawns = pawns & !RANK_7;

        let mut cap_l = ((normal_pawns & NOT_FILE_A) << 7) & enemy;
        let mut cap_r = ((normal_pawns & NOT_FILE_H) << 9) & enemy;
        while cap_l != 0 {
            let to = pop_lsb(&mut cap_l);
            list.push(Move::new(to - 7, to, Move::FLAG_CAPTURE));
        }
        while cap_r != 0 {
            let to = pop_lsb(&mut cap_r);
            list.push(Move::new(to - 9, to, Move::FLAG_CAPTURE));
        }

        if promo_pawns != 0 {
            let mut pp = (promo_pawns << 8) & empty;
            while pp != 0 {
                let to = pop_lsb(&mut pp);
                list.push(Move::new(to - 8, to, Move::FLAG_PROMO_Q));
            }
            let mut pl = ((promo_pawns & NOT_FILE_A) << 7) & enemy;
            while pl != 0 {
                let to = pop_lsb(&mut pl);
                list.push(Move::new(to - 7, to, Move::FLAG_PROMO_CAP_Q));
            }
            let mut pr = ((promo_pawns & NOT_FILE_H) << 9) & enemy;
            while pr != 0 {
                let to = pop_lsb(&mut pr);
                list.push(Move::new(to - 9, to, Move::FLAG_PROMO_CAP_Q));
            }
        }
    } else {
        let promo_pawns = pawns & RANK_2;
        let normal_pawns = pawns & !RANK_2;

        let mut cap_l = ((normal_pawns & NOT_FILE_H) >> 7) & enemy;
        let mut cap_r = ((normal_pawns & NOT_FILE_A) >> 9) & enemy;
        while cap_l != 0 {
            let to = pop_lsb(&mut cap_l);
            list.push(Move::new(to + 7, to, Move::FLAG_CAPTURE));
        }
        while cap_r != 0 {
            let to = pop_lsb(&mut cap_r);
            list.push(Move::new(to + 9, to, Move::FLAG_CAPTURE));
        }

        if promo_pawns != 0 {
            let mut pp = (promo_pawns >> 8) & empty;
            while pp != 0 {
                let to = pop_lsb(&mut pp);
                list.push(Move::new(to + 8, to, Move::FLAG_PROMO_Q));
            }
            let mut pl = ((promo_pawns & NOT_FILE_H) >> 7) & enemy;
            while pl != 0 {
                let to = pop_lsb(&mut pl);
                list.push(Move::new(to + 7, to, Move::FLAG_PROMO_CAP_Q));
            }
            let mut pr = ((promo_pawns & NOT_FILE_A) >> 9) & enemy;
            while pr != 0 {
                let to = pop_lsb(&mut pr);
                list.push(Move::new(to + 9, to, Move::FLAG_PROMO_CAP_Q));
            }
        }
    }

    if board.ep_sq < 64 {
        let ep = board.ep_sq as usize;
        let mut attackers = pawn_attacks(them.index(), ep) & pawns;
        while attackers != 0 {
            let from = pop_lsb(&mut attackers);
            list.push(Move::new(from, ep, Move::FLAG_EP_CAPTURE));
        }
    }

    let mut knights = board.piece_bb(us, Piece::Knight);
    while knights != 0 {
        let from = pop_lsb(&mut knights);
        let mut caps = knight_attacks(from) & enemy;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
    }

    let mut bishops = board.piece_bb(us, Piece::Bishop);
    while bishops != 0 {
        let from = pop_lsb(&mut bishops);
        let mut caps = bishop_attacks(from, occ) & enemy;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
    }

    let mut rooks = board.piece_bb(us, Piece::Rook);
    while rooks != 0 {
        let from = pop_lsb(&mut rooks);
        let mut caps = rook_attacks(from, occ) & enemy;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
    }

    let mut queens = board.piece_bb(us, Piece::Queen);
    while queens != 0 {
        let from = pop_lsb(&mut queens);
        let mut caps = queen_attacks(from, occ) & enemy;
        while caps != 0 {
            let to = pop_lsb(&mut caps);
            list.push(Move::new(from, to, Move::FLAG_CAPTURE));
        }
    }

    let ksq = board.king_sq(us);
    let mut kcaps = king_attacks(ksq) & enemy;
    while kcaps != 0 {
        let to = pop_lsb(&mut kcaps);
        list.push(Move::new(ksq, to, Move::FLAG_CAPTURE));
    }
}

pub fn perft(board: &mut Board, depth: u32) -> u64 {
    if depth == 0 {
        return 1;
    }
    let mut list = MoveList::new();
    generate_all(board, &mut list);
    let mut nodes = 0u64;
    for &m in list.as_slice() {
        if board.make_move(m) {
            if depth == 1 {
                nodes += 1;
            } else {
                nodes += perft(board, depth - 1);
            }
            board.unmake_move(m);
        }
    }
    nodes
}

pub fn parse_uci_move(board: &mut Board, uci: &str) -> Option<Move> {
    let norm = uci.trim().to_ascii_lowercase();
    let mapped = match norm.as_str() {
        "e1h1" if board.side == Color::White && board.mailbox[4] == Piece::King => "e1g1",
        "e1a1" if board.side == Color::White && board.mailbox[4] == Piece::King => "e1c1",
        "e8h8" if board.side == Color::Black && board.mailbox[60] == Piece::King => "e8g8",
        "e8a8" if board.side == Color::Black && board.mailbox[60] == Piece::King => "e8c8",
        s => s,
    };
    let mut list = MoveList::new();
    generate_all(board, &mut list);
    for &m in list.as_slice() {
        if m.to_uci() == mapped && board.make_move(m) {
            board.unmake_move(m);
            return Some(m);
        }
    }
    None
}
