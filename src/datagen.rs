//! Pure self-play data generator (`spike datagen`) for 100% from-scratch NNUE training.
//! Produces plain-text training lines: `<FEN> | <eval_cp_white_pov> | <wdl_white_pov>`

use crate::board::Board;
use crate::movegen::generate_all;
use crate::search::{SearchLimits, Searcher};
use crate::tt::{MATE_THRESHOLD, TranspositionTable};
use crate::types::{Color, Move, MoveList};
use std::fs::File;
use std::io::{BufWriter, Write};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};
use std::time::Instant;

struct Rng(u64);

impl Rng {
    fn next(&mut self) -> u64 {
        let mut x = self.0;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        self.0 = x;
        x
    }
}

pub fn run_datagen(games: usize, threads: usize, nodes_per_move: u64, out_path: &str) {
    if let Some(parent) = std::path::Path::new(out_path).parent()
        && !parent.as_os_str().is_empty()
    {
        let _ = std::fs::create_dir_all(parent);
    }

    let file = File::create(out_path).expect("failed to create datagen output file");
    let writer = Arc::new(Mutex::new(BufWriter::new(file)));
    let games_done = Arc::new(AtomicUsize::new(0));
    let positions_done = Arc::new(AtomicUsize::new(0));
    let start = Instant::now();

    println!(
        "Starting Spike self-play datagen: games={games}, threads={threads}, nodes/move={nodes_per_move}, out={out_path}"
    );

    std::thread::scope(|scope| {
        for tid in 0..threads.max(1) {
            let writer = writer.clone();
            let games_done = games_done.clone();
            let positions_done = positions_done.clone();

            scope.spawn(move || {
                let mut rng = Rng(0x9E37_79B9_7F4A_7C15u64 ^ ((tid as u64 + 1) * 0xBF58_476D_1CE4_E5B9));
                let tt = TranspositionTable::new_mb(16);
                let mut searcher = Searcher::new(0); // Neutral contempt for clean training labels

                loop {
                    let g_idx = games_done.fetch_add(1, Ordering::Relaxed);
                    if g_idx >= games {
                        break;
                    }

                    tt.clear();
                    searcher.clear_heuristics();
                    let mut board = Board::startpos();

                    // Play 8 random legal opening plies for maximum opening diversity
                    let mut opening_ok = true;
                    for _ in 0..8 {
                        let mut raw = MoveList::new();
                        generate_all(&board, &mut raw);
                        let mut legal = Vec::with_capacity(raw.len);
                        for &m in raw.as_slice() {
                            if board.make_move(m) {
                                legal.push(m);
                                board.unmake_move(m);
                            }
                        }
                        if legal.is_empty() {
                            opening_ok = false;
                            break;
                        }
                        let pick = legal[(rng.next() as usize) % legal.len()];
                        board.make_move(pick);
                    }
                    if !opening_ok {
                        continue;
                    }

                    // Play out game with fixed node budget, recording quiet positions
                    let mut samples: Vec<(String, i32)> = Vec::with_capacity(128);
                    let mut win_streak = 0i32;
                    let mut draw_streak = 0i32;
                    let mut wdl = 0.5f32;

                    for ply in 0..240 {
                        if board.is_draw(0) {
                            wdl = 0.5;
                            break;
                        }

                        let res = searcher.search(
                            &mut board,
                            &tt,
                            SearchLimits {
                                max_nodes: nodes_per_move,
                                max_depth: 16,
                                silent: true,
                                ..Default::default()
                            },
                        );

                        if res.best_move == Move::NULL {
                            if board.in_check(board.side) {
                                wdl = if board.side == Color::White { 0.0 } else { 1.0 };
                            } else {
                                wdl = 0.5;
                            }
                            break;
                        }

                        let white_score = if board.side == Color::White {
                            res.score
                        } else {
                            -res.score
                        };

                        // Record quiet, non-check, non-mate positions after move 6
                        if ply >= 4
                            && !board.in_check(board.side)
                            && !res.best_move.is_tactical()
                            && white_score.abs() < MATE_THRESHOLD - 100
                        {
                            samples.push((board.to_fen(), white_score));
                        }

                        // Adjudication for speed
                        if white_score.abs() >= 1000 {
                            win_streak += 1;
                            if win_streak >= 4 {
                                wdl = if white_score > 0 { 1.0 } else { 0.0 };
                                break;
                            }
                        } else {
                            win_streak = 0;
                        }

                        if ply >= 60 && white_score.abs() <= 15 {
                            draw_streak += 1;
                            if draw_streak >= 10 {
                                wdl = 0.5;
                                break;
                            }
                        } else {
                            draw_streak = 0;
                        }

                        board.make_move(res.best_move);
                    }

                    if !samples.is_empty() {
                        let mut guard = writer.lock().unwrap();
                        for (fen, cp) in &samples {
                            let _ = writeln!(guard, "{fen} | {cp} | {wdl:.1}");
                        }
                        let total = positions_done.fetch_add(samples.len(), Ordering::Relaxed)
                            + samples.len();
                        if (g_idx + 1) % 25 == 0 || g_idx + 1 == games {
                            let dt = start.elapsed().as_secs_f64();
                            println!(
                                "Datagen: {}/{} games | {} positions ({:.0} pos/s)",
                                (g_idx + 1).min(games),
                                games,
                                total,
                                total as f64 / dt.max(1e-6)
                            );
                        }
                    }
                }
            });
        }
    });

    let _ = writer.lock().unwrap().flush();
    let total = positions_done.load(Ordering::Relaxed);
    let dt = start.elapsed().as_secs_f64();
    println!(
        "Datagen complete: {games} games, {total} positions in {dt:.2}s ({:.0} pos/s) -> {out_path}",
        total as f64 / dt.max(1e-6)
    );
}
