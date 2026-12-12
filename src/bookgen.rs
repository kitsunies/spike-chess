//! Multi-threaded self-computed Deep Fortress Opening Tree Builder (`SPKB` format).
//!
//! Uses Spike's own NNUE + shared Transposition Table to pre-compute thousands of
//! deep Queen's Gambit (White) and Caro-Kann / Slav (Black) positions and opponent
//! deviations into a compact sorted binary table (12 bytes/entry, ~15ns binary search).
//! Zero external engine data — 100% self-computed by Spike.

use crate::board::Board;
use crate::book::{
    DeepBookEntry, SPKB_HEADER_BYTES, SPKB_MAGIC, curated_lines, curated_moves_for_hash,
    parse_spkb,
};
use crate::movegen::{generate_all, parse_uci_move};
use crate::search::{SearchLimits, Searcher};
use crate::tt::TranspositionTable;
use crate::types::{Color, Move, MoveList};
use std::collections::{HashMap, HashSet};
use std::fs::File;
use std::io::{BufWriter, Write};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::Mutex;
use std::time::Instant;

fn opponent_branch_width(ply: usize) -> usize {
    if ply <= 5 {
        5
    } else if ply <= 9 {
        3
    } else if ply <= 13 {
        2
    } else {
        1
    }
}

fn collect_curated_opponent_moves(our_side: Color) -> HashMap<u64, Vec<Move>> {
    let (w_lines, b_lines) = curated_lines();
    let lines = if our_side == Color::White { w_lines } else { b_lines };
    let mut map: HashMap<u64, Vec<Move>> = HashMap::new();
    for &(_, line) in lines {
        let mut b = Board::startpos();
        for &mv_str in line {
            let Some(m) = parse_uci_move(&mut b, mv_str) else {
                break;
            };
            if b.side != our_side {
                let v = map.entry(b.hash).or_default();
                if !v.contains(&m) {
                    v.push(m);
                }
            }
            b.make_move(m);
        }
    }
    map
}

fn seed_frontier(our_side: Color) -> Vec<(Board, usize)> {
    let mut out = Vec::new();
    if our_side == Color::White {
        out.push((Board::startpos(), 0));
    } else {
        // Seed Black against every common & sideline White first move
        let first_moves = [
            "e2e4", "d2d4", "c2c4", "g1f3", "g2g3", "b2b3", "f2f4", "b1c3", "e2e3", "d2d3",
        ];
        for mv in first_moves {
            let mut b = Board::startpos();
            if let Some(m) = parse_uci_move(&mut b, mv) {
                b.make_move(m);
                out.push((b, 1));
            }
        }
    }
    out
}

pub fn write_spkb(path: &str, entries: &mut Vec<DeepBookEntry>) -> Result<(), String> {
    entries.sort_unstable_by_key(|e| e.hash);
    entries.dedup_by_key(|e| e.hash);

    if let Some(parent) = std::path::Path::new(path).parent()
        && !parent.as_os_str().is_empty()
    {
        std::fs::create_dir_all(parent).map_err(|e| format!("mkdir failed: {e}"))?;
    }

    let file = File::create(path).map_err(|e| format!("create {path} failed: {e}"))?;
    let mut w = BufWriter::new(file);

    let mut hdr = [0u8; SPKB_HEADER_BYTES];
    hdr[0..4].copy_from_slice(SPKB_MAGIC);
    hdr[4..6].copy_from_slice(&1u16.to_le_bytes()); // version 1
    hdr[6..8].copy_from_slice(&0u16.to_le_bytes()); // flags
    hdr[8..12].copy_from_slice(&(entries.len() as u32).to_le_bytes());
    w.write_all(&hdr).map_err(|e| format!("write header failed: {e}"))?;

    for e in entries.iter() {
        w.write_all(&e.hash.to_le_bytes()).map_err(|e| format!("write failed: {e}"))?;
        w.write_all(&e.mv.0.to_le_bytes()).map_err(|e| format!("write failed: {e}"))?;
        w.write_all(&e.score_cp.to_le_bytes()).map_err(|e| format!("write failed: {e}"))?;
    }
    w.flush().map_err(|e| format!("flush failed: {e}"))?;
    Ok(())
}

fn expand_side(
    our_side: Color,
    tt: &TranspositionTable,
    threads: usize,
    our_nodes: u64,
    opp_nodes: u64,
    max_ply: usize,
    max_entries: usize,
    max_frontier_per_ply: usize,
) -> Vec<DeepBookEntry> {
    let t0 = Instant::now();
    let label = if our_side == Color::White { "WHITE (Queen's Gambit)" } else { "BLACK (Caro-Kann + Slav)" };
    println!("=== Building Deep Fortress Tree for {label} (max_ply={max_ply}, our_nodes={our_nodes}, opp_nodes={opp_nodes}, max_entries={max_entries}) ===");

    let curated_opp = collect_curated_opponent_moves(our_side);
    let mut results: HashMap<u64, DeepBookEntry> = HashMap::with_capacity(max_entries);
    let mut visited_our: HashSet<u64> = HashSet::with_capacity(max_entries * 2);
    let mut visited_opp: HashSet<u64> = HashSet::with_capacity(max_entries * 2);

    let mut frontier: Vec<(Board, usize)> = seed_frontier(our_side);

    for ply in 0..=max_ply {
        if results.len() >= max_entries || frontier.is_empty() {
            break;
        }
        // Split current ply items from deeper items (if any)
        let mut cur_layer: Vec<Board> = Vec::new();
        let mut next_frontier: Vec<(Board, usize)> = Vec::new();
        for (b, p) in frontier {
            if p == ply {
                cur_layer.push(b);
            } else {
                next_frontier.push((b, p));
            }
        }
        if cur_layer.is_empty() {
            frontier = next_frontier;
            continue;
        }

        // Deduplicate cur_layer by hash
        let is_our_turn = cur_layer[0].side == our_side;
        let seen_set = if is_our_turn { &mut visited_our } else { &mut visited_opp };
        let mut deduped: Vec<Board> = Vec::with_capacity(cur_layer.len());
        for b in cur_layer {
            if seen_set.insert(b.hash) {
                deduped.push(b);
            }
        }
        if deduped.len() > max_frontier_per_ply {
            deduped.truncate(max_frontier_per_ply);
        }
        if deduped.is_empty() {
            frontier = next_frontier;
            continue;
        }

        let ply_t0 = Instant::now();
        let remaining_budget = max_entries.saturating_sub(results.len());
        let cursor = AtomicUsize::new(0);
        let budget_used = AtomicUsize::new(0);
        let new_entries: Mutex<Vec<DeepBookEntry>> = Mutex::new(Vec::new());
        let children: Mutex<Vec<(Board, usize)>> = Mutex::new(Vec::new());

        let work = &deduped;
        let cur_opp_ref = &curated_opp;
        let branch_k = opponent_branch_width(ply);

        std::thread::scope(|scope| {
            for tid in 0..threads.max(1) {
                let cursor_ref = &cursor;
                let budget_ref = &budget_used;
                let entries_ref = &new_entries;
                let children_ref = &children;
                scope.spawn(move || {
                    let mut searcher = Searcher::new(15);
                    searcher.thread_id = tid;
                    let mut local_entries = Vec::new();
                    let mut local_children = Vec::new();

                    loop {
                        let idx = cursor_ref.fetch_add(1, Ordering::Relaxed);
                        if idx >= work.len() {
                            break;
                        }
                        let mut b = work[idx].clone();

                        if is_our_turn {
                            // 1. If anchored in our Stockfish-verified curated book, follow curated moves!
                            let curated = curated_moves_for_hash(b.hash);
                            if !curated.is_empty() {
                                for mv_str in curated {
                                    if let Some(m) = parse_uci_move(&mut b, mv_str) {
                                        let mut nb = b.clone();
                                        if nb.make_move(m) {
                                            local_children.push((nb, ply + 1));
                                        }
                                    }
                                }
                                continue;
                            }

                            // 2. Deviation or deeper than curated lines -> deep self-computed search!
                            if budget_ref.fetch_add(1, Ordering::Relaxed) >= remaining_budget {
                                continue;
                            }
                            let res = searcher.search(
                                &mut b,
                                tt,
                                SearchLimits {
                                    max_nodes: our_nodes,
                                    max_depth: 32,
                                    silent: true,
                                    ..Default::default()
                                },
                            );
                            if !res.best_move.is_null() {
                                local_entries.push(DeepBookEntry {
                                    hash: b.hash,
                                    mv: res.best_move,
                                    score_cp: res.score.clamp(-30000, 30000) as i16,
                                });
                                if ply < max_ply {
                                    let mut nb = b.clone();
                                    if nb.make_move(res.best_move) {
                                        local_children.push((nb, ply + 1));
                                    }
                                }
                            }
                        } else {
                            // Opponent's turn: collect curated replies + top K plausible replies
                            let mut picked: Vec<Move> = Vec::new();
                            if let Some(cmoves) = cur_opp_ref.get(&b.hash) {
                                for &m in cmoves {
                                    if !picked.contains(&m) {
                                        picked.push(m);
                                    }
                                }
                            }

                            if picked.len() < branch_k {
                                let mut raw = MoveList::new();
                                generate_all(&b, &mut raw);
                                let mut scored: Vec<(i32, Move)> = Vec::with_capacity(raw.len);
                                for &m in raw.as_slice() {
                                    let mut nb = b.clone();
                                    if !nb.make_move(m) {
                                        continue;
                                    }
                                    let r = searcher.search(
                                        &mut nb,
                                        tt,
                                        SearchLimits {
                                            max_nodes: opp_nodes,
                                            max_depth: 16,
                                            silent: true,
                                            ..Default::default()
                                        },
                                    );
                                    // Opponent wants to maximize (-our_score)
                                    scored.push((-r.score, m));
                                }
                                scored.sort_unstable_by(|a, b| b.0.cmp(&a.0));
                                if let Some(&(best_opp_score, _)) = scored.first() {
                                    for (sc, m) in scored {
                                        if picked.len() >= branch_k {
                                            break;
                                        }
                                        // Only expand plausible opponent moves within 110cp of best (always at least 1)
                                        if !picked.is_empty() && sc < best_opp_score - 110 {
                                            break;
                                        }
                                        if !picked.contains(&m) {
                                            picked.push(m);
                                        }
                                    }
                                }
                            }

                            for m in picked {
                                let mut nb = b.clone();
                                if nb.make_move(m) {
                                    local_children.push((nb, ply + 1));
                                }
                            }
                        }
                    }

                    if !local_entries.is_empty() {
                        entries_ref.lock().unwrap().extend(local_entries);
                    }
                    if !local_children.is_empty() {
                        children_ref.lock().unwrap().extend(local_children);
                    }
                });
            }
        });

        let added = new_entries.into_inner().unwrap();
        let added_n = added.len();
        for e in added {
            if results.len() < max_entries {
                results.insert(e.hash, e);
            }
        }
        next_frontier.extend(children.into_inner().unwrap());
        frontier = next_frontier;

        println!(
            "  ply {:2} ({:3}) | processed={:4} | cached_added={:4} | total_cached={:5} | next_frontier={:5} | {:.1}s",
            ply,
            if is_our_turn { "OUR" } else { "OPP" },
            deduped.len(),
            added_n,
            results.len(),
            frontier.len(),
            ply_t0.elapsed().as_secs_f64()
        );
    }

    println!(
        "Finished {label}: {} cached deep positions in {:.1}s",
        results.len(),
        t0.elapsed().as_secs_f64()
    );
    results.into_values().collect()
}

pub fn run_build_book(
    side: &str,
    out_path: &str,
    threads: usize,
    our_nodes: u64,
    opp_nodes: u64,
    max_ply: usize,
    max_entries: usize,
    hash_mb: usize,
) {
    let tt = TranspositionTable::new_mb(hash_mb.clamp(32, 2048));
    let mut all: Vec<DeepBookEntry> = Vec::new();
    let max_per_ply = (max_entries / 2).max(200);

    match side {
        "white" => {
            all.extend(expand_side(
                Color::White,
                &tt,
                threads,
                our_nodes,
                opp_nodes,
                max_ply,
                max_entries,
                max_per_ply,
            ));
        }
        "black" => {
            all.extend(expand_side(
                Color::Black,
                &tt,
                threads,
                our_nodes,
                opp_nodes,
                max_ply,
                max_entries,
                max_per_ply,
            ));
        }
        _ => {
            let half = max_entries / 2;
            all.extend(expand_side(
                Color::White,
                &tt,
                threads,
                our_nodes,
                opp_nodes,
                max_ply,
                half,
                max_per_ply,
            ));
            all.extend(expand_side(
                Color::Black,
                &tt,
                threads,
                our_nodes,
                opp_nodes,
                max_ply,
                max_entries - half,
                max_per_ply,
            ));
        }
    }

    write_spkb(out_path, &mut all).expect("failed to write SPKB book");
    let bytes = std::fs::metadata(out_path).map(|m| m.len()).unwrap_or(0);
    println!(
        "Wrote {} deep fortress entries ({:.1} KiB) -> {out_path}",
        all.len(),
        bytes as f64 / 1024.0
    );
}

pub fn run_merge_book(inputs: &[String], out_path: &str) {
    let mut merged: HashMap<u64, DeepBookEntry> = HashMap::new();
    for p in inputs {
        let bytes = std::fs::read(p).unwrap_or_else(|e| panic!("failed to read {p}: {e}"));
        let entries = parse_spkb(&bytes).unwrap_or_else(|e| panic!("invalid SPKB {p}: {e}"));
        println!("Loaded {} entries from {p}", entries.len());
        for e in entries {
            merged.entry(e.hash).or_insert(e);
        }
    }
    let mut all: Vec<DeepBookEntry> = merged.into_values().collect();
    write_spkb(out_path, &mut all).expect("failed to write merged SPKB");
    let bytes = std::fs::metadata(out_path).map(|m| m.len()).unwrap_or(0);
    println!(
        "Merged {} unique deep fortress entries ({:.1} KiB) -> {out_path}",
        all.len(),
        bytes as f64 / 1024.0
    );
}
