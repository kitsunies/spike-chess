use crate::board::Board;
use crate::book;
use crate::eval::{PawnTable, evaluate};
use crate::movegen::{parse_uci_move, perft};
use crate::search::{SearchLimits, Searcher, search_smp};
use crate::tt::TranspositionTable;
use crate::types::Color;
use std::io::{self, BufRead, Write};
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::Instant;

pub const ENGINE_NAME: &str = "Spike";
pub const ENGINE_VERSION: &str = "1.0.0";

const BENCH_FENS: &[&str] = &[
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
    "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
    "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
    "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1",
    "r1bqk2r/pp1nbppp/2p1pn2/3p4/2PP4/2N1PN2/PP2BPPP/R1BQK2R w KQkq - 4 6",
    "r2q1rk1/1b2bppp/p2ppn2/1p6/3NP3/1BN1B3/PPP2PPP/R2Q1RK1 w - - 0 11",
    "6k1/5pp1/4p2p/p2p4/1p1P4/1P2P2P/P4PP1/6K1 w - - 0 1",
];

pub fn run_perft_suite() -> bool {
    let cases: &[(&str, &str, u32, u64)] = &[
        (
            "Startpos D5",
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            5,
            4_865_609,
        ),
        (
            "Kiwipete D4",
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            4,
            4_085_603,
        ),
        (
            "Position 3 D5",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            5,
            674_624,
        ),
        (
            "Position 4 D4",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            4,
            422_333,
        ),
        (
            "Position 5 D4",
            "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
            4,
            2_103_487,
        ),
        (
            "Position 6 D4",
            "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
            4,
            3_894_594,
        ),
    ];

    let mut all_ok = true;
    let total_start = Instant::now();
    let mut total_nodes = 0u64;

    for &(name, fen, depth, expected) in cases {
        let mut board = Board::from_fen(fen).expect("valid perft FEN");
        let t0 = Instant::now();
        let got = perft(&mut board, depth);
        let dt = t0.elapsed().as_secs_f64();
        let ok = got == expected;
        total_nodes += got;
        all_ok &= ok;
        println!(
            "[{}] {:14} depth={} got={:>10} expected={:>10} ({:.2}M nps)",
            if ok { "PASS" } else { "FAIL" },
            name,
            depth,
            got,
            expected,
            (got as f64 / dt.max(1e-6)) / 1e6
        );
    }

    let dt = total_start.elapsed().as_secs_f64();
    println!(
        "Perft Suite: {} | Total nodes: {} | {:.2}s | {:.2}M nps",
        if all_ok { "ALL PASSED" } else { "FAILED" },
        total_nodes,
        dt,
        (total_nodes as f64 / dt.max(1e-6)) / 1e6
    );
    all_ok
}

pub fn run_bench(depth: i32) {
    let tt = TranspositionTable::new_mb(32);
    let mut searcher = Searcher::new(15);
    let mut total_nodes = 0u64;
    let t0 = Instant::now();

    for &fen in BENCH_FENS {
        let mut board = Board::from_fen(fen).expect("valid bench FEN");
        tt.clear();
        searcher.clear_heuristics();
        let res = searcher.search(
            &mut board,
            &tt,
            SearchLimits {
                max_depth: depth,
                silent: true,
                ..Default::default()
            },
        );
        total_nodes += res.nodes;
    }

    let elapsed = t0.elapsed().as_secs_f64();
    let nps = (total_nodes as f64 / elapsed.max(1e-6)) as u64;
    println!("Bench depth {depth}: {total_nodes} nodes in {elapsed:.2}s ({nps} nps)");
}

pub fn uci_loop() {
    let stdin = io::stdin();
    let mut stdout = io::stdout();

    let mut board = Board::startpos();
    let mut move_history_uci: Vec<String> = Vec::new();
    let mut tt = TranspositionTable::new_mb(64);
    let mut contempt = 15i32;
    let mut move_overhead_ms = 25u128;
    let mut own_book = true;
    let mut game_seed = 0u64;
    let mut threads = 1usize;

    let mut searcher = Searcher::new(contempt);
    let mut helpers: Vec<Searcher> = Vec::new();
    let stop_flag = Arc::new(AtomicBool::new(false));
    searcher.set_external_stop(stop_flag.clone());

    for line in stdin.lock().lines() {
        let Ok(line) = line else { break };
        let line = line.trim();
        if line.is_empty() {
            continue;
        }
        let tokens: Vec<&str> = line.split_whitespace().collect();
        match tokens[0] {
            "uci" => {
                println!("id name {ENGINE_NAME} {ENGINE_VERSION}");
                println!("id author Spike Team");
                println!("option name Hash type spin default 64 min 1 max 2048");
                println!("option name Threads type spin default 1 min 1 max 16");
                println!("option name Contempt type spin default 15 min -100 max 100");
                println!("option name Move Overhead type spin default 25 min 0 max 2000");
                println!("option name OwnBook type check default true");
                println!("option name BookFile type string default <empty>");
                #[cfg(feature = "nnue")]
                {
                    println!("option name EvalFile type string default <empty>");
                    println!("option name NnueBlend type spin default 100 min 0 max 100");
                }
                println!("uciok");
                let _ = stdout.flush();
            }
            "isready" => {
                let _ = crate::attacks::tables();
                let _ = crate::zobrist::keys();
                println!("readyok");
                let _ = stdout.flush();
            }
            "ucinewgame" => {
                tt.clear();
                searcher.clear_heuristics();
                for h in &mut helpers {
                    h.clear_heuristics();
                }
                board = Board::startpos();
                move_history_uci.clear();
                game_seed = game_seed.wrapping_add(1);
            }
            "setoption" => {
                if let Some(name_pos) = tokens.iter().position(|&t| t == "name") {
                    let val_pos = tokens.iter().position(|&t| t == "value");
                    let name = match val_pos {
                        Some(vp) => tokens[name_pos + 1..vp].join(" "),
                        None => tokens[name_pos + 1..].join(" "),
                    };
                    let val = val_pos.map(|vp| tokens[vp + 1..].join(" ")).unwrap_or_default();
                    match name.to_ascii_lowercase().as_str() {
                        "hash" => {
                            if let Ok(mb) = val.parse::<usize>() {
                                tt = TranspositionTable::new_mb(mb.clamp(1, 2048));
                            }
                        }
                        "threads" => {
                            if let Ok(t) = val.parse::<usize>() {
                                threads = t.clamp(1, 16);
                            }
                        }
                        "contempt" => {
                            if let Ok(c) = val.parse::<i32>() {
                                contempt = c.clamp(-100, 100);
                                searcher.contempt = contempt;
                            }
                        }
                        "move overhead" => {
                            if let Ok(ms) = val.parse::<u128>() {
                                move_overhead_ms = ms.min(2000);
                            }
                        }
                        "ownbook" => {
                            own_book = val.eq_ignore_ascii_case("true");
                        }
                        "bookfile" => {
                            if !val.is_empty() && val != "<empty>" {
                                match book::load_deep_book_file(&val) {
                                    Ok(n) => println!("info string Loaded {n} deep book entries from {val}"),
                                    Err(e) => println!("info string BookFile load error: {e}"),
                                }
                            }
                        }
                        #[cfg(feature = "nnue")]
                        "evalfile" => {
                            if !val.is_empty() && val != "<empty>" {
                                match crate::nnue::load_from_file(&val) {
                                    Ok(()) => println!("info string Loaded NNUE from {val}"),
                                    Err(e) => println!("info string NNUE load error: {e}"),
                                }
                            }
                        }
                        #[cfg(feature = "nnue")]
                        "nnueblend" => {
                            if let Ok(b) = val.parse::<i32>() {
                                searcher.nnue_blend = b.clamp(0, 100);
                            }
                        }
                        _ => {}
                    }
                }
            }
            "position" => {
                move_history_uci.clear();
                let mut idx = 1;
                if idx < tokens.len() && tokens[idx] == "startpos" {
                    board = Board::startpos();
                    idx += 1;
                } else if idx < tokens.len() && tokens[idx] == "fen" {
                    idx += 1;
                    let mut fen_parts = Vec::new();
                    while idx < tokens.len() && tokens[idx] != "moves" {
                        fen_parts.push(tokens[idx]);
                        idx += 1;
                    }
                    let fen = fen_parts.join(" ");
                    if let Ok(b) = Board::from_fen(&fen) {
                        board = b;
                    }
                }
                if idx < tokens.len() && tokens[idx] == "moves" {
                    idx += 1;
                    while idx < tokens.len() {
                        let mv_str = tokens[idx];
                        if let Some(m) = parse_uci_move(&mut board, mv_str) {
                            board.make_move(m);
                            move_history_uci.push(mv_str.to_string());
                        }
                        idx += 1;
                    }
                }
            }
            "go" => {
                stop_flag.store(false, Ordering::Relaxed);

                if own_book && let Some(bm) = book::probe(&mut board, game_seed) {
                    println!("bestmove {}", bm.to_uci());
                    let _ = stdout.flush();
                    continue;
                }

                let mut limits = SearchLimits::default();
                let mut wtime: Option<u128> = None;
                let mut btime: Option<u128> = None;
                let mut winc: u128 = 0;
                let mut binc: u128 = 0;
                let mut movestogo: Option<u128> = None;
                let mut movetime: Option<u128> = None;

                let mut i = 1;
                while i < tokens.len() {
                    match tokens[i] {
                        "depth" if i + 1 < tokens.len() => {
                            limits.max_depth = tokens[i + 1].parse().unwrap_or(64);
                            i += 1;
                        }
                        "nodes" if i + 1 < tokens.len() => {
                            limits.max_nodes = tokens[i + 1].parse().unwrap_or(u64::MAX);
                            i += 1;
                        }
                        "movetime" if i + 1 < tokens.len() => {
                            movetime = tokens[i + 1].parse().ok();
                            i += 1;
                        }
                        "wtime" if i + 1 < tokens.len() => {
                            wtime = tokens[i + 1].parse().ok();
                            i += 1;
                        }
                        "btime" if i + 1 < tokens.len() => {
                            btime = tokens[i + 1].parse().ok();
                            i += 1;
                        }
                        "winc" if i + 1 < tokens.len() => {
                            winc = tokens[i + 1].parse().unwrap_or(0);
                            i += 1;
                        }
                        "binc" if i + 1 < tokens.len() => {
                            binc = tokens[i + 1].parse().unwrap_or(0);
                            i += 1;
                        }
                        "movestogo" if i + 1 < tokens.len() => {
                            movestogo = tokens[i + 1].parse().ok();
                            i += 1;
                        }
                        "infinite" => {
                            limits.infinite = true;
                        }
                        _ => {}
                    }
                    i += 1;
                }

                if let Some(mt) = movetime {
                    let hard = mt.saturating_sub(move_overhead_ms).max(5);
                    limits.soft_time_ms = hard;
                    limits.hard_time_ms = hard;
                } else if wtime.is_some() || btime.is_some() {
                    let (my_time, my_inc) = match board.side {
                        Color::White => (wtime.unwrap_or(10_000), winc),
                        Color::Black => (btime.unwrap_or(10_000), binc),
                    };
                    let usable = my_time.saturating_sub(move_overhead_ms).max(10);
                    let div = movestogo.unwrap_or(28).clamp(2, 40);
                    let base = usable / div + (my_inc * 3) / 4;
                    let soft = base.min((usable * 60) / 100).max(5);
                    let hard = (base * 3).min((usable * 80) / 100).max(soft);
                    limits.soft_time_ms = soft;
                    limits.hard_time_ms = hard;
                }

                let res = search_smp(
                    &mut searcher,
                    &mut helpers,
                    &mut board,
                    &tt,
                    limits,
                    threads,
                    &stop_flag,
                );
                println!("bestmove {}", res.best_move.to_uci());
                let _ = stdout.flush();
            }
            "stop" => {
                stop_flag.store(true, Ordering::Relaxed);
            }
            "bench" => {
                let d = tokens.get(1).and_then(|s| s.parse().ok()).unwrap_or(10);
                run_bench(d);
            }
            "perft" => {
                let d = tokens.get(1).and_then(|s| s.parse().ok()).unwrap_or(5);
                let t0 = Instant::now();
                let nodes = perft(&mut board, d);
                let dt = t0.elapsed().as_secs_f64();
                println!(
                    "perft({d}) = {nodes} in {dt:.3}s ({:.2}M nps)",
                    (nodes as f64 / dt.max(1e-6)) / 1e6
                );
            }
            "perft-suite" => {
                run_perft_suite();
            }
            "eval" => {
                let mut pt = PawnTable::new();
                println!("static eval: {} cp", evaluate(&board, &mut pt));
            }
            "d" => {
                print!("{}", board.display());
            }
            "quit" => break,
            _ => {}
        }
    }
}
