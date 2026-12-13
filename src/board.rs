use crate::attacks::{bishop_attacks, king_attacks, knight_attacks, pawn_attacks, rook_attacks};
use crate::types::{
    CASTLE_BK, CASTLE_BQ, CASTLE_MASK, CASTLE_WK, CASTLE_WQ, Color, Move, Piece, sq_from_str,
};
use crate::zobrist;

pub const STARTPOS_FEN: &str = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

#[derive(Copy, Clone, Default)]
pub struct UndoState {
    pub captured: Piece,
    pub castling: u8,
    pub ep_sq: u8,
    pub halfmove: u16,
    pub hash: u64,
    pub pawn_hash: u64,
    pub non_pawn_hash: [u64; 2],
    pub minor_hash: u64,
}

#[derive(Clone)]
pub struct Board {
    pub pieces: [u64; 6],
    pub colors: [u64; 2],
    pub mailbox: [Piece; 64],
    pub side: Color,
    pub castling: u8,
    pub ep_sq: u8, // 64 = none
    pub halfmove: u16,
    pub fullmove: u16,
    pub hash: u64,
    pub pawn_hash: u64,
    pub non_pawn_hash: [u64; 2],
    pub minor_hash: u64,
    pub history: Vec<UndoState>,
}

impl Board {
    pub fn startpos() -> Self {
        Self::from_fen(STARTPOS_FEN).expect("valid startpos FEN")
    }

    pub fn from_fen(fen: &str) -> Result<Self, String> {
        let mut b = Board {
            pieces: [0; 6],
            colors: [0; 2],
            mailbox: [Piece::None; 64],
            side: Color::White,
            castling: 0,
            ep_sq: 64,
            halfmove: 0,
            fullmove: 1,
            hash: 0,
            pawn_hash: 0,
            non_pawn_hash: [0; 2],
            minor_hash: 0,
            history: Vec::with_capacity(512),
        };

        let parts: Vec<&str> = fen.split_whitespace().collect();
        if parts.len() < 4 {
            return Err("FEN must have at least 4 fields".into());
        }

        let mut rank = 7i32;
        let mut file = 0i32;
        for ch in parts[0].chars() {
            match ch {
                '/' => {
                    rank -= 1;
                    file = 0;
                }
                '1'..='8' => {
                    file += (ch as i32) - ('0' as i32);
                }
                _ => {
                    if !(0..8).contains(&rank) || !(0..8).contains(&file) {
                        return Err("FEN square out of bounds".into());
                    }
                    let color = if ch.is_uppercase() {
                        Color::White
                    } else {
                        Color::Black
                    };
                    let piece = match ch.to_ascii_lowercase() {
                        'p' => Piece::Pawn,
                        'n' => Piece::Knight,
                        'b' => Piece::Bishop,
                        'r' => Piece::Rook,
                        'q' => Piece::Queen,
                        'k' => Piece::King,
                        _ => return Err(format!("Unknown piece char: {ch}")),
                    };
                    let sq = (rank as usize) * 8 + (file as usize);
                    b.put_piece(color, piece, sq);
                    file += 1;
                }
            }
        }

        b.side = match parts[1] {
            "w" => Color::White,
            "b" => Color::Black,
            _ => return Err("Invalid side to move".into()),
        };

        for ch in parts[2].chars() {
            match ch {
                'K' => b.castling |= CASTLE_WK,
                'Q' => b.castling |= CASTLE_WQ,
                'k' => b.castling |= CASTLE_BK,
                'q' => b.castling |= CASTLE_BQ,
                '-' => {}
                _ => return Err(format!("Invalid castling char: {ch}")),
            }
        }

        b.ep_sq = if parts[3] == "-" {
            64
        } else {
            sq_from_str(parts[3]).ok_or_else(|| format!("Invalid ep square: {}", parts[3]))? as u8
        };

        if parts.len() > 4 {
            b.halfmove = parts[4].parse().unwrap_or(0);
        }
        if parts.len() > 5 {
            b.fullmove = parts[5].parse().unwrap_or(1);
        }

        // Validate structural legality so malformed FENs cannot crash search/movegen.
        let wk = b.piece_bb(Color::White, Piece::King);
        let bk = b.piece_bb(Color::Black, Piece::King);
        if wk.count_ones() != 1 || bk.count_ones() != 1 {
            return Err("FEN must contain exactly one king per side".into());
        }
        if b.colors[0].count_ones() > 16 || b.colors[1].count_ones() > 16 {
            return Err("FEN has more than 16 pieces for a side".into());
        }
        const RANK_1_8: u64 = 0xFF00_0000_0000_00FF;
        if (b.pieces[Piece::Pawn.index()] & RANK_1_8) != 0 {
            return Err("FEN contains pawn on rank 1 or 8".into());
        }
        if b.in_check(b.side.flip()) {
            return Err("FEN has side not to move already in check".into());
        }

        // Mask castling rights to actual king and rook placement.
        if b.mailbox[4] != Piece::King || (b.colors[0] & (1u64 << 4)) == 0 {
            b.castling &= !(CASTLE_WK | CASTLE_WQ);
        }
        if b.mailbox[7] != Piece::Rook || (b.colors[0] & (1u64 << 7)) == 0 {
            b.castling &= !CASTLE_WK;
        }
        if b.mailbox[0] != Piece::Rook || (b.colors[0] & (1u64 << 0)) == 0 {
            b.castling &= !CASTLE_WQ;
        }
        if b.mailbox[60] != Piece::King || (b.colors[1] & (1u64 << 60)) == 0 {
            b.castling &= !(CASTLE_BK | CASTLE_BQ);
        }
        if b.mailbox[63] != Piece::Rook || (b.colors[1] & (1u64 << 63)) == 0 {
            b.castling &= !CASTLE_BK;
        }
        if b.mailbox[56] != Piece::Rook || (b.colors[1] & (1u64 << 56)) == 0 {
            b.castling &= !CASTLE_BQ;
        }

        // Drop impossible en-passant squares.
        if b.ep_sq < 64 {
            let ep = b.ep_sq as usize;
            let ep_rank = ep / 8;
            let valid_ep = match b.side {
                Color::White => {
                    ep_rank == 5
                        && b.mailbox[ep] == Piece::None
                        && b.mailbox[ep - 8] == Piece::Pawn
                        && ((b.colors[1] >> (ep - 8)) & 1) != 0
                }
                Color::Black => {
                    ep_rank == 2
                        && b.mailbox[ep] == Piece::None
                        && b.mailbox[ep + 8] == Piece::Pawn
                        && ((b.colors[0] >> (ep + 8)) & 1) != 0
                }
            };
            if !valid_ep {
                b.ep_sq = 64;
            }
        }

        b.hash = b.compute_hash();
        b.pawn_hash = b.compute_pawn_hash();
        b.non_pawn_hash = b.compute_non_pawn_hashes();
        b.minor_hash = b.compute_minor_hash();
        Ok(b)
    }

    pub fn to_fen(&self) -> String {
        let mut s = String::with_capacity(80);
        for r in (0..8).rev() {
            let mut empty = 0;
            for f in 0..8 {
                let sq = r * 8 + f;
                let p = self.mailbox[sq];
                if p == Piece::None {
                    empty += 1;
                } else {
                    if empty > 0 {
                        s.push((b'0' + empty) as char);
                        empty = 0;
                    }
                    let ch = match p {
                        Piece::Pawn => 'p',
                        Piece::Knight => 'n',
                        Piece::Bishop => 'b',
                        Piece::Rook => 'r',
                        Piece::Queen => 'q',
                        Piece::King => 'k',
                        Piece::None => unreachable!(),
                    };
                    let ch = if (self.colors[0] & (1u64 << sq)) != 0 {
                        ch.to_ascii_uppercase()
                    } else {
                        ch
                    };
                    s.push(ch);
                }
            }
            if empty > 0 {
                s.push((b'0' + empty) as char);
            }
            if r > 0 {
                s.push('/');
            }
        }
        s.push(' ');
        s.push(if self.side == Color::White { 'w' } else { 'b' });
        s.push(' ');
        if self.castling == 0 {
            s.push('-');
        } else {
            if (self.castling & CASTLE_WK) != 0 {
                s.push('K');
            }
            if (self.castling & CASTLE_WQ) != 0 {
                s.push('Q');
            }
            if (self.castling & CASTLE_BK) != 0 {
                s.push('k');
            }
            if (self.castling & CASTLE_BQ) != 0 {
                s.push('q');
            }
        }
        s.push(' ');
        if self.ep_sq < 64 {
            s.push((b'a' + (self.ep_sq & 7)) as char);
            s.push((b'1' + (self.ep_sq >> 3)) as char);
        } else {
            s.push('-');
        }
        s.push_str(&format!(" {} {}", self.halfmove, self.fullmove));
        s
    }

    #[inline(always)]
    pub fn occ(&self) -> u64 {
        self.colors[0] | self.colors[1]
    }

    #[inline(always)]
    pub fn piece_bb(&self, color: Color, piece: Piece) -> u64 {
        self.pieces[piece.index()] & self.colors[color.index()]
    }

    #[inline(always)]
    pub fn king_sq(&self, color: Color) -> usize {
        self.piece_bb(color, Piece::King).trailing_zeros() as usize
    }

    #[inline(always)]
    pub fn put_piece(&mut self, color: Color, piece: Piece, sq: usize) {
        let bit = 1u64 << sq;
        self.pieces[piece.index()] |= bit;
        self.colors[color.index()] |= bit;
        self.mailbox[sq] = piece;
    }

    #[inline(always)]
    pub fn remove_piece(&mut self, color: Color, piece: Piece, sq: usize) {
        let bit = 1u64 << sq;
        self.pieces[piece.index()] &= !bit;
        self.colors[color.index()] &= !bit;
        self.mailbox[sq] = Piece::None;
    }

    #[inline(always)]
    pub fn move_piece(&mut self, color: Color, piece: Piece, from: usize, to: usize) {
        let mask = (1u64 << from) | (1u64 << to);
        self.pieces[piece.index()] ^= mask;
        self.colors[color.index()] ^= mask;
        self.mailbox[from] = Piece::None;
        self.mailbox[to] = piece;
    }

    pub fn compute_hash(&self) -> u64 {
        let z = zobrist::keys();
        let mut h = 0u64;
        for c in 0..2 {
            for p in 0..6 {
                let mut bb = self.pieces[p] & self.colors[c];
                while bb != 0 {
                    let sq = bb.trailing_zeros() as usize;
                    bb &= bb - 1;
                    h ^= z.piece[c][p][sq];
                }
            }
        }
        if self.side == Color::Black {
            h ^= z.side;
        }
        h ^= z.castle[self.castling as usize];
        if self.ep_sq < 64 {
            h ^= z.ep_file[(self.ep_sq & 7) as usize];
        }
        h
    }

    pub fn compute_pawn_hash(&self) -> u64 {
        let z = zobrist::keys();
        let mut h = 0u64;
        for c in 0..2 {
            let mut bb = self.pieces[Piece::Pawn.index()] & self.colors[c];
            while bb != 0 {
                let sq = bb.trailing_zeros() as usize;
                bb &= bb - 1;
                h ^= z.piece[c][Piece::Pawn.index()][sq];
            }
        }
        h
    }

    pub fn compute_non_pawn_hashes(&self) -> [u64; 2] {
        let z = zobrist::keys();
        let mut h = [0u64; 2];
        for c in 0..2 {
            for p in 1..6 {
                let mut bb = self.pieces[p] & self.colors[c];
                while bb != 0 {
                    let sq = bb.trailing_zeros() as usize;
                    bb &= bb - 1;
                    h[c] ^= z.piece[c][p][sq];
                }
            }
        }
        h
    }

    pub fn compute_minor_hash(&self) -> u64 {
        let z = zobrist::keys();
        let mut h = 0u64;
        for c in 0..2 {
            for p in [Piece::Knight.index(), Piece::Bishop.index(), Piece::King.index()] {
                let mut bb = self.pieces[p] & self.colors[c];
                while bb != 0 {
                    let sq = bb.trailing_zeros() as usize;
                    bb &= bb - 1;
                    h ^= z.piece[c][p][sq];
                }
            }
        }
        h
    }

    #[inline(always)]
    fn is_minor_or_king(p: Piece) -> bool {
        matches!(p, Piece::Knight | Piece::Bishop | Piece::King)
    }

    /// True if `sq` is attacked by any piece of `by_color`.
    #[inline(always)]
    pub fn is_sq_attacked(&self, sq: usize, by_color: Color) -> bool {
        let c = by_color.index();
        let opp = by_color.flip().index();
        let their = self.colors[c];
        if (pawn_attacks(opp, sq) & self.pieces[Piece::Pawn.index()] & their) != 0 {
            return true;
        }
        if (knight_attacks(sq) & self.pieces[Piece::Knight.index()] & their) != 0 {
            return true;
        }
        if (king_attacks(sq) & self.pieces[Piece::King.index()] & their) != 0 {
            return true;
        }
        let occ = self.occ();
        let diag = (self.pieces[Piece::Bishop.index()] | self.pieces[Piece::Queen.index()]) & their;
        if diag != 0 && (bishop_attacks(sq, occ) & diag) != 0 {
            return true;
        }
        let ortho = (self.pieces[Piece::Rook.index()] | self.pieces[Piece::Queen.index()]) & their;
        if ortho != 0 && (rook_attacks(sq, occ) & ortho) != 0 {
            return true;
        }
        false
    }

    #[inline(always)]
    pub fn in_check(&self, color: Color) -> bool {
        self.is_sq_attacked(self.king_sq(color), color.flip())
    }

    #[inline(always)]
    pub fn has_non_pawn_material(&self, color: Color) -> bool {
        let mine = self.colors[color.index()];
        let np = self.pieces[Piece::Knight.index()]
            | self.pieces[Piece::Bishop.index()]
            | self.pieces[Piece::Rook.index()]
            | self.pieces[Piece::Queen.index()];
        (mine & np) != 0
    }

    #[inline]
    pub fn make_move(&mut self, m: Move) -> bool {
        let z = zobrist::keys();
        let us = self.side;
        let them = us.flip();
        let us_i = us.index();
        let them_i = them.index();

        let from = m.from_sq();
        let to = m.to_sq();
        let flags = m.flags();
        let moved = self.mailbox[from];
        let captured = if flags == Move::FLAG_EP_CAPTURE {
            Piece::Pawn
        } else {
            self.mailbox[to]
        };

        self.history.push(UndoState {
            captured,
            castling: self.castling,
            ep_sq: self.ep_sq,
            halfmove: self.halfmove,
            hash: self.hash,
            pawn_hash: self.pawn_hash,
            non_pawn_hash: self.non_pawn_hash,
            minor_hash: self.minor_hash,
        });

        let mut h = self.hash;
        let mut ph = self.pawn_hash;
        let mut nph = self.non_pawn_hash;
        let mut mh = self.minor_hash;
        if self.ep_sq < 64 {
            h ^= z.ep_file[(self.ep_sq & 7) as usize];
            self.ep_sq = 64;
        }
        h ^= z.castle[self.castling as usize];

        if moved == Piece::Pawn || m.is_capture() {
            self.halfmove = 0;
        } else {
            self.halfmove += 1;
        }

        if flags == Move::FLAG_EP_CAPTURE {
            let cap_sq = if us == Color::White { to - 8 } else { to + 8 };
            self.remove_piece(them, Piece::Pawn, cap_sq);
            let k = z.piece[them_i][Piece::Pawn.index()][cap_sq];
            h ^= k;
            ph ^= k;
        } else if captured != Piece::None {
            self.remove_piece(them, captured, to);
            let k = z.piece[them_i][captured.index()][to];
            h ^= k;
            if captured == Piece::Pawn {
                ph ^= k;
            } else {
                nph[them_i] ^= k;
                if Self::is_minor_or_king(captured) {
                    mh ^= k;
                }
            }
        }

        if m.is_promotion() {
            let promo = m.promo_piece();
            self.remove_piece(us, Piece::Pawn, from);
            self.put_piece(us, promo, to);
            let pk = z.piece[us_i][Piece::Pawn.index()][from];
            let prk = z.piece[us_i][promo.index()][to];
            h ^= pk ^ prk;
            ph ^= pk;
            nph[us_i] ^= prk;
            if Self::is_minor_or_king(promo) {
                mh ^= prk;
            }
        } else {
            self.move_piece(us, moved, from, to);
            let kf = z.piece[us_i][moved.index()][from];
            let kt = z.piece[us_i][moved.index()][to];
            h ^= kf ^ kt;
            if moved == Piece::Pawn {
                ph ^= kf ^ kt;
            } else {
                nph[us_i] ^= kf ^ kt;
                if Self::is_minor_or_king(moved) {
                    mh ^= kf ^ kt;
                }
            }

            match flags {
                Move::FLAG_DOUBLE_PAWN => {
                    let ep = if us == Color::White { from + 8 } else { from - 8 };
                    self.ep_sq = ep as u8;
                    h ^= z.ep_file[ep & 7];
                }
                Move::FLAG_KING_CASTLE => {
                    let (rf, rt) = if us == Color::White { (7, 5) } else { (63, 61) };
                    self.move_piece(us, Piece::Rook, rf, rt);
                    let rk = z.piece[us_i][Piece::Rook.index()][rf]
                        ^ z.piece[us_i][Piece::Rook.index()][rt];
                    h ^= rk;
                    nph[us_i] ^= rk;
                }
                Move::FLAG_QUEEN_CASTLE => {
                    let (rf, rt) = if us == Color::White { (0, 3) } else { (56, 59) };
                    self.move_piece(us, Piece::Rook, rf, rt);
                    let rk = z.piece[us_i][Piece::Rook.index()][rf]
                        ^ z.piece[us_i][Piece::Rook.index()][rt];
                    h ^= rk;
                    nph[us_i] ^= rk;
                }
                _ => {}
            }
        }

        self.castling &= CASTLE_MASK[from] & CASTLE_MASK[to];
        h ^= z.castle[self.castling as usize];
        h ^= z.side;
        self.hash = h;
        self.pawn_hash = ph;
        self.non_pawn_hash = nph;
        self.minor_hash = mh;

        if us == Color::Black {
            self.fullmove += 1;
        }
        self.side = them;

        if self.in_check(us) {
            self.unmake_move(m);
            return false;
        }
        true
    }

    #[inline]
    pub fn unmake_move(&mut self, m: Move) {
        let undo = self.history.pop().expect("undo history underflow");
        self.side = self.side.flip();
        let us = self.side;
        let them = us.flip();
        if us == Color::Black {
            self.fullmove -= 1;
        }

        let from = m.from_sq();
        let to = m.to_sq();
        let flags = m.flags();

        if m.is_promotion() {
            let promo = m.promo_piece();
            self.remove_piece(us, promo, to);
            self.put_piece(us, Piece::Pawn, from);
        } else {
            let moved = self.mailbox[to];
            self.move_piece(us, moved, to, from);
            match flags {
                Move::FLAG_KING_CASTLE => {
                    let (rf, rt) = if us == Color::White { (7, 5) } else { (63, 61) };
                    self.move_piece(us, Piece::Rook, rt, rf);
                }
                Move::FLAG_QUEEN_CASTLE => {
                    let (rf, rt) = if us == Color::White { (0, 3) } else { (56, 59) };
                    self.move_piece(us, Piece::Rook, rt, rf);
                }
                _ => {}
            }
        }

        if flags == Move::FLAG_EP_CAPTURE {
            let cap_sq = if us == Color::White { to - 8 } else { to + 8 };
            self.put_piece(them, Piece::Pawn, cap_sq);
        } else if undo.captured != Piece::None {
            self.put_piece(them, undo.captured, to);
        }

        self.castling = undo.castling;
        self.ep_sq = undo.ep_sq;
        self.halfmove = undo.halfmove;
        self.hash = undo.hash;
        self.pawn_hash = undo.pawn_hash;
        self.non_pawn_hash = undo.non_pawn_hash;
        self.minor_hash = undo.minor_hash;
    }

    #[inline]
    pub fn make_null_move(&mut self) {
        let z = zobrist::keys();
        self.history.push(UndoState {
            captured: Piece::None,
            castling: self.castling,
            ep_sq: self.ep_sq,
            halfmove: self.halfmove,
            hash: self.hash,
            pawn_hash: self.pawn_hash,
            non_pawn_hash: self.non_pawn_hash,
            minor_hash: self.minor_hash,
        });
        if self.ep_sq < 64 {
            self.hash ^= z.ep_file[(self.ep_sq & 7) as usize];
            self.ep_sq = 64;
        }
        self.hash ^= z.side;
        self.side = self.side.flip();
        self.halfmove += 1;
    }

    #[inline]
    pub fn unmake_null_move(&mut self) {
        let undo = self.history.pop().expect("null undo underflow");
        self.side = self.side.flip();
        self.castling = undo.castling;
        self.ep_sq = undo.ep_sq;
        self.halfmove = undo.halfmove;
        self.hash = undo.hash;
        self.pawn_hash = undo.pawn_hash;
        self.non_pawn_hash = undo.non_pawn_hash;
        self.minor_hash = undo.minor_hash;
    }

    #[inline]
    pub fn is_draw(&self, search_ply: usize) -> bool {
        if self.halfmove >= 100 {
            if !self.in_check(self.side) {
                return true;
            }
            // Checkmate on the 100th half-move takes precedence over the 50-move draw rule.
            let mut copy = self.clone();
            let mut list = crate::types::MoveList::new();
            crate::movegen::generate_all(&copy, &mut list);
            for &m in list.as_slice() {
                if copy.make_move(m) {
                    return true;
                }
            }
            return false;
        }
        let len = self.history.len();
        let max_back = (self.halfmove as usize).min(len);
        if max_back >= 4 {
            let mut reps = 0;
            let mut idx = len;
            let mut step = 0;
            while step + 2 <= max_back {
                idx -= 2;
                step += 2;
                if self.history[idx].hash == self.hash {
                    if step <= search_ply {
                        return true;
                    }
                    reps += 1;
                    if reps >= 2 {
                        return true;
                    }
                }
            }
        }
        let total = self.occ().count_ones();
        if total == 2 {
            return true;
        }
        if total == 3
            && (self.pieces[Piece::Knight.index()] | self.pieces[Piece::Bishop.index()]) != 0
        {
            return true;
        }
        false
    }

    pub fn display(&self) -> String {
        let mut s = String::new();
        for r in (0..8).rev() {
            s.push_str(&format!("{} | ", r + 1));
            for f in 0..8 {
                let sq = r * 8 + f;
                let bit = 1u64 << sq;
                let ch = match self.mailbox[sq] {
                    Piece::Pawn => 'p',
                    Piece::Knight => 'n',
                    Piece::Bishop => 'b',
                    Piece::Rook => 'r',
                    Piece::Queen => 'q',
                    Piece::King => 'k',
                    Piece::None => '.',
                };
                let ch = if (self.colors[0] & bit) != 0 {
                    ch.to_ascii_uppercase()
                } else {
                    ch
                };
                s.push(ch);
                s.push(' ');
            }
            s.push('\n');
        }
        s.push_str("  +----------------\n    a b c d e f g h\n");
        s.push_str(&format!(
            "FEN: {}\nHash: {:016x} | Halfmove: {}\n",
            self.to_fen(),
            self.hash,
            self.halfmove
        ));
        s
    }
}
