#[derive(Copy, Clone, Eq, PartialEq, Debug)]
#[repr(u8)]
pub enum Color {
    White = 0,
    Black = 1,
}

impl Color {
    #[inline(always)]
    pub const fn flip(self) -> Self {
        match self {
            Color::White => Color::Black,
            Color::Black => Color::White,
        }
    }

    #[inline(always)]
    pub const fn index(self) -> usize {
        self as usize
    }
}

#[derive(Copy, Clone, Eq, PartialEq, Debug, Default)]
#[repr(u8)]
pub enum Piece {
    Pawn = 0,
    Knight = 1,
    Bishop = 2,
    Rook = 3,
    Queen = 4,
    King = 5,
    #[default]
    None = 6,
}

impl Piece {
    pub const ALL: [Piece; 6] = [
        Piece::Pawn,
        Piece::Knight,
        Piece::Bishop,
        Piece::Rook,
        Piece::Queen,
        Piece::King,
    ];

    #[inline(always)]
    pub const fn index(self) -> usize {
        self as usize
    }

    #[allow(dead_code)]
    #[inline(always)]
    pub const fn from_u8(v: u8) -> Self {
        match v {
            0 => Piece::Pawn,
            1 => Piece::Knight,
            2 => Piece::Bishop,
            3 => Piece::Rook,
            4 => Piece::Queen,
            5 => Piece::King,
            _ => Piece::None,
        }
    }

    pub const fn promo_char(self) -> char {
        match self {
            Piece::Knight => 'n',
            Piece::Bishop => 'b',
            Piece::Rook => 'r',
            Piece::Queen => 'q',
            _ => ' ',
        }
    }
}

/// Compact 16-bit move encoding:
/// bits 0..6:   from square (0..63)
/// bits 6..12:  to square (0..63)
/// bits 12..16: move flags
#[derive(Copy, Clone, Eq, PartialEq, Default, Debug)]
#[repr(transparent)]
pub struct Move(pub u16);

impl Move {
    pub const NULL: Move = Move(0);

    pub const FLAG_QUIET: u16 = 0;
    pub const FLAG_DOUBLE_PAWN: u16 = 1;
    pub const FLAG_KING_CASTLE: u16 = 2;
    pub const FLAG_QUEEN_CASTLE: u16 = 3;
    pub const FLAG_CAPTURE: u16 = 4;
    pub const FLAG_EP_CAPTURE: u16 = 5;
    pub const FLAG_PROMO_N: u16 = 8;
    pub const FLAG_PROMO_B: u16 = 9;
    pub const FLAG_PROMO_R: u16 = 10;
    pub const FLAG_PROMO_Q: u16 = 11;
    pub const FLAG_PROMO_CAP_N: u16 = 12;
    pub const FLAG_PROMO_CAP_B: u16 = 13;
    pub const FLAG_PROMO_CAP_R: u16 = 14;
    pub const FLAG_PROMO_CAP_Q: u16 = 15;

    #[inline(always)]
    pub const fn new(from: usize, to: usize, flags: u16) -> Self {
        Move((from as u16) | ((to as u16) << 6) | (flags << 12))
    }

    #[inline(always)]
    pub const fn from_sq(self) -> usize {
        (self.0 & 0x3F) as usize
    }

    #[inline(always)]
    pub const fn to_sq(self) -> usize {
        ((self.0 >> 6) & 0x3F) as usize
    }

    #[inline(always)]
    pub const fn flags(self) -> u16 {
        self.0 >> 12
    }

    #[inline(always)]
    pub const fn is_null(self) -> bool {
        self.0 == 0
    }

    #[inline(always)]
    pub const fn is_capture(self) -> bool {
        (self.flags() & 4) != 0
    }

    #[inline(always)]
    pub const fn is_promotion(self) -> bool {
        (self.flags() & 8) != 0
    }

    #[inline(always)]
    pub const fn is_tactical(self) -> bool {
        (self.flags() & 12) != 0
    }

    #[inline(always)]
    pub const fn is_ep(self) -> bool {
        self.flags() == Self::FLAG_EP_CAPTURE
    }

    #[allow(dead_code)]
    #[inline(always)]
    pub const fn is_castle(self) -> bool {
        let f = self.flags();
        f == Self::FLAG_KING_CASTLE || f == Self::FLAG_QUEEN_CASTLE
    }

    #[inline(always)]
    pub const fn promo_piece(self) -> Piece {
        match self.flags() & 3 {
            0 => Piece::Knight,
            1 => Piece::Bishop,
            2 => Piece::Rook,
            _ => Piece::Queen,
        }
    }

    pub fn to_uci(self) -> String {
        if self.is_null() {
            return "0000".to_string();
        }
        let from = self.from_sq();
        let to = self.to_sq();
        let mut s = String::with_capacity(5);
        s.push((b'a' + (from & 7) as u8) as char);
        s.push((b'1' + (from >> 3) as u8) as char);
        s.push((b'a' + (to & 7) as u8) as char);
        s.push((b'1' + (to >> 3) as u8) as char);
        if self.is_promotion() {
            s.push(self.promo_piece().promo_char());
        }
        s
    }
}

/// Castling right bitmask
pub const CASTLE_WK: u8 = 1;
pub const CASTLE_WQ: u8 = 2;
pub const CASTLE_BK: u8 = 4;
pub const CASTLE_BQ: u8 = 8;

/// Castling mask update table indexed by square (a1=0 .. h8=63)
pub const CASTLE_MASK: [u8; 64] = {
    let mut m = [0xFu8; 64];
    m[0] &= !CASTLE_WQ; // a1
    m[4] &= !(CASTLE_WK | CASTLE_WQ); // e1
    m[7] &= !CASTLE_WK; // h1
    m[56] &= !CASTLE_BQ; // a8
    m[60] &= !(CASTLE_BK | CASTLE_BQ); // e8
    m[63] &= !CASTLE_BK; // h8
    m
};

/// Stack-allocated move list (zero heap allocation in search!)
#[derive(Clone)]
pub struct MoveList {
    pub moves: [Move; 256],
    pub len: usize,
}

impl MoveList {
    #[inline(always)]
    pub const fn new() -> Self {
        MoveList {
            moves: [Move::NULL; 256],
            len: 0,
        }
    }

    #[inline(always)]
    pub fn push(&mut self, m: Move) {
        debug_assert!(self.len < 256);
        unsafe {
            *self.moves.get_unchecked_mut(self.len) = m;
        }
        self.len += 1;
    }

    #[inline(always)]
    pub fn as_slice(&self) -> &[Move] {
        &self.moves[..self.len]
    }
}

#[inline(always)]
pub fn pop_lsb(bb: &mut u64) -> usize {
    let sq = bb.trailing_zeros() as usize;
    *bb &= *bb - 1;
    sq
}

pub fn sq_from_str(s: &str) -> Option<usize> {
    let b = s.as_bytes();
    if b.len() < 2 {
        return None;
    }
    let file = b[0].wrapping_sub(b'a');
    let rank = b[1].wrapping_sub(b'1');
    if file < 8 && rank < 8 {
        Some((rank as usize) * 8 + (file as usize))
    } else {
        None
    }
}
