//! Compact, sound, sharp built-in opening book (toggleable via UCI `OwnBook`).
//! Zero external dependencies; instant lookup by move prefix.

use crate::board::Board;
use crate::movegen::parse_uci_move;
use crate::types::Move;

const LINES: &[&[&str]] = &[
    // Open Sicilian / Najdorf & Classical sharp mainlines
    &["e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "a7a6"],
    &["e2e4", "c7c5", "g1f3", "b8c6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "e7e5"],
    // Ruy Lopez / Italian
    &["e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1", "f8e7"],
    &["e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "c2c3", "g8f6", "d2d3", "d7d6"],
    // French / Caro-Kann sharp answers
    &["e2e4", "e7e6", "d2d4", "d7d5", "b1c3", "g8f6", "e4e5", "f6d7", "f2f4", "c7c5"],
    &["e2e4", "c7c6", "d2d4", "d7d5", "b1c3", "d5e4", "c3e4", "c8f5", "e4g3", "f5g6"],
    // Queen's Gambit Declined & Slav
    &["d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "c1g5", "f8e7", "e2e3", "e8g8"],
    &["d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4", "a2a4", "c8f5"],
    // King's Indian / Nimzo-Indian
    &["d2d4", "g8f6", "c2c4", "e7e6", "b1c3", "f8b4", "e2e3", "e8g8", "f1d3", "d7d5"],
    &["d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "f8g7", "e2e4", "d7d6", "g1f3", "e8g8"],
    // English & Reti
    &["c2c4", "e7e5", "b1c3", "g8f6", "g1f3", "b8c6", "g2g3", "d7d5", "c4d5", "f6d5"],
    &["g1f3", "d7d5", "d2d4", "g8f6", "c2c4", "e7e6", "b1c3", "f8e7", "c1f4", "e8g8"],
];

pub fn probe(board: &mut Board, history_uci: &[String]) -> Option<Move> {
    let ply = history_uci.len();
    let mut candidates: Vec<&str> = Vec::new();
    for line in LINES {
        if ply < line.len()
            && line[..ply]
                .iter()
                .zip(history_uci.iter())
                .all(|(a, b)| *a == b.as_str())
        {
            let next = line[ply];
            if !candidates.contains(&next) {
                candidates.push(next);
            }
        }
    }
    if candidates.is_empty() {
        return None;
    }
    // Deterministic variety based on board hash
    let pick = candidates[(board.hash as usize) % candidates.len()];
    parse_uci_move(board, pick)
}
