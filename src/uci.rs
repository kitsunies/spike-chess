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
use std::time::{Instant, SystemTime, UNIX_EPOCH};

pub const ENGINE_NAME: &str = "Spike";
pub const ENGINE_VERSION: &str = "1.1.0";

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

struct EngineState {
    searcher: Searcher,
    helpers: Vec<Searcher>,
    tt: Arc<TranspositionTable>,
}

fn boards_match_position(a: &Board, b: &Board) -> bool {
    a.pieces == b.pieces && a.colors == b.colors && a.side == b.side && a.castling == b.castling
}

fn try_link_fen_from(origin: &Board, target: &Board) -> Option<Board> {
    if boards_match_position(origin, target) {
        let mut linked = origin.clone();
        linked.halfmove = target.halfmove;
        linked.fullmove = target.fullmove;
        return Some(linked);
    }
    let mut base = origin.clone();
    let mut list = crate::types::MoveList::new();
    crate::movegen::generate_all(&base, &mut list);
    for &m in list.as_slice() {
        if base.make_move(m) {
            if boards_match_position(&base, target) {
                let mut linked = base.clone();
                linked.halfmove = target.halfmove;
                linked.fullmove = target.fullmove;
                return Some(linked);
            }
            base.unmake_move(m);
        }
    }
    None
}

fn parse_nonneg_ms(tok: &str) -> Option<u128> {
    tok.parse::<i64>().ok().map(|v| v.max(0) as u128)
}

fn finish_search(
    active: &mut Option<std::thread::JoinHandle<(EngineState, Option<Board>)>>,
    engine: &mut Option<EngineState>,
    last_after_ours: &mut Option<Board>,
    stop_flag: &Arc<AtomicBool>,
    ponder_flag: &Arc<AtomicBool>,
    send_stop: bool,
) {
    if let Some(handle) = active.take() {
        if send_stop {
            ponder_flag.store(false, Ordering::Release);
            stop_flag.store(true, Ordering::Release);
        }
        if let Ok((st, after_board)) = handle.join() {
            *engine = Some(st);
            if after_board.is_some() {
                *last_after_ours = after_board;
            }
        }
        ponder_flag.store(false, Ordering::Release);
        stop_flag.store(false, Ordering::Release);
    }
}

pub fn uci_loop() {
    let stdin = io::stdin();
    let mut stdout = io::stdout();

    let mut board = Board::startpos();
    let mut board_valid = true;
    let mut last_after_ours: Option<Board> = None;
    let mut move_history_uci: Vec<String> = Vec::new();
    let mut contempt = 15i32;
    let mut move_overhead_ms = 25u128;
    let mut own_book = true;
    let mut game_seed = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_nanos() as u64)
        .unwrap_or(1);
    let mut threads = 1usize;

    let stop_flag = Arc::new(AtomicBool::new(false));
    let ponder_flag = Arc::new(AtomicBool::new(false));
    let mut initial_searcher = Searcher::new(contempt);
    initial_searcher.set_external_stop(stop_flag.clone());
    let mut engine: Option<EngineState> = Some(EngineState {
        searcher: initial_searcher,
        helpers: Vec::new(),
        tt: Arc::new(TranspositionTable::new_mb(64)),
    });
    let mut active_search: Option<std::thread::JoinHandle<(EngineState, Option<Board>)>> = None;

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
                #[cfg(feature = "nnue")]
                {
                    if let Some(net) = crate::nnue::get_network() {
                        println!(
                            "info string NNUE active (SPK{} kb={} H={} buckets={})",
                            if net.is_pairwise { 3 } else { 2 },
                            net.king_buckets,
                            crate::nnue::HIDDEN_SIZE,
                            crate::nnue::OUTPUT_BUCKETS
                        );
                    } else {
                        println!("info string NNUE feature enabled (no network loaded yet)");
                    }
                }
                #[cfg(not(feature = "nnue"))]
                {
                    println!("info string Eval mode: classical (no NNUE)");
                }
                println!("info string Book entries: {}", book::deep_book_len());
                println!("option name Hash type spin default 64 min 1 max 2048");
                println!("option name Threads type spin default 1 min 1 max 64");
                println!("option name Contempt type spin default 15 min -100 max 100");
                println!("option name Move Overhead type spin default 25 min 0 max 2000");
                println!("option name OwnBook type check default true");
                println!("option name Ponder type check default true");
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
                book::warmup();
                #[cfg(feature = "nnue")]
                {
                    let _ = crate::nnue::get_network();
                }
                println!("readyok");
                let _ = stdout.flush();
            }
            "stop" => {
                ponder_flag.store(false, Ordering::Release);
                stop_flag.store(true, Ordering::Release);
            }
            "ponderhit" => {
                ponder_flag.store(false, Ordering::Release);
            }
            "ucinewgame" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                if let Some(st) = engine.as_mut() {
                    st.tt.clear();
                    st.searcher.clear_heuristics();
                    for h in &mut st.helpers {
                        h.clear_heuristics();
                    }
                }
                board = Board::startpos();
                board_valid = true;
                last_after_ours = None;
                move_history_uci.clear();
                game_seed = game_seed.wrapping_add(1);
            }
            "setoption" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                if let Some(name_pos) = tokens.iter().position(|&t| t == "name") {
                    let val_pos = tokens.iter().position(|&t| t == "value");
                    let name = match val_pos {
                        Some(vp) => tokens[name_pos + 1..vp].join(" "),
                        None => tokens[name_pos + 1..].join(" "),
                    };
                    let val = val_pos.map(|vp| tokens[vp + 1..].join(" ")).unwrap_or_default();
                    match name.to_ascii_lowercase().as_str() {
                        "hash" => {
                            if let Ok(mb) = val.parse::<usize>()
                                && let Some(st) = engine.as_mut()
                            {
                                st.tt = Arc::new(TranspositionTable::new_mb(mb.clamp(1, 2048)));
                            }
                        }
                        "threads" => {
                            if let Ok(t) = val.parse::<usize>() {
                                threads = t.clamp(1, 64);
                            }
                        }
                        "contempt" => {
                            if let Ok(c) = val.parse::<i32>() {
                                contempt = c.clamp(-100, 100);
                                if let Some(st) = engine.as_mut() {
                                    st.searcher.contempt = contempt;
                                }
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
                            if let Ok(b) = val.parse::<i32>()
                                && let Some(st) = engine.as_mut()
                            {
                                st.searcher.nnue_blend = b.clamp(0, 100);
                            }
                        }
                        _ => {}
                    }
                }
            }
            "position" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                move_history_uci.clear();
                let mut idx = 1;
                let mut parsed_ok = false;
                let mut is_bare_fen = false;
                let mut parsed_board = Board::startpos();

                if idx < tokens.len() && tokens[idx] == "startpos" {
                    parsed_board = Board::startpos();
                    parsed_ok = true;
                    idx += 1;
                } else if idx < tokens.len() && tokens[idx] == "fen" {
                    idx += 1;
                    let mut fen_parts = Vec::new();
                    while idx < tokens.len() && tokens[idx] != "moves" {
                        fen_parts.push(tokens[idx]);
                        idx += 1;
                    }
                    let fen = fen_parts.join(" ");
                    match Board::from_fen(&fen) {
                        Ok(b) => {
                            parsed_board = b;
                            parsed_ok = true;
                            is_bare_fen = idx >= tokens.len() || tokens[idx] != "moves";
                        }
                        Err(e) => {
                            println!("info string error invalid FEN: {e}");
                            let _ = stdout.flush();
                        }
                    }
                } else {
                    println!("info string error malformed position command");
                    let _ = stdout.flush();
                }

                // Link FEN-only updates to prior game history for 3-fold and book hash continuity (B2).
                if parsed_ok && is_bare_fen {
                    if let Some(ref prev) = last_after_ours
                        && let Some(linked) = try_link_fen_from(prev, &parsed_board)
                    {
                        parsed_board = linked;
                    } else {
                        let sp = Board::startpos();
                        if let Some(linked) = try_link_fen_from(&sp, &parsed_board) {
                            parsed_board = linked;
                        }
                    }
                }

                if parsed_ok && idx < tokens.len() && tokens[idx] == "moves" {
                    idx += 1;
                    while idx < tokens.len() {
                        let mv_str = tokens[idx];
                        if let Some(m) = parse_uci_move(&mut parsed_board, mv_str)
                            && parsed_board.make_move(m)
                        {
                            move_history_uci.push(mv_str.to_string());
                        } else {
                            println!("info string error illegal move in position: {mv_str}");
                            let _ = stdout.flush();
                            parsed_ok = false;
                            break;
                        }
                        idx += 1;
                    }
                }

                board_valid = parsed_ok;
                if parsed_ok {
                    board = parsed_board;
                }
            }
            "go" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                if !board_valid {
                    println!("info string error refusing go on invalid position");
                    println!("bestmove 0000");
                    let _ = stdout.flush();
                    continue;
                }

                stop_flag.store(false, Ordering::Relaxed);
                ponder_flag.store(false, Ordering::Relaxed);

                let mut limits = SearchLimits::default();
                let mut wtime: Option<u128> = None;
                let mut btime: Option<u128> = None;
                let mut winc: u128 = 0;
                let mut binc: u128 = 0;
                let mut movestogo: Option<u128> = None;
                let mut movetime: Option<u128> = None;
                let mut is_ponder = false;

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
                            movetime = parse_nonneg_ms(tokens[i + 1]);
                            i += 1;
                        }
                        "wtime" if i + 1 < tokens.len() => {
                            wtime = parse_nonneg_ms(tokens[i + 1]);
                            i += 1;
                        }
                        "btime" if i + 1 < tokens.len() => {
                            btime = parse_nonneg_ms(tokens[i + 1]);
                            i += 1;
                        }
                        "winc" if i + 1 < tokens.len() => {
                            winc = parse_nonneg_ms(tokens[i + 1]).unwrap_or(0);
                            i += 1;
                        }
                        "binc" if i + 1 < tokens.len() => {
                            binc = parse_nonneg_ms(tokens[i + 1]).unwrap_or(0);
                            i += 1;
                        }
                        "movestogo" if i + 1 < tokens.len() => {
                            movestogo = tokens[i + 1].parse().ok();
                            i += 1;
                        }
                        "infinite" => {
                            limits.infinite = true;
                        }
                        "ponder" => {
                            is_ponder = true;
                        }
                        _ => {}
                    }
                    i += 1;
                }

                if own_book && !limits.infinite && !is_ponder && let Some(bm) = book::probe(&mut board, game_seed) {
                    let mut after = board.clone();
                    if after.make_move(bm) {
                        last_after_ours = Some(after);
                    }
                    println!("bestmove {}", bm.to_uci());
                    let _ = stdout.flush();
                    continue;
                }

                if let Some(mt) = movetime {
                    let hard = mt.saturating_sub(move_overhead_ms).max(5);
                    limits.soft_time_ms = hard;
                    limits.hard_time_ms = hard;
                    limits.fixed_time = true;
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

                if is_ponder {
                    ponder_flag.store(true, Ordering::Release);
                    limits.ponder_flag = Some(ponder_flag.clone());
                }

                let mut st = engine.take().expect("engine state available");
                let mut search_board = board.clone();
                let sf = stop_flag.clone();
                let n_threads = threads;
                active_search = Some(std::thread::spawn(move || {
                    let res = search_smp(
                        &mut st.searcher,
                        &mut st.helpers,
                        &mut search_board,
                        &st.tt,
                        limits,
                        n_threads,
                        &sf,
                    );
                    let mut after_board = None;
                    if !res.best_move.is_null() {
                        let mut after = search_board.clone();
                        if after.make_move(res.best_move) {
                            after_board = Some(after);
                        }
                    }
                    let mut out = io::stdout();
                    if !res.ponder_move.is_null() {
                        let _ = writeln!(
                            out,
                            "bestmove {} ponder {}",
                            res.best_move.to_uci(),
                            res.ponder_move.to_uci()
                        );
                    } else {
                        let _ = writeln!(out, "bestmove {}", res.best_move.to_uci());
                    }
                    let _ = out.flush();
                    (st, after_board)
                }));
            }
            "bench" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                let d = tokens.get(1).and_then(|s| s.parse().ok()).unwrap_or(10);
                run_bench(d);
            }
            "perft" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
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
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                run_perft_suite();
            }
            "eval" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                let mut pt = PawnTable::new();
                println!("static eval: {} cp", evaluate(&board, &mut pt));
            }
            "d" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                print!("{}", board.display());
            }
            "quit" => {
                finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, true);
                break;
            }
            _ => {}
        }
    }
    finish_search(&mut active_search, &mut engine, &mut last_after_ours, &stop_flag, &ponder_flag, false);
}
