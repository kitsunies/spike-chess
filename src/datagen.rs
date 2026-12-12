//! Pure self-play data generator (`spike datagen`) for 100% from-scratch NNUE training.
//! Supports distributed multi-machine clusters via `--seed <u64>`.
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

pub fn run_datagen(games: usize, threads: usize, nodes_per_move: u64, seed: u64, out_path: &str) {
    if let Some(parent) = std::path::Path::new(out_path).parent()
        && !parent.as_os_str().is_empty()
    {
        let _ = std::fs::create_dir_all(parent);
    }

    let file = File::create(out_path).expect("failed to create datagen output file");
    let writer = Arc::new(Mutex::new(BufWriter::with_capacity(1 << 20, file)));
    let games_done = Arc::new(AtomicUsize::new(0));
    let positions_done = Arc::new(AtomicUsize::new(0));
    let start = Instant::now();

    println!(
        "Starting Spike self-play datagen: games={games}, threads={threads}, nodes/move={nodes_per_move}, seed={seed}, out={out_path}"
    );

    std::thread::scope(|scope| {
        for tid in 0..threads.max(1) {
            let writer = writer.clone();
            let games_done = games_done.clone();
            let positions_done = positions_done.clone();

            scope.spawn(move || {
                let mut rng = Rng(
                    0x9E37_79B9_7F4A_7C15u64
                        ^ seed.wrapping_mul(0x94D0_49BB_1331_11EB)
                        ^ ((tid as u64 + 1).wrapping_mul(0xBF58_476D_1CE4_E5B9)),
                );
                let tt = TranspositionTable::new_mb(16);
                let mut searcher = Searcher::new(0);

                loop {
                    let g_idx = games_done.fetch_add(1, Ordering::Relaxed);
                    if g_idx >= games {
                        break;
                    }

                    tt.clear();
                    searcher.clear_heuristics();
                    let mut board = Board::startpos();

                    // Play 8-9 random legal opening plies for maximum opening diversity
                    let open_plies = 8 + (rng.next() & 1) as usize;
                    let mut opening_ok = true;
                    for _ in 0..open_plies {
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

                    // Reject lopsided blunder openings (>450 cp) so 100% of training games
                    // start from balanced, fighting chess positions (Stockfish/Viridithas standard).
                    let exit_res = searcher.search(
                        &mut board,
                        &tt,
                        SearchLimits {
                            max_nodes: 2500,
                            max_depth: 8,
                            silent: true,
                            ..Default::default()
                        },
                    );
                    if exit_res.best_move == Move::NULL || exit_res.score.abs() > 450 {
                        continue;
                    }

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

                        // Record quiet, non-check, non-extreme positions (<=2000 cp prevents eval inflation & int8 clamp)
                        if ply >= 2
                            && !board.in_check(board.side)
                            && !res.best_move.is_tactical()
                            && white_score.abs() <= 2000
                            && white_score.abs() < MATE_THRESHOLD - 100
                        {
                            samples.push((board.to_fen(), white_score));
                        }

                        if white_score.abs() >= 1000 {
                            win_streak += 1;
                            if win_streak >= 4 {
                                wdl = if white_score > 0 { 1.0 } else { 0.0 };
                                break;
                            }
                        } else {
                            win_streak = 0;
                        }

                        if ply >= 55 && white_score.abs() <= 15 {
                            draw_streak += 1;
                            if draw_streak >= 8 {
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
                        if (g_idx + 1) % 50 == 0 || g_idx + 1 == games {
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
