//! Stockfish-verified "Fortress Until Deep Strike" built-in opening book.
//!
//! Strategic philosophy (toggleable via UCI `OwnBook`):
//! - **As White**: Always opens `1.d4` steering into the **Queen's Gambit (`2.c4`)** —
//!   Carlsbad / Classical QGD, Mainline Anti-Slav, Anti-QGA, Solid Anti-Nimzo (`3.Nf3`),
//!   Classical Anti-KID/Grunfeld/Benoni/Dutch. Zero speculative gambits, airtight structure,
//!   building long-term pressure until a deep tactical/positional strike wins.
//! - **As Black**:
//!   - vs `1.e4`: Always **Caro-Kann (`1...c6`)** (Classical `Bf5` fortress, Advance `Bf5`,
//!     Exchange, Panov, Two Knights `Bg4`, Fantasy `e6`).
//!   - vs `1.d4`: Always **Slav / Semi-Slav (`1...d5` -> `2...c6`)** ("The Concrete Wall"),
//!     plus solid anti-London (`Nf6` + `c5`), anti-Colle, and anti-Trompowsky.
//!   - vs `1.c4` / `1.Nf3`: Universal **Slav / Caro-Slav (`c6` + `d5`)** setup.
//!
//! Indexed by Zobrist board hash (`OnceLock<HashMap<u64, Vec<BookEntry>>>`) so ALL
//! move-order transpositions and FEN-only harnesses (`position fen ...`) hit the book cleanly.
//! White and Black lines are registered strictly for their own side-to-move so there is
//! zero cross-contamination between our White and Black repertoires.

use crate::board::Board;
use crate::movegen::{generate_all, parse_uci_move};
use crate::types::{Color, Move, MoveList, Piece};
use crate::zobrist;
use std::collections::HashMap;
use std::sync::{Arc, OnceLock, RwLock};

pub const SPKB_MAGIC: &[u8; 4] = b"SPKB";
pub const SPKB_HEADER_BYTES: usize = 16;
pub const SPKB_ENTRY_BYTES: usize = 12;

#[derive(Clone, Copy, Debug)]
pub struct DeepBookEntry {
    pub hash: u64,
    pub mv: Move,
    pub score_cp: i16,
}

static RUNTIME_DEEP_BOOK: RwLock<Option<Arc<Vec<DeepBookEntry>>>> = RwLock::new(None);
#[cfg(feature = "embed-book")]
static EMBEDDED_DEEP_BOOK: OnceLock<Arc<Vec<DeepBookEntry>>> = OnceLock::new();

pub fn parse_spkb(bytes: &[u8]) -> Result<Vec<DeepBookEntry>, String> {
    if bytes.len() < SPKB_HEADER_BYTES || &bytes[0..4] != SPKB_MAGIC {
        return Err("Invalid SPKB header".to_string());
    }
    let version = u16::from_le_bytes([bytes[4], bytes[5]]);
    if version != 1 {
        return Err(format!("Unsupported SPKB version: {version}"));
    }
    let count = u32::from_le_bytes([bytes[8], bytes[9], bytes[10], bytes[11]]) as usize;
    let expected = SPKB_HEADER_BYTES + count * SPKB_ENTRY_BYTES;
    if bytes.len() < expected {
        return Err(format!("Truncated SPKB file: got {}, need {expected}", bytes.len()));
    }
    let mut entries = Vec::with_capacity(count);
    let mut off = SPKB_HEADER_BYTES;
    for _ in 0..count {
        let hash = u64::from_le_bytes(bytes[off..off + 8].try_into().unwrap());
        let raw_mv = u16::from_le_bytes([bytes[off + 8], bytes[off + 9]]);
        let score_cp = i16::from_le_bytes([bytes[off + 10], bytes[off + 11]]);
        off += SPKB_ENTRY_BYTES;
        entries.push(DeepBookEntry {
            hash,
            mv: Move(raw_mv),
            score_cp,
        });
    }
    Ok(entries)
}

pub fn load_deep_book_file(path: &str) -> Result<usize, String> {
    let bytes = std::fs::read(path).map_err(|e| format!("Failed to read {path}: {e}"))?;
    let entries = parse_spkb(&bytes)?;
    let n = entries.len();
    if let Ok(mut guard) = RUNTIME_DEEP_BOOK.write() {
        *guard = Some(Arc::new(entries));
    }
    Ok(n)
}

fn get_deep_book() -> Option<Arc<Vec<DeepBookEntry>>> {
    if let Ok(guard) = RUNTIME_DEEP_BOOK.read()
        && let Some(ref b) = *guard
    {
        return Some(b.clone());
    }
    #[cfg(feature = "embed-book")]
    {
        let b = EMBEDDED_DEEP_BOOK.get_or_init(|| {
            const BYTES: &[u8] = include_bytes!("../nets/fortress.book");
            Arc::new(parse_spkb(BYTES).expect("valid embedded SPKB fortress book"))
        });
        return Some(b.clone());
    }
    #[cfg(not(feature = "embed-book"))]
    None
}

fn is_legal_move(board: &mut Board, candidate: Move) -> bool {
    let mut list = MoveList::new();
    generate_all(board, &mut list);
    for &m in list.as_slice() {
        if m == candidate {
            let ok = board.make_move(m);
            if ok {
                board.unmake_move(m);
                return true;
            }
            return false;
        }
    }
    false
}

/// Curated moves registered for `hash` (used by `bookgen` to anchor tree expansion).
pub fn curated_moves_for_hash(hash: u64) -> Vec<&'static str> {
    book_table()
        .get(&hash)
        .map(|v| v.iter().map(|e| e.mv).collect())
        .unwrap_or_default()
}

pub fn curated_lines() -> (
    &'static [(u16, &'static [&'static str])],
    &'static [(u16, &'static [&'static str])],
) {
    (WHITE_LINES, BLACK_LINES)
}

#[derive(Clone, Copy)]
struct BookEntry {
    mv: &'static str,
    weight: u16,
}

/// Curated White Repertoire: ONLY White's moves (even plies: 0, 2, 4, ...) are registered.
/// Every line opens `1.d4` and steers into Queen's Gambit / rock-solid positional setups.
const WHITE_LINES: &[(u16, &[&str])] = &[
    // === 1.d4 d5 2.c4: Queen's Gambit Mainlines ===
    // QGD Classical / Exchange Carlsbad (high weight: rock-solid structural squeeze)
    (
        50,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "c4d5", "e6d5", "c1g5", "f8e7",
            "e2e3", "c7c6", "f1d3", "b8d7", "d1c2", "e8g8", "g1f3",
        ],
    ),
    (
        35,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "c1g5", "f8e7", "e2e3", "e8g8",
            "g1f3", "h7h6", "g5h4", "b7b6", "a1c1", "c8b7", "c4d5", "f6d5",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "f8e7", "c4d5", "e6d5", "c1f4", "g8f6",
            "e2e3", "c7c6", "f1d3", "e8g8", "d1c2",
        ],
    ),
    // QGD Ragozin / Semi-Tarrasch / Tarrasch
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "g1f3", "f8b4", "c4d5", "e6d5",
            "c1g5", "h7h6", "g5h4", "c7c5", "e2e3",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "c7c5", "c4d5", "e6d5", "g1f3", "b8c6",
            "g2g3", "g8f6", "f1g2", "f8e7", "e1g1", "e8g8",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "c7c6", "g1f3", "g8f6", "e2e3", "b8d7",
            "d1c2", "f8d6", "f1d3", "e8g8", "e1g1",
        ],
    ),
    // QG vs Slav (2...c6) — Mainline solid setup
    (
        45,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
            "e2e3", "e7e6", "f1c4", "f8b4", "e1g1", "e8g8", "d1e2",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "e7e6", "e2e3", "b8d7",
            "d1c2", "f8d6", "f1d3", "e8g8", "e1g1",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "a7a6", "e2e3", "b7b5",
            "b2b3", "c8g4", "f1e2", "e7e6", "e1g1",
        ],
    ),
    (
        20,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "d5c4", "e2e3", "c8e6", "b1d2", "b7b5",
            "f1e2",
        ],
    ),
    // Queen's Gambit Accepted (2...dxc4)
    (
        40,
        &[
            "d2d4", "d7d5", "c2c4", "d5c4", "g1f3", "g8f6", "e2e3", "e7e6", "f1c4", "c7c5",
            "e1g1", "a7a6", "c4b3", "b8c6", "b1c3",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "d5c4", "g1f3", "a7a6", "e2e3", "e7e6", "f1c4", "g8f6",
            "e1g1", "c7c5", "d1e2",
        ],
    ),
    (
        20,
        &[
            "d2d4", "d7d5", "c2c4", "d5c4", "g1f3", "c7c5", "e2e3", "c5d4", "f1c4", "e7e6",
            "e3d4", "g8f6", "e1g1",
        ],
    ),
    // Albin Countergambit / Chigorin / Baltic / Symmetrical Austrian
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "e7e5", "d4e5", "d5d4", "g1f3", "b8c6", "g2g3", "c8e6",
            "b1d2", "d8d7", "f1g2",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "b8c6", "g1f3", "c8g4", "c4d5", "g4f3", "g2f3", "d8d5",
            "e2e3", "e7e5", "b1c3",
        ],
    ),
    (
        20,
        &[
            "d2d4", "d7d5", "c2c4", "c8f5", "c4d5", "f5b1", "a1b1", "d8d5", "g1f3", "e7e6",
            "a2a3",
        ],
    ),
    (
        20,
        &[
            "d2d4", "d7d5", "c2c4", "c7c5", "c4d5", "g8f6", "g1f3", "c5d4", "d1d4", "d8d5",
            "b1c3", "d5d4", "f3d4",
        ],
    ),

    // === 1.d4 Nf6 2.c4: Solid Anti-Indian Systems ===
    // 2...e6 -> 3.Nf3 (avoids Nimzo doubled pawns; transposes to QGD / Catalan / QID / Bogo)
    (
        40,
        &[
            "d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "d7d5", "b1c3", "f8e7", "c1g5", "e8g8",
            "e2e3", "h7h6", "g5h4", "b7b6", "a1c1",
        ],
    ),
    (
        30,
        &[
            "d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "b7b6", "g2g3", "c8b7", "f1g2", "f8e7",
            "e1g1", "e8g8", "b1c3", "f6e4", "c1d2",
        ],
    ),
    (
        30,
        &[
            "d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "f8b4", "c1d2", "d8e7", "g2g3", "b8c6",
            "b1c3", "b4c3", "d2c3", "f6e4", "a1c1",
        ],
    ),
    (
        25,
        &[
            "d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "c7c5", "d4d5", "e6d5", "c4d5", "d7d6",
            "b1c3", "g7g6", "e2e4", "f8g7", "f1e2", "e8g8", "e1g1",
        ],
    ),
    // King's Indian Defense (2...g6) — Classical solid squeeze
    (
        35,
        &[
            "d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "f8g7", "e2e4", "d7d6", "g1f3", "e8g8",
            "f1e2", "e7e5", "e1g1", "b8c6", "d4d5", "c6e7", "f3e1",
        ],
    ),
    // Grunfeld Defense (2...g6 3.Nc3 d5) — Solid Exchange with Be3/Nf3
    (
        35,
        &[
            "d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "d7d5", "c4d5", "f6d5", "e2e4", "d5c3",
            "b2c3", "f8g7", "g1f3", "c7c5", "a1b1", "e8g8", "f1e2",
        ],
    ),
    // Benoni / Benko Gambit
    (
        25,
        &[
            "d2d4", "g8f6", "c2c4", "c7c5", "d4d5", "e7e6", "b1c3", "e6d5", "c4d5", "d7d6",
            "e2e4", "g7g6", "g1f3", "f8g7", "f1e2", "e8g8", "e1g1",
        ],
    ),
    (
        20,
        &[
            "d2d4", "g8f6", "c2c4", "c7c5", "d4d5", "b7b5", "c4b5", "a7a6", "b5a6", "c8a6",
            "b1c3", "d7d6", "g1f3", "g7g6", "e2e4", "a6f1", "e1f1",
        ],
    ),
    // Old Indian / Budapest
    (
        20,
        &[
            "d2d4", "g8f6", "c2c4", "d7d6", "b1c3", "b8d7", "e2e4", "e7e5", "g1f3", "f8e7",
            "f1e2", "e8g8", "e1g1",
        ],
    ),
    (
        20,
        &[
            "d2d4", "g8f6", "c2c4", "e7e5", "d4e5", "f6g4", "g1f3", "b8c6", "c1f4", "f8b4",
            "b1d2", "d8e7", "e2e3",
        ],
    ),

    // === 1.d4 Other First Moves ===
    // 1...e6 (transposes to QGD / Anti-Nimzo)
    (
        30,
        &[
            "d2d4", "e7e6", "c2c4", "d7d5", "b1c3", "g8f6", "c4d5", "e6d5", "c1g5", "f8e7",
            "e2e3", "c7c6", "f1d3",
        ],
    ),
    // 1...c6 (Slav transposition)
    (
        30,
        &[
            "d2d4", "c7c6", "c2c4", "d7d5", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
            "e2e3",
        ],
    ),
    // 1...f5 (Dutch Defense — solid g3+Bg2 fianchetto)
    (
        25,
        &[
            "d2d4", "f7f5", "g2g3", "g8f6", "f1g2", "e7e6", "g1f3", "f8e7", "e1g1", "e8g8",
            "c2c4", "d7d6", "b1c3",
        ],
    ),
    (
        20,
        &[
            "d2d4", "f7f5", "g2g3", "g8f6", "f1g2", "g7g6", "g1f3", "f8g7", "e1g1", "e8g8",
            "c2c4", "d7d6", "b1c3",
        ],
    ),
    // 1...g6 / 1...d6 (Modern / Pirc -> solid c4+Nc3+e4)
    (
        25,
        &[
            "d2d4", "g7g6", "c2c4", "f8g7", "b1c3", "d7d6", "e2e4", "g8f6", "g1f3", "e8g8",
            "f1e2",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d6", "c2c4", "g8f6", "b1c3", "g7g6", "e2e4", "f8g7", "g1f3", "e8g8",
            "f1e2",
        ],
    ),
    // 1...c5 (Old Benoni)
    (
        20,
        &[
            "d2d4", "c7c5", "d4d5", "g8f6", "b1c3", "d7d6", "e2e4", "g7g6", "g1f3", "f8g7",
            "f1e2", "e8g8", "e1g1",
        ],
    ),
    // 1...b6 (Owen's / English Defense)
    (
        20,
        &[
            "d2d4", "b7b6", "c2c4", "c8b7", "b1c3", "e7e6", "a2a3", "g8f6", "g1f3", "d7d5",
            "c4d5", "e6d5",
        ],
    ),
];

/// Curated Black Repertoire: ONLY Black's moves (odd plies: 1, 3, 5, ...) are registered.
/// - Against `1.e4`: 100% **Caro-Kann (`1...c6`)**
/// - Against `1.d4`: 100% **Slav / Semi-Slav (`1...d5` -> `2...c6`)** & rock-solid anti-London
/// - Against `1.c4`: **Slav / Caro-Slav (`1...c6`)**
/// - Against `1.Nf3`: **Slav (`1...d5`)**
const BLACK_LINES: &[(u16, &[&str])] = &[
    // === 1.e4 c6: CARO-KANN FORTRESS ===
    // Classical Mainline (3.Nc3 dxe4 4.Nxe4 Bf5)
    (
        50,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "b1c3", "d5e4", "c3e4", "c8f5", "e4g3", "f5g6",
            "h2h4", "h7h6", "g1f3", "b8d7", "h4h5", "g6h7", "f1d3", "h7d3", "d1d3", "e7e6",
        ],
    ),
    (
        35,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "b1c3", "d5e4", "c3e4", "c8f5", "e4g3", "f5g6",
            "g1f3", "b8d7", "f1d3", "g6d3", "d1d3", "e7e6", "e1g1", "g8f6",
        ],
    ),
    // 3.Nd2 dxe4 4.Nxe4 Bf5 (transposes to Classical)
    (
        40,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "b1d2", "d5e4", "d2e4", "c8f5", "e4g3", "f5g6",
            "g1f3", "b8d7", "h2h4", "h7h6", "h4h5", "g6h7", "f1d3", "h7d3", "d1d3", "e7e6",
        ],
    ),
    // Advance Variation (3.e5 Bf5) — Short, Tal, Bayonet, Nd2, c3
    (
        45,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "g1f3", "e7e6", "f1e2", "c6c5",
            "c1e3", "c5d4", "f3d4", "g8e7", "e1g1", "b8c6",
        ],
    ),
    (
        35,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "h2h4", "h7h5", "f1d3", "f5d3",
            "d1d3", "e7e6", "g1f3", "d8a5", "c2c3", "a5a6",
        ],
    ),
    (
        30,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "b1c3", "e7e6", "g2g4", "f5g6",
            "g1e2", "c6c5", "h2h4", "h7h5", "e2f4", "g6h7", "f4h5", "b8c6",
        ],
    ),
    (
        30,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "b1d2", "e7e6", "d2b3", "b8d7",
            "g1f3", "h7h6", "f1e2", "g8e7", "e1g1", "a7a6",
        ],
    ),
    (
        30,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "c2c3", "e7e6", "g1f3", "c6c5",
            "f1e2", "b8c6", "e1g1", "c5d4", "c3d4", "g8e7",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4e5", "c8f5", "f1d3", "f5d3", "d1d3", "e7e6",
            "g1f3", "c6c5", "c2c3", "b8c6",
        ],
    ),
    // Exchange Caro-Kann (3.exd5 cxd5)
    (
        40,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4d5", "c6d5", "f1d3", "b8c6", "c2c3", "g8f6",
            "c1f4", "c8g4", "d1b3", "d8d7", "b1d2", "e7e6",
        ],
    ),
    (
        30,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4d5", "c6d5", "g1f3", "b8c6", "f1d3", "c8g4",
            "c2c3", "e7e6", "e1g1", "f8d6",
        ],
    ),
    // Panov-Botvinnik Attack (3.exd5 cxd5 4.c4)
    (
        35,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4d5", "c6d5", "c2c4", "g8f6", "b1c3", "b8c6",
            "g1f3", "c8g4", "c4d5", "f6d5", "d1b3", "g4f3", "g2f3", "e7e6",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "e4d5", "c6d5", "c2c4", "g8f6", "b1c3", "e7e6",
            "g1f3", "f8b4", "c4d5", "f6d5", "c1d2", "b8c6",
        ],
    ),
    // Two Knights Attack (2.Nc3 d5 3.Nf3 Bg4)
    (
        40,
        &[
            "e2e4", "c7c6", "b1c3", "d7d5", "g1f3", "c8g4", "h2h3", "g4f3", "d1f3", "e7e6",
            "d2d4", "g8f6", "f1d3", "d5e4", "c3e4", "f6e4", "f3e4", "b8d7",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "g1f3", "d7d5", "b1c3", "c8g4", "h2h3", "g4f3", "d1f3", "e7e6",
            "d2d3", "g8f6", "g2g3", "f8b4",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "g1f3", "d7d5", "e4d5", "c6d5", "d2d4", "b8c6", "f1d3", "c8g4",
            "c2c3", "e7e6",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "g1f3", "d7d5", "e4e5", "c8g4", "h2h3", "g4f3", "d1f3", "e7e6",
            "d2d4", "c6c5",
        ],
    ),
    // Fantasy Variation (3.f3) — clean anti-Fantasy `e6`
    (
        30,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "f2f3", "e7e6", "b1c3", "f8b4", "c1f4", "g8f6",
            "e4e5", "f6d7",
        ],
    ),
    // Accelerated Panov (2.c4 d5) & Hillbilly / 2.d3 / 2.Bc4
    (
        25,
        &[
            "e2e4", "c7c6", "c2c4", "d7d5", "e4d5", "c6d5", "c4d5", "g8f6", "b1c3", "f6d5",
            "g1f3", "b8c6",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "d2d3", "d7d5", "b1d2", "e7e5", "g1f3", "f8d6", "g2g3", "g8f6",
            "f1g2", "e8g8",
        ],
    ),
    (
        25,
        &[
            "e2e4", "c7c6", "f1c4", "d7d5", "e4d5", "c6d5", "c4b3", "b8c6", "d2d4", "g8f6",
            "g1f3", "c8g4",
        ],
    ),
    // 2.d4 d5 3.f3 dxe4 or 3.Bd3 dxe4
    (
        20,
        &[
            "e2e4", "c7c6", "d2d4", "d7d5", "f1d3", "d5e4", "d3e4", "g8f6", "e4f3", "c8f5",
            "g1e2", "e7e6",
        ],
    ),

    // === 1.d4 d5: SLAV / SEMI-SLAV CONCRETE WALL ===
    // Mainline Slav (2.c4 c6 3.Nf3 Nf6 4.Nc3 dxc4 5.a4 Bf5)
    (
        50,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
            "e2e3", "e7e6", "f1c4", "f8b4", "e1g1", "e8g8", "d1e2", "b8d7",
        ],
    ),
    (
        35,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
            "f3e5", "b8d7", "e5c4", "d8c7", "g2g3", "e7e5",
        ],
    ),
    // Slow Slav (3.Nf3 Nf6 4.e3 Bf5)
    (
        35,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "e2e3", "c8f5", "b1c3", "e7e6",
            "f3h4", "f5e4", "f2f3", "e4g6", "d1b3", "d8b6",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "e2e3", "c8f5", "f1d3", "f5d3",
            "d1d3", "e7e6", "e1g1", "b8d7",
        ],
    ),
    // Exchange Slav (3.cxd5 cxd5) — rock-solid symmetrical fortress
    (
        40,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "c4d5", "c6d5", "b1c3", "g8f6", "c1f4", "b8c6",
            "e2e3", "c8f5", "g1f3", "e7e6", "f1b5", "f6d7",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "c4d5", "c6d5", "g1f3", "g8f6", "b1c3", "b8c6",
            "c1f4", "c8f5", "e2e3", "e7e6", "f1d3", "f5d3", "d1d3", "f8e7",
        ],
    ),
    // 3.Nc3 Nf6 (transposes to Mainline Slav / Exchange Slav / Semi-Slav)
    (
        35,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "b1c3", "g8f6", "e2e3", "e7e6", "g1f3", "b8d7",
            "f1d3", "d5c4", "d3c4", "b7b5", "c4d3", "c8b7",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "b1c3", "g8f6", "c4d5", "c6d5", "c1f4", "b8c6",
            "e2e3", "c8f5", "g1f3", "e7e6",
        ],
    ),
    // 3.e3 Nf6 (Semi-Slav)
    (
        25,
        &[
            "d2d4", "d7d5", "c2c4", "c7c6", "e2e3", "g8f6", "b1c3", "e7e6", "g1f3", "b8d7",
            "f1d3", "d5c4", "d3c4", "b7b5",
        ],
    ),
    // Anti-London System (2.Bf4 Nf6 3.e3 c5) — kills London attacks cold
    (
        40,
        &[
            "d2d4", "d7d5", "c1f4", "g8f6", "e2e3", "c7c5", "c2c3", "b8c6", "b1d2", "e7e6",
            "g1f3", "f8d6", "f4g3", "e8g8", "f1d3", "b7b6",
        ],
    ),
    (
        30,
        &[
            "d2d4", "d7d5", "g1f3", "g8f6", "c1f4", "c7c5", "e2e3", "b8c6", "c2c3", "e7e6",
            "b1d2", "f8d6", "f4g3", "e8g8",
        ],
    ),
    // 2.Nf3 Nf6 (transposes to Slav vs 3.c4, Anti-Colle vs 3.e3, Anti-Catalan vs 3.g3)
    (
        35,
        &[
            "d2d4", "d7d5", "g1f3", "g8f6", "c2c4", "c7c6", "b1c3", "d5c4", "a2a4", "c8f5",
            "e2e3", "e7e6",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "g1f3", "g8f6", "e2e3", "c7c5", "c2c3", "b8c6", "f1d3", "c8g4",
            "b1d2", "e7e6",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "g1f3", "g8f6", "g2g3", "c7c6", "f1g2", "c8f5", "e1g1", "e7e6",
            "c2c4", "h7h6",
        ],
    ),
    // Jobava London / Veresov / Colle / 2.c3
    (
        25,
        &[
            "d2d4", "d7d5", "b1c3", "g8f6", "c1f4", "c7c5", "e2e3", "c5d4", "e3d4", "a7a6",
            "g1f3", "b8c6",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "b1c3", "g8f6", "c1g5", "b8d7", "e2e3", "e7e6", "g1f3", "f8e7",
            "f1d3", "c7c5",
        ],
    ),
    (
        25,
        &[
            "d2d4", "d7d5", "e2e3", "g8f6", "f1d3", "c7c5", "c2c3", "b8c6", "f2f4", "c8g4",
            "g1f3", "e7e6",
        ],
    ),

    // === 1.c4 (English) & 1.Nf3 (Reti) -> Universal Slav / Caro-Slav ===
    (
        40,
        &[
            "c2c4", "c7c6", "g1f3", "d7d5", "d2d4", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
        ],
    ),
    (
        35,
        &[
            "c2c4", "c7c6", "g1f3", "d7d5", "e2e3", "g8f6", "b1c3", "e7e6", "d2d4", "b8d7",
        ],
    ),
    (
        30,
        &[
            "c2c4", "c7c6", "g1f3", "d7d5", "g2g3", "g8f6", "f1g2", "d5c4", "e1g1", "b8d7",
            "d1c2", "d7b6",
        ],
    ),
    (
        30,
        &[
            "c2c4", "c7c6", "b1c3", "d7d5", "c4d5", "c6d5", "d2d4", "g8f6", "c1f4", "b8c6",
            "e2e3", "c8f5",
        ],
    ),
    (
        30,
        &[
            "c2c4", "c7c6", "d2d4", "d7d5", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5",
        ],
    ),
    (
        30,
        &[
            "c2c4", "c7c6", "e2e4", "d7d5", "e4d5", "c6d5", "c4d5", "g8f6", "b1c3", "f6d5",
        ],
    ),
    // 1.Nf3 d5 -> Slav structure
    (
        40,
        &[
            "g1f3", "d7d5", "d2d4", "g8f6", "c2c4", "c7c6", "b1c3", "d5c4", "a2a4", "c8f5",
        ],
    ),
    (
        35,
        &[
            "g1f3", "d7d5", "g2g3", "g8f6", "f1g2", "c7c6", "e1g1", "c8f5", "d2d3", "e7e6",
            "b1d2", "h7h6",
        ],
    ),
    (
        35,
        &[
            "g1f3", "d7d5", "c2c4", "c7c6", "e2e3", "g8f6", "b1c3", "e7e6", "d2d4", "b8d7",
        ],
    ),
    (
        30,
        &[
            "g1f3", "d7d5", "e2e3", "g8f6", "c2c4", "e7e6", "b2b3", "f8e7", "c1b2", "e8g8",
        ],
    ),
    // Rare first moves: 1.g3, 1.b3, 1.f4, 1.Nc3 -> solid d5 + c6 fortress
    (
        25,
        &[
            "g2g3", "d7d5", "f1g2", "g8f6", "g1f3", "c7c6", "e1g1", "c8f5", "d2d3", "e7e6",
        ],
    ),
    (
        25,
        &[
            "b2b3", "d7d5", "c1b2", "g8f6", "e2e3", "c7c5", "g1f3", "e7e6", "f1e2", "b8c6",
        ],
    ),
    (
        25,
        &[
            "f2f4", "d7d5", "g1f3", "g8f6", "e2e3", "c7c5", "f1e2", "b8c6", "e1g1", "e7e6",
        ],
    ),
    (
        25,
        &[
            "b1c3", "d7d5", "d2d4", "g8f6", "c1f4", "c7c5", "e2e3", "c5d4", "e3d4", "a7a6",
        ],
    ),
];

type BookMap = HashMap<u64, Vec<BookEntry>>;
static BOOK_TABLE: OnceLock<BookMap> = OnceLock::new();

fn register_lines(map: &mut BookMap, lines: &[(u16, &[&'static str])], target_side: Color) {
    for &(weight, line) in lines {
        let mut b = Board::startpos();
        for &mv_str in line {
            let Some(m) = parse_uci_move(&mut b, mv_str) else {
                #[cfg(debug_assertions)]
                panic!("Invalid book move '{mv_str}' in line {line:?}");
                #[cfg(not(debug_assertions))]
                break;
            };
            if b.side == target_side {
                let entries = map.entry(b.hash).or_default();
                if let Some(existing) = entries.iter_mut().find(|e| e.mv == mv_str) {
                    existing.weight = existing.weight.saturating_add(weight);
                } else {
                    entries.push(BookEntry { mv: mv_str, weight });
                }
            }
            b.make_move(m);
        }
    }
}

fn book_table() -> &'static BookMap {
    BOOK_TABLE.get_or_init(|| {
        let mut map = HashMap::with_capacity(512);
        register_lines(&mut map, WHITE_LINES, Color::White);
        register_lines(&mut map, BLACK_LINES, Color::Black);
        map
    })
}

/// Eagerly initialize both the curated book table and embedded SPKB deep book.
pub fn warmup() {
    let _ = book_table();
    let _ = get_deep_book();
}

/// Number of entries currently loaded in the SPKB deep book.
pub fn deep_book_len() -> usize {
    get_deep_book().map(|b| b.len()).unwrap_or(0)
}

fn probe_with_hash(board: &mut Board, hash: u64, game_seed: u64) -> Option<Move> {
    if let Some(entries) = book_table().get(&hash)
        && !entries.is_empty()
    {
        let total_weight: u64 = entries.iter().map(|e| e.weight as u64).sum();
        if total_weight > 0 {
            // SplitMix64 hash of board hash + game_seed for reproducible weighted variety across games
            let mut x = hash ^ game_seed.wrapping_mul(0x9E37_79B9_7F4A_7C15);
            x = (x ^ (x >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
            x = (x ^ (x >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
            x ^= x >> 31;
            let mut pick = x % total_weight;

            for e in entries {
                let w = e.weight as u64;
                if pick < w {
                    if let Some(m) = parse_uci_move(board, e.mv) {
                        return Some(m);
                    }
                } else {
                    pick -= w;
                }
            }
            for e in entries {
                if let Some(m) = parse_uci_move(board, e.mv) {
                    return Some(m);
                }
            }
        }
    }

    // Fall through to deep pre-computed SPKB binary cheat-sheet (O(log N) binary search, ~15ns)
    if let Some(deep) = get_deep_book()
        && let Ok(idx) = deep.binary_search_by_key(&hash, |e| e.hash)
    {
        let mv = deep[idx].mv;
        if is_legal_move(board, mv) {
            return Some(mv);
        }
    }
    None
}

/// Probe the built-in Zobrist-indexed fortress opening book + deep pre-computed SPKB cheat sheet.
/// Works identically for both `position startpos moves ...` and `position fen ...` (including
/// FEN producers like python-chess that write `ep = '-'` when no legal en-passant capture exists),
/// and automatically handles move-order transpositions.
pub fn probe(board: &mut Board, game_seed: u64) -> Option<Move> {
    if let Some(mv) = probe_with_hash(board, board.hash, game_seed) {
        return Some(mv);
    }

    // En-passant hash fallback: Spike's make_move always hashes ep_file after a double pawn push,
    // whereas FEN producers like python-chess write '-' unless an ep capture is legal.
    if board.ep_sq == 64 {
        let z = zobrist::keys();
        let opp = board.side.flip();
        let opp_pawns = board.piece_bb(opp, Piece::Pawn);
        let occ = board.occ();
        for f in 0..8usize {
            let (pawn_sq, sq_mid, sq_orig) = match opp {
                Color::White => (24 + f, 16 + f, 8 + f),
                Color::Black => (32 + f, 40 + f, 48 + f),
            };
            if ((opp_pawns >> pawn_sq) & 1) != 0
                && ((occ >> sq_mid) & 1) == 0
                && ((occ >> sq_orig) & 1) == 0
            {
                let alt_hash = board.hash ^ z.ep_file[f];
                if let Some(mv) = probe_with_hash(board, alt_hash, game_seed) {
                    return Some(mv);
                }
            }
        }
    }
    None
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn all_book_lines_are_100_percent_legal() {
        for (label, lines) in [("WHITE", WHITE_LINES), ("BLACK", BLACK_LINES)] {
            for (idx, &(_, line)) in lines.iter().enumerate() {
                let mut b = Board::startpos();
                for (ply, &mv_str) in line.iter().enumerate() {
                    let m = parse_uci_move(&mut b, mv_str).unwrap_or_else(|| {
                        panic!("Illegal move in {label} line #{idx} ply {ply}: '{mv_str}' ({line:?})")
                    });
                    b.make_move(m);
                }
            }
        }
    }

    #[test]
    fn repertoire_enforces_qg_carokann_slav_and_transpositions() {
        // White ALWAYS opens 1.d4 (Queen's Gambit)
        for seed in 0..20 {
            let mut b = Board::startpos();
            let m = probe(&mut b, seed).expect("startpos must be in book");
            assert_eq!(m.to_uci(), "d2d4", "White must open 1.d4");
        }
        // Black ALWAYS plays Caro-Kann (1...c6) vs 1.e4
        for seed in 0..20 {
            let mut b = Board::startpos();
            let e4 = parse_uci_move(&mut b, "e2e4").unwrap();
            b.make_move(e4);
            let m = probe(&mut b, seed).expect("1.e4 must be answered");
            assert_eq!(m.to_uci(), "c7c6", "Black must answer 1.e4 with Caro-Kann 1...c6");
        }
        // Black ALWAYS plays 1...d5 vs 1.d4, then Slav 2...c6 vs 2.c4
        for seed in 0..20 {
            let mut b = Board::startpos();
            let d4 = parse_uci_move(&mut b, "d2d4").unwrap();
            b.make_move(d4);
            let m1 = probe(&mut b, seed).expect("1.d4 must be answered");
            assert_eq!(m1.to_uci(), "d7d5");
            b.make_move(m1);
            let c4 = parse_uci_move(&mut b, "c2c4").unwrap();
            b.make_move(c4);
            let m2 = probe(&mut b, seed).expect("1.d4 d5 2.c4 must be answered");
            assert_eq!(m2.to_uci(), "c7c6", "Black must play Slav 2...c6");
        }
        // Transposition test: 1.c4 c6 2.d4 d5 3.Nf3 Nf6 -> White hits mainline Slav 4.Nc3
        let mut b = Board::startpos();
        for mv in ["c2c4", "c7c6", "d2d4", "d7d5", "g1f3", "g8f6"] {
            let m = parse_uci_move(&mut b, mv).unwrap();
            b.make_move(m);
        }
        let m = probe(&mut b, 0).expect("transposed Slav should hit book via Zobrist hash");
        assert_eq!(m.to_uci(), "b1c3");
    }
}
