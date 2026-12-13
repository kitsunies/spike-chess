//! Pure self-play data generator (`spike datagen`) for 100% from-scratch NNUE training.
//! Supports distributed multi-machine clusters via `--seed <u64>`.
//! Features:
//! - Soft-node iteration-boundary search limits (clean, non-aborted aspiration scores)
//! - 50% Standard startpos (8-9 random plies) + 50% castling-safe Pseudo-DFRC (6-7 random plies)
//! - Opening balance exit filter (|eval| <= 350 cp) so zero Queen-down blowouts pollute training
//! - Strict win/draw adjudication (>=1500 cp x 5 plies; <=12 cp x 8 plies after ply 60)
//! - Produces plain-text training lines: `<FEN> | <eval_cp_white_pov> | <wdl_white_pov>`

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
    #[inline]
    fn next(&mut self) -> u64 {
        let mut x = self.0;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        self.0 = x;
        x
    }
}

/// Build a castling-safe Pseudo-DFRC back rank:
/// Kings stay on e1/e8 and Rooks on a1/h1/a8/h8 so standard castling stays 100% legal,
/// while {N, B, Q, B, N} are randomly permuted across {b, c, d, f, g} with opposite-colored
/// bishops independently for White and Black (900 rich, balanced starting setups!).
fn random_pseudo_dfrc_rank(rng: &mut Rng, upper: bool) -> String {
    // Slots: 0=b(light/dark), 1=c, 2=d, 3=f, 4=g (files 1,2,3,5,6)
    // File parity: b(1)=odd, c(2)=even, d(3)=odd, f(5)=odd, g(6)=even
    let even_slots = [1usize, 4]; // c, g
    let odd_slots = [0usize, 2, 3]; // b, d, f
    let mut inner = ['n'; 5];
    let b_even = even_slots[(rng.next() as usize) % even_slots.len()];
    let b_odd = odd_slots[(rng.next() as usize) % odd_slots.len()];
    inner[b_even] = 'b';
    inner[b_odd] = 'b';
    let mut rem = [0usize; 3];
    let mut rc = 0;
    for s in 0..5 {
        if s != b_even && s != b_odd {
            rem[rc] = s;
            rc += 1;
        }
    }
    let q_slot = rem[(rng.next() as usize) % 3];
    inner[q_slot] = 'q';
    let full = ['r', inner[0], inner[1], inner[2], 'k', inner[3], inner[4], 'r'];
    if upper {
        full.iter().map(|c| c.to_ascii_uppercase()).collect()
    } else {
        full.iter().collect()
    }
}

fn make_starting_board(rng: &mut Rng) -> (Board, usize) {
    if (rng.next() & 1) == 0 {
        // 50% Standard startpos + 8-9 random plies
        (Board::startpos(), 8 + (rng.next() & 1) as usize)
    } else {
        // 50% Castling-safe Pseudo-DFRC + 6-7 random plies
        let black_rank = random_pseudo_dfrc_rank(rng, false);
        let white_rank = random_pseudo_dfrc_rank(rng, true);
        let fen = format!("{black_rank}/pppppppp/8/8/8/8/PPPPPPPP/{white_rank} w KQkq - 0 1");
        let b = Board::from_fen(&fen).unwrap_or_else(|_| Board::startpos());
        (b, 6 + (rng.next() & 1) as usize)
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
    let hard_cap = (nodes_per_move.saturating_mul(10)).max(50_000);

    println!(
        "Starting Spike self-play datagen: games={games}, threads={threads}, soft_nodes/move={nodes_per_move} (50% Pseudo-DFRC), seed={seed}, out={out_path}"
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
                    if games_done.load(Ordering::Relaxed) >= games {
                        break;
                    }

                    tt.clear();
                    searcher.clear_heuristics();
                    let (mut board, open_plies) = make_starting_board(&mut rng);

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

                    // Opening balance exit check (|eval| <= 350 cp at 4k soft nodes)
                    let exit_res = searcher.search(
                        &mut board,
                        &tt,
                        SearchLimits {
                            soft_nodes: 4_000,
                            max_nodes: 40_000,
                            max_depth: 10,
                            silent: true,
                            ..Default::default()
                        },
                    );
                    if exit_res.best_move == Move::NULL || exit_res.score.abs() > 350 {
                        continue;
                    }

                    let mut samples: Vec<(String, i32)> = Vec::with_capacity(128);
                    let mut win_streak = 0i32;
                    let mut draw_streak = 0i32;
                    let mut finished = false;
                    let mut wdl = 0.5f32;

                    for ply in 0..360 {
                        if board.is_draw(0) {
                            wdl = 0.5;
                            finished = true;
                            break;
                        }

                        let res = searcher.search(
                            &mut board,
                            &tt,
                            SearchLimits {
                                soft_nodes: nodes_per_move,
                                max_nodes: hard_cap,
                                max_depth: 20,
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
                            finished = true;
                            break;
                        }

                        let white_score = if board.side == Color::White {
                            res.score
                        } else {
                            -res.score
                        };

                        // Record quiet, non-check, non-extreme positions (<=2000 cp)
                        if ply >= 2
                            && !board.in_check(board.side)
                            && !res.best_move.is_tactical()
                            && white_score.abs() <= 2000
                            && white_score.abs() < MATE_THRESHOLD - 100
                        {
                            samples.push((board.to_fen(), white_score));
                        }

                        if white_score.abs() >= 1500 {
                            win_streak += 1;
                            if win_streak >= 5 {
                                wdl = if white_score > 0 { 1.0 } else { 0.0 };
                                finished = true;
                                break;
                            }
                        } else {
                            win_streak = 0;
                        }

                        if ply >= 60 && white_score.abs() <= 12 {
                            draw_streak += 1;
                            if draw_streak >= 8 {
                                wdl = 0.5;
                                finished = true;
                                break;
                            }
                        } else {
                            draw_streak = 0;
                        }

                        board.make_move(res.best_move);
                    }

                    if !finished || samples.is_empty() {
                        continue;
                    }

                    let g_idx = games_done.fetch_add(1, Ordering::Relaxed);
                    if g_idx >= games {
                        break;
                    }

                    {
                        let mut guard = writer.lock().unwrap();
                        for (fen, cp) in &samples {
                            let _ = writeln!(guard, "{fen} | {cp} | {wdl:.1}");
                        }
                        if (g_idx + 1) % 25 == 0 {
                            let _ = guard.flush();
                        }
                    }
                    let total =
                        positions_done.fetch_add(samples.len(), Ordering::Relaxed) + samples.len();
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
