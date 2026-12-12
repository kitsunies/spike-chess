//! Multi-threaded self-computed Deep Fortress Opening Tree Builder (`SPKB` format).
//!
//! Uses Spike's own NNUE + shared Transposition Table with:
//! 1. Single-pass fast opponent move ranking (1-ply + quiesce shallow pre-filter -> top 6 full eval).
//! 2. Lincke Dropout Expansion (DOE) min-heap priority queue (`cost = 18 * ply + cum_opp_drop_cp`),
//!    expanding critical mainlines deep to `max_ply` (24–28) while sidelines naturally stop early.
//! 3. Bottom-up pessimistic minimax back-propagation over the expanded DAG before writing `SPKB`,
//!    rescuing tactical traps and anchoring curated moves within 25 cp of best backed-up value.
//!
//! Output format is 100% compatible `SPKB` v1 (12 bytes/entry, ~15ns binary search).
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
use std::cmp::{Ordering as CmpOrdering, Reverse};
use std::collections::{BinaryHeap, HashMap, HashSet};
use std::fs::File;
use std::io::{BufWriter, Write};
use std::sync::Mutex;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::time::Instant;

/// DOE per-ply depth penalty in centipawns (Lincke Dropout Expansion).
const DOE_PLY_WEIGHT: i32 = 18;
/// Multiplier on opponent centipawn drop so 80cp sidelines stop around ply 8–10 while
/// 0-drop mainlines reach ply 24–28 (effective depth weight = 18 / 3 = 6 cp/ply).
const DOE_DROP_SCALE: i32 = 3;
/// Modest per-rank penalty for non-primary opponent replies (rank > 0) so near-equal
/// branching doesn't degenerate into shallow BFS at noisy low-node opponent evaluations.
const DOE_OPP_RANK_PENALTY: i32 = 25;
/// Number of top non-curated opponent candidate moves kept from shallow pre-filter for full scoring.
const OPP_PREFILTER_TOP_K: usize = 6;
/// Maximum centipawn drop from best opponent reply to still consider an opponent move plausible.
const OPP_PLAUSIBLE_DROP_CP: i32 = 110;
/// Curated moves remain anchored during minimax back-propagation if within this margin of best.
const CURATED_ANCHOR_MARGIN_CP: i32 = 25;
/// Maximum fixed-point relaxation passes for bottom-up minimax back-propagation.
const MINIMAX_MAX_PASSES: usize = 6;

fn opponent_branch_width(ply: usize) -> usize {
    if ply <= 5 {
        5
    } else if ply <= 9 {
        3
    } else if ply <= 15 {
        2
    } else {
        1
    }
}

#[inline]
fn doe_cost(ply: usize, cum_drop_cp: i32) -> i32 {
    DOE_PLY_WEIGHT.saturating_mul(ply as i32).saturating_add(cum_drop_cp.max(0))
}

#[derive(Clone)]
struct FrontierNode {
    cost: i32,
    cum_drop: i32,
    ply: usize,
    seq: u64,
    board: Board,
}

impl FrontierNode {
    #[inline]
    fn new(board: Board, ply: usize, cum_drop: i32, seq: u64) -> Self {
        let drop = cum_drop.max(0);
        FrontierNode {
            cost: doe_cost(ply, drop),
            cum_drop: drop,
            ply,
            seq,
            board,
        }
    }
}

impl PartialEq for FrontierNode {
    fn eq(&self, other: &Self) -> bool {
        self.cost == other.cost
            && self.cum_drop == other.cum_drop
            && self.ply == other.ply
            && self.seq == other.seq
    }
}

impl Eq for FrontierNode {}

impl PartialOrd for FrontierNode {
    fn partial_cmp(&self, other: &Self) -> Option<CmpOrdering> {
        Some(self.cmp(other))
    }
}

impl Ord for FrontierNode {
    fn cmp(&self, other: &Self) -> CmpOrdering {
        self.cost
            .cmp(&other.cost)
            .then_with(|| self.cum_drop.cmp(&other.cum_drop))
            .then_with(|| self.ply.cmp(&other.ply))
            .then_with(|| self.seq.cmp(&other.seq))
    }
}

#[derive(Clone, Debug)]
struct DagEdge {
    mv: Move,
    child_hash: u64,
    /// Direct search score from OUR side's perspective (cp), if evaluated during expansion.
    raw_score_cp: Option<i32>,
    /// True if `mv` is a Stockfish-verified curated anchor move for this position.
    is_curated: bool,
}

#[derive(Clone, Debug)]
struct DagNode {
    ply: usize,
    is_our_turn: bool,
    edges: Vec<DagEdge>,
}

struct ChildPush {
    board: Board,
    ply: usize,
    cum_drop: i32,
}

struct MinimaxStats {
    passes: usize,
    move_corrections: usize,
    score_updates: usize,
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

fn seed_frontier(our_side: Color) -> Vec<(Board, usize, i32)> {
    let mut out = Vec::new();
    if our_side == Color::White {
        out.push((Board::startpos(), 0, 0));
    } else {
        // Seed Black against every common & sideline White first move.
        // Big Four mainlines start at drop=0; rarer sidelines get a small prior drop so
        // Caro-Kann / Slav mainlines punch deep first while sidelines remain covered.
        let first_moves: [(&str, i32); 10] = [
            ("e2e4", 0),
            ("d2d4", 0),
            ("c2c4", 0),
            ("g1f3", 0),
            ("g2g3", 15),
            ("b2b3", 25),
            ("b1c3", 25),
            ("e2e3", 30),
            ("d2d3", 35),
            ("f2f4", 40),
        ];
        for (mv, init_drop) in first_moves {
            let mut b = Board::startpos();
            if let Some(m) = parse_uci_move(&mut b, mv) {
                b.make_move(m);
                out.push((b, 1, init_drop));
            }
        }
    }
    out
}

/// Evaluate the resulting position `nb` from the perspective of the side that JUST moved.
#[inline]
fn eval_child_for_mover(
    searcher: &mut Searcher,
    nb: &mut Board,
    tt: &TranspositionTable,
    max_nodes: u64,
    max_depth: i32,
) -> i32 {
    let r = searcher.search(
        nb,
        tt,
        SearchLimits {
            max_nodes,
            max_depth,
            silent: true,
            ..Default::default()
        },
    );
    if r.best_move.is_null() {
        if nb.in_check(nb.side) {
            return 30_000;
        }
        return 0;
    }
    (-r.score).clamp(-30_000, 30_000)
}

/// Pick the strongest runner-up candidate move for OUR side using the TT warmed by the main search.
fn pick_tt_runner_up(b: &Board, best_move: Move, tt: &TranspositionTable) -> Option<(Move, Board)> {
    let mut raw = MoveList::new();
    generate_all(b, &mut raw);

    let mut best_cand: Option<(i32, u8, Move, Board)> = None;
    let mut max_depth_seen = 0u8;
    let mut candidates: Vec<(i32, u8, Move, Board)> = Vec::new();

    for &m in raw.as_slice() {
        if m == best_move {
            continue;
        }
        let mut nb = b.clone();
        if !nb.make_move(m) {
            continue;
        }
        if let Some(entry) = tt.probe(nb.hash) {
            let est_our_score = -(entry.score as i32);
            if entry.depth > max_depth_seen {
                max_depth_seen = entry.depth;
            }
            candidates.push((est_our_score, entry.depth, m, nb));
        }
    }

    let min_pref_depth = max_depth_seen.saturating_sub(3);
    for (score, depth, m, nb) in candidates {
        let key_score = if depth >= min_pref_depth { score } else { score - 60 };
        let replace = match best_cand {
            None => true,
            Some((bs, bd, _, _)) => key_score > bs || (key_score == bs && depth > bd),
        };
        if replace {
            best_cand = Some((key_score, depth, m, nb));
        }
    }

    best_cand.map(|(_, _, m, nb)| (m, nb))
}

/// Bottom-up pessimistic minimax back-propagation over the expanded DAG.
///
/// Runs up to `MINIMAX_MAX_PASSES` fixed-point relaxation passes in descending `ply` order:
/// - On OUR turn: selects the move maximizing the child's backed-up score (keeping curated moves
///   anchored if within `CURATED_ANCHOR_MARGIN_CP` of the best backed-up move, otherwise rescuing).
/// - On OPPONENT turn: node value is `min` over expanded opponent replies (pessimistic from our POV).
/// Updates `results` (`DeepBookEntry.mv` and `score_cp`) in place.
fn run_minimax_backprop(
    dag: &HashMap<u64, DagNode>,
    results: &mut HashMap<u64, DeepBookEntry>,
) -> MinimaxStats {
    let mut node_val: HashMap<u64, i32> = HashMap::with_capacity(dag.len() + results.len());

    // Initialize leaf/raw values from computed DeepBookEntry scores and DAG raw edge scores.
    for (&h, e) in results.iter() {
        node_val.insert(h, e.score_cp as i32);
    }
    for (&h, node) in dag.iter() {
        if node_val.contains_key(&h) {
            continue;
        }
        let mut init: Option<i32> = None;
        for edge in &node.edges {
            if let Some(raw) = edge.raw_score_cp {
                init = Some(match init {
                    None => raw,
                    Some(cur) => {
                        if node.is_our_turn {
                            cur.max(raw)
                        } else {
                            cur.min(raw)
                        }
                    }
                });
            }
        }
        if let Some(v) = init {
            node_val.insert(h, v);
        }
    }

    // Order DAG nodes bottom-up (descending ply) so a tree converges in 1 pass and
    // transposition cycles/back-edges relax cleanly within 4–6 passes.
    let mut order: Vec<(usize, u64)> = dag.iter().map(|(&h, n)| (n.ply, h)).collect();
    order.sort_unstable_by(|a, b| b.0.cmp(&a.0).then_with(|| a.1.cmp(&b.1)));

    let mut passes = 0usize;
    for _ in 0..MINIMAX_MAX_PASSES {
        passes += 1;
        let mut changed = false;

        for &(_, h) in &order {
            let node = &dag[&h];
            if node.is_our_turn {
                let mut best_overall: Option<i32> = None;
                let mut best_curated: Option<i32> = None;

                for edge in &node.edges {
                    if edge.child_hash == h {
                        continue;
                    }
                    let Some(val) = node_val.get(&edge.child_hash).copied().or(edge.raw_score_cp)
                    else {
                        continue;
                    };
                    best_overall = Some(best_overall.map_or(val, |b| b.max(val)));
                    if edge.is_curated {
                        best_curated = Some(best_curated.map_or(val, |b| b.max(val)));
                    }
                }

                let chosen = match (best_overall, best_curated) {
                    (Some(ov), Some(cur)) if cur >= ov - CURATED_ANCHOR_MARGIN_CP => Some(cur),
                    (Some(ov), _) => Some(ov),
                    (None, _) => None,
                };

                if let Some(v) = chosen {
                    let prev = node_val.insert(h, v);
                    if prev != Some(v) {
                        changed = true;
                    }
                }
            } else {
                // Opponent turn: pessimistic minimax (min over expanded opponent replies from OUR POV).
                let mut min_val: Option<i32> = None;
                for edge in &node.edges {
                    if edge.child_hash == h {
                        continue;
                    }
                    let Some(val) = node_val.get(&edge.child_hash).copied().or(edge.raw_score_cp)
                    else {
                        continue;
                    };
                    min_val = Some(min_val.map_or(val, |m| m.min(val)));
                }
                if let Some(v) = min_val {
                    let prev = node_val.insert(h, v);
                    if prev != Some(v) {
                        changed = true;
                    }
                }
            }
        }

        if !changed {
            break;
        }
    }

    // Apply backed-up minimax choices back to DeepBookEntry table.
    let mut move_corrections = 0usize;
    let mut score_updates = 0usize;

    for (&h, entry) in results.iter_mut() {
        let Some(node) = dag.get(&h) else {
            continue;
        };
        if !node.is_our_turn {
            continue;
        }

        let orig_mv = entry.mv;
        let mut best_overall: Option<(i32, Move)> = None;
        let mut best_curated: Option<(i32, Move)> = None;

        for edge in &node.edges {
            if edge.child_hash == h {
                continue;
            }
            let Some(val) = node_val.get(&edge.child_hash).copied().or(edge.raw_score_cp) else {
                continue;
            };
            let better_overall = match best_overall {
                None => true,
                Some((bv, bm)) => val > bv || (val == bv && edge.mv == orig_mv && bm != orig_mv),
            };
            if better_overall {
                best_overall = Some((val, edge.mv));
            }
            if edge.is_curated {
                let better_cur = match best_curated {
                    None => true,
                    Some((bv, bm)) => {
                        val > bv || (val == bv && edge.mv == orig_mv && bm != orig_mv)
                    }
                };
                if better_cur {
                    best_curated = Some((val, edge.mv));
                }
            }
        }

        let chosen = match (best_overall, best_curated) {
            (Some((ov, _)), Some((cv, cm))) if cv >= ov - CURATED_ANCHOR_MARGIN_CP => {
                Some((cv, cm))
            }
            (Some((ov, om)), _) => Some((ov, om)),
            (None, _) => None,
        };

        if let Some((final_val, final_mv)) = chosen {
            if final_mv != entry.mv {
                entry.mv = final_mv;
                move_corrections += 1;
            }
            let clamped = final_val.clamp(-30_000, 30_000) as i16;
            if entry.score_cp != clamped {
                entry.score_cp = clamped;
                score_updates += 1;
            }
        }
    }

    MinimaxStats {
        passes,
        move_corrections,
        score_updates,
    }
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
) -> Vec<DeepBookEntry> {
    let t0 = Instant::now();
    let num_threads = threads.max(1);
    let batch_target = (num_threads * 4).max(8);
    let pre_nodes = (opp_nodes / 8).max(800);
    let alt_nodes = (our_nodes / 4).max(800);
    let label = if our_side == Color::White {
        "WHITE (Queen's Gambit)"
    } else {
        "BLACK (Caro-Kann + Slav)"
    };
    println!(
        "=== Building DOE Deep Fortress Tree for {label} (max_ply={max_ply}, our_nodes={our_nodes}, opp_nodes={opp_nodes}, pre_nodes={pre_nodes}, max_entries={max_entries}) ==="
    );

    let curated_opp = collect_curated_opponent_moves(our_side);
    let mut results: HashMap<u64, DeepBookEntry> = HashMap::with_capacity(max_entries);
    let mut dag: HashMap<u64, DagNode> = HashMap::with_capacity(max_entries * 3);
    let mut visited_our: HashSet<u64> = HashSet::with_capacity(max_entries * 2);
    let mut visited_opp: HashSet<u64> = HashSet::with_capacity(max_entries * 2);

    let mut heap: BinaryHeap<Reverse<FrontierNode>> = BinaryHeap::with_capacity(max_entries * 2);
    let mut seq = 0u64;
    for (b, ply, init_drop) in seed_frontier(our_side) {
        if ply <= max_ply {
            heap.push(Reverse(FrontierNode::new(b, ply, init_drop, seq)));
            seq += 1;
        }
    }

    // Reuse Searcher instances across micro-batches to avoid repeated heap allocations and
    // keep history/corrhist tables warm.
    let mut searchers: Vec<Searcher> = (0..num_threads)
        .map(|tid| {
            let mut s = Searcher::new(15);
            s.thread_id = tid;
            s
        })
        .collect();

    let mut batch_num = 0usize;
    let mut max_ply_seen = 0usize;
    let mut last_log = Instant::now();

    while results.len() < max_entries && !heap.is_empty() {
        let remaining_budget = max_entries.saturating_sub(results.len());
        let mut batch: Vec<FrontierNode> = Vec::with_capacity(batch_target);
        let mut reserved_entries = 0usize;
        let mut deferred: Vec<FrontierNode> = Vec::new();

        while batch.len() < batch_target {
            let Some(Reverse(node)) = heap.pop() else {
                break;
            };
            if node.ply > max_ply {
                continue;
            }
            let is_our_turn = node.board.side == our_side;
            // Skip dead-end opponent nodes whose replies would exceed max_ply.
            if !is_our_turn && node.ply >= max_ply {
                continue;
            }

            let hash = node.board.hash;
            if is_our_turn {
                if visited_our.contains(&hash) {
                    continue;
                }
                let is_curated = !curated_moves_for_hash(hash).is_empty();
                if !is_curated {
                    if reserved_entries >= remaining_budget {
                        deferred.push(node);
                        continue;
                    }
                    reserved_entries += 1;
                }
                visited_our.insert(hash);
            } else {
                if !visited_opp.insert(hash) {
                    continue;
                }
            }

            if node.ply > max_ply_seen {
                max_ply_seen = node.ply;
            }
            batch.push(node);
        }

        for d in deferred {
            heap.push(Reverse(d));
        }
        if batch.is_empty() {
            break;
        }

        batch_num += 1;
        let min_cost = batch.first().map(|n| n.cost).unwrap_or(0);
        let max_cost = batch.last().map(|n| n.cost).unwrap_or(0);

        let cursor = AtomicUsize::new(0);
        let new_entries: Mutex<Vec<DeepBookEntry>> = Mutex::new(Vec::new());
        let new_dag_nodes: Mutex<Vec<(u64, DagNode)>> = Mutex::new(Vec::new());
        let new_children: Mutex<Vec<ChildPush>> = Mutex::new(Vec::new());

        let work = &batch;
        let cur_opp_ref = &curated_opp;
        let active_threads = num_threads.min(work.len());

        std::thread::scope(|scope| {
            for searcher in searchers.iter_mut().take(active_threads) {
                let cursor_ref = &cursor;
                let entries_ref = &new_entries;
                let dag_ref = &new_dag_nodes;
                let children_ref = &new_children;

                scope.spawn(move || {
                    let mut local_entries = Vec::new();
                    let mut local_dag = Vec::new();
                    let mut local_children = Vec::new();

                    loop {
                        let idx = cursor_ref.fetch_add(1, Ordering::Relaxed);
                        if idx >= work.len() {
                            break;
                        }
                        let item = &work[idx];
                        let mut b = item.board.clone();
                        let ply = item.ply;
                        let cum_drop = item.cum_drop;
                        let is_our_turn = b.side == our_side;

                        if is_our_turn {
                            // 1. If anchored in Stockfish-verified curated book, follow curated moves.
                            let curated = curated_moves_for_hash(b.hash);
                            if !curated.is_empty() {
                                let mut edges = Vec::with_capacity(curated.len());
                                for (cur_idx, mv_str) in curated.into_iter().enumerate() {
                                    if let Some(m) = parse_uci_move(&mut b, mv_str) {
                                        let mut nb = b.clone();
                                        if nb.make_move(m) {
                                            edges.push(DagEdge {
                                                mv: m,
                                                child_hash: nb.hash,
                                                raw_score_cp: None,
                                                is_curated: true,
                                            });
                                            if ply + 2 <= max_ply && !nb.is_draw(0) {
                                                let stagger = (cur_idx as i32) * DOE_PLY_WEIGHT;
                                                local_children.push(ChildPush {
                                                    board: nb,
                                                    ply: ply + 1,
                                                    cum_drop: cum_drop.saturating_add(stagger),
                                                });
                                            }
                                        }
                                    }
                                }
                                if !edges.is_empty() {
                                    local_dag.push((
                                        b.hash,
                                        DagNode {
                                            ply,
                                            is_our_turn: true,
                                            edges,
                                        },
                                    ));
                                }
                                continue;
                            }

                            // 2. Non-curated OUR turn: deep self-computed search.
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
                                let best_mv = res.best_move;
                                let best_score = res.score.clamp(-30_000, 30_000);

                                local_entries.push(DeepBookEntry {
                                    hash: b.hash,
                                    mv: best_mv,
                                    score_cp: best_score as i16,
                                });

                                let mut edges = Vec::with_capacity(2);
                                let mut nb_best = b.clone();
                                if nb_best.make_move(best_mv) {
                                    edges.push(DagEdge {
                                        mv: best_mv,
                                        child_hash: nb_best.hash,
                                        raw_score_cp: Some(best_score),
                                        is_curated: false,
                                    });
                                    if ply + 2 <= max_ply && !nb_best.is_draw(0) {
                                        local_children.push(ChildPush {
                                            board: nb_best,
                                            ply: ply + 1,
                                            cum_drop,
                                        });
                                    }
                                }

                                // Probe TT for the best runner-up move so minimax back-propagation
                                // has a verified escape valve if `best_mv` drops into a deeper trap.
                                if ply + 2 <= max_ply
                                    && let Some((alt_mv, mut nb_alt)) =
                                        pick_tt_runner_up(&b, best_mv, tt)
                                {
                                    let alt_score = eval_child_for_mover(
                                        searcher, &mut nb_alt, tt, alt_nodes, 20,
                                    );
                                    if alt_score >= best_score - 35 {
                                        // Conservative unexpanded fallback score: clamp to
                                        // `best_score` and subtract a 15cp pessimism buffer so
                                        // shallow noise or tiny horizon drift cannot spuriously
                                        // override a deeply-backed-up `best_mv`, while any real
                                        // tactical trap drop still gets rescued cleanly. If
                                        // `nb_alt` is expanded, minimax uses its real backed-up
                                        // value instead of this fallback.
                                        let safe_raw = alt_score.min(best_score) - 15;
                                        edges.push(DagEdge {
                                            mv: alt_mv,
                                            child_hash: nb_alt.hash,
                                            raw_score_cp: Some(safe_raw),
                                            is_curated: false,
                                        });
                                        if alt_score >= best_score - 15 && !nb_alt.is_draw(0) {
                                            let gap = (best_score - alt_score).max(0);
                                            local_children.push(ChildPush {
                                                board: nb_alt,
                                                ply: ply + 1,
                                                cum_drop: cum_drop + gap * DOE_DROP_SCALE + 60,
                                            });
                                        }
                                    }
                                }

                                if !edges.is_empty() {
                                    local_dag.push((
                                        b.hash,
                                        DagNode {
                                            ply,
                                            is_our_turn: true,
                                            edges,
                                        },
                                    ));
                                }
                            }
                        } else {
                            // Opponent's turn: fast single-pass pre-filter -> top 6 full eval.
                            let branch_k = opponent_branch_width(ply);
                            let mut curated_list: Vec<Move> = Vec::new();
                            if let Some(cmoves) = cur_opp_ref.get(&b.hash) {
                                for &m in cmoves {
                                    if !curated_list.contains(&m) {
                                        let mut nb = b.clone();
                                        if nb.make_move(m) {
                                            curated_list.push(m);
                                        }
                                    }
                                }
                            }

                            // Candidate list: curated moves first; if fewer than `branch_k`,
                            // pre-filter remaining legal moves at 1-ply + quiesce (`pre_nodes`)
                            // and keep ONLY the top 6 for full `opp_nodes` scoring.
                            let mut candidates: Vec<(Move, bool)> =
                                curated_list.iter().map(|&m| (m, true)).collect();

                            if curated_list.len() < branch_k {
                                let mut raw = MoveList::new();
                                generate_all(&b, &mut raw);
                                let mut pre_scored: Vec<(i32, Move)> = Vec::with_capacity(raw.len);
                                for &m in raw.as_slice() {
                                    if curated_list.contains(&m) {
                                        continue;
                                    }
                                    let mut nb = b.clone();
                                    if !nb.make_move(m) {
                                        continue;
                                    }
                                    let sc = eval_child_for_mover(
                                        searcher, &mut nb, tt, pre_nodes, 1,
                                    );
                                    pre_scored.push((sc, m));
                                }
                                pre_scored.sort_unstable_by(|a, b| b.0.cmp(&a.0));
                                for &(_, m) in pre_scored.iter().take(OPP_PREFILTER_TOP_K) {
                                    candidates.push((m, false));
                                }
                            }

                            let mut edges: Vec<DagEdge> = Vec::with_capacity(branch_k.max(candidates.len()));

                            if candidates.len() == 1 && candidates[0].1 {
                                // Single curated opponent reply: no search needed, drop = 0.
                                let m = candidates[0].0;
                                let mut nb = b.clone();
                                if nb.make_move(m) {
                                    edges.push(DagEdge {
                                        mv: m,
                                        child_hash: nb.hash,
                                        raw_score_cp: None,
                                        is_curated: true,
                                    });
                                    if ply + 1 <= max_ply && !nb.is_draw(0) {
                                        local_children.push(ChildPush {
                                            board: nb,
                                            ply: ply + 1,
                                            cum_drop,
                                        });
                                    }
                                }
                            } else if !candidates.is_empty() {
                                // Score ONLY the selected candidates (curated + up to top 6) at `opp_nodes`.
                                let mut full_scored: Vec<(i32, Move, bool, Board)> =
                                    Vec::with_capacity(candidates.len());
                                for (m, is_cur) in candidates {
                                    let mut nb = b.clone();
                                    if !nb.make_move(m) {
                                        continue;
                                    }
                                    let opp_sc = eval_child_for_mover(
                                        searcher, &mut nb, tt, opp_nodes, 16,
                                    );
                                    full_scored.push((opp_sc, m, is_cur, nb));
                                }
                                full_scored.sort_unstable_by(|a, b| b.0.cmp(&a.0));

                                if let Some(&(best_opp_score, _, _, _)) = full_scored.first() {
                                    let mut picked_moves: Vec<Move> = Vec::with_capacity(branch_k);
                                    let mut picked_items: Vec<(i32, Move, bool, Board)> =
                                        Vec::with_capacity(branch_k.max(curated_list.len()));

                                    // Keep all curated opponent moves first so repertoire lines stay intact.
                                    for item_sc in &full_scored {
                                        if item_sc.2 && !picked_moves.contains(&item_sc.1) {
                                            picked_moves.push(item_sc.1);
                                            picked_items.push(item_sc.clone());
                                        }
                                    }
                                    // Fill remaining slots up to `branch_k` with top plausible moves.
                                    for item_sc in full_scored {
                                        if picked_items.len() >= branch_k {
                                            break;
                                        }
                                        if picked_moves.contains(&item_sc.1) {
                                            continue;
                                        }
                                        if !picked_items.is_empty()
                                            && item_sc.0 < best_opp_score - OPP_PLAUSIBLE_DROP_CP
                                        {
                                            break;
                                        }
                                        picked_moves.push(item_sc.1);
                                        picked_items.push(item_sc);
                                    }

                                    // Keep picked items sorted descending by opponent score so
                                    // rank 0 is always the strongest opponent reply (0 drop).
                                    picked_items.sort_unstable_by(|a, b| b.0.cmp(&a.0));

                                    for (rank, (opp_sc, m, is_cur, nb)) in
                                        picked_items.into_iter().enumerate()
                                    {
                                        let raw_drop = (best_opp_score - opp_sc).max(0);
                                        let doe_drop = if rank == 0 {
                                            0
                                        } else {
                                            raw_drop
                                                .saturating_mul(DOE_DROP_SCALE)
                                                .saturating_add((rank as i32) * DOE_OPP_RANK_PENALTY)
                                        };
                                        let our_raw = (-opp_sc).clamp(-30_000, 30_000);
                                        edges.push(DagEdge {
                                            mv: m,
                                            child_hash: nb.hash,
                                            raw_score_cp: Some(our_raw),
                                            is_curated: is_cur,
                                        });
                                        if ply + 1 <= max_ply && !nb.is_draw(0) {
                                            local_children.push(ChildPush {
                                                board: nb,
                                                ply: ply + 1,
                                                cum_drop: cum_drop.saturating_add(doe_drop),
                                            });
                                        }
                                    }
                                }
                            }

                            if !edges.is_empty() {
                                local_dag.push((
                                    b.hash,
                                    DagNode {
                                        ply,
                                        is_our_turn: false,
                                        edges,
                                    },
                                ));
                            }
                        }
                    }

                    if !local_entries.is_empty() {
                        entries_ref.lock().unwrap().extend(local_entries);
                    }
                    if !local_dag.is_empty() {
                        dag_ref.lock().unwrap().extend(local_dag);
                    }
                    if !local_children.is_empty() {
                        children_ref.lock().unwrap().extend(local_children);
                    }
                });
            }
        });

        for e in new_entries.into_inner().unwrap() {
            if results.len() < max_entries {
                results.insert(e.hash, e);
            }
        }
        for (h, node) in new_dag_nodes.into_inner().unwrap() {
            dag.entry(h).or_insert(node);
        }
        for ch in new_children.into_inner().unwrap() {
            if ch.ply > max_ply {
                continue;
            }
            let already_seen = if ch.board.side == our_side {
                visited_our.contains(&ch.board.hash)
            } else {
                visited_opp.contains(&ch.board.hash)
            };
            if !already_seen {
                heap.push(Reverse(FrontierNode::new(ch.board, ch.ply, ch.cum_drop, seq)));
                seq += 1;
            }
        }

        if batch_num == 1
            || batch_num.is_multiple_of(8)
            || last_log.elapsed().as_secs_f64() >= 2.0
            || results.len() >= max_entries
        {
            println!(
                "  batch {:4} | cost {:3}..{:3} | max_ply={:2} | cached={:5}/{:5} | heap={:5} | {:.1}s",
                batch_num,
                min_cost,
                max_cost,
                max_ply_seen,
                results.len(),
                max_entries,
                heap.len(),
                t0.elapsed().as_secs_f64()
            );
            last_log = Instant::now();
        }
    }

    // Bottom-up pessimistic minimax back-propagation over the expanded DAG.
    let mm_t0 = Instant::now();
    let mm_stats = run_minimax_backprop(&dag, &mut results);

    let mut entry_max_ply = 0usize;
    let mut entry_ply_sum = 0usize;
    let mut entry_ply_count = 0usize;
    for &h in results.keys() {
        if let Some(node) = dag.get(&h) {
            entry_max_ply = entry_max_ply.max(node.ply);
            entry_ply_sum += node.ply;
            entry_ply_count += 1;
        }
    }
    let mean_ply = if entry_ply_count > 0 {
        entry_ply_sum as f64 / entry_ply_count as f64
    } else {
        0.0
    };

    println!(
        "Minimax back-prop ({label}): {} passes in {:.3}s | dag_nodes={} | move_corrections={} | score_updates={}",
        mm_stats.passes,
        mm_t0.elapsed().as_secs_f64(),
        dag.len(),
        mm_stats.move_corrections,
        mm_stats.score_updates
    );
    println!(
        "Finished {label}: entries={} | max_ply={} | mean_ply={:.2} | minimax_corrections={} | {:.1}s",
        results.len(),
        entry_max_ply,
        mean_ply,
        mm_stats.move_corrections,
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
            ));
            all.extend(expand_side(
                Color::Black,
                &tt,
                threads,
                our_nodes,
                opp_nodes,
                max_ply,
                max_entries - half,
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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn doe_priority_queue_prefers_mainlines_over_sidelines() {
        let mut heap: BinaryHeap<Reverse<FrontierNode>> = BinaryHeap::new();
        let b = Board::startpos();
        // 80cp sideline at ply 8 -> cost = 144 + 80 = 224
        heap.push(Reverse(FrontierNode::new(b.clone(), 8, 80, 0)));
        // 0cp mainline at ply 12 -> cost = 216 + 0 = 216 (should pop BEFORE ply 8 sideline!)
        heap.push(Reverse(FrontierNode::new(b.clone(), 12, 0, 1)));
        // 15cp slight sideline at ply 12 -> cost = 231
        heap.push(Reverse(FrontierNode::new(b.clone(), 12, 15, 2)));

        let first = heap.pop().unwrap().0;
        let second = heap.pop().unwrap().0;
        let third = heap.pop().unwrap().0;
        assert_eq!((first.ply, first.cum_drop, first.cost), (12, 0, 216));
        assert_eq!((second.ply, second.cum_drop, second.cost), (8, 80, 224));
        assert_eq!((third.ply, third.cum_drop, third.cost), (12, 15, 231));
    }

    #[test]
    fn minimax_backprop_rescues_trap_and_respects_curated_anchor() {
        let mv_trap = Move::new(12, 28, Move::FLAG_DOUBLE_PAWN); // e2e4
        let mv_safe = Move::new(11, 27, Move::FLAG_DOUBLE_PAWN); // d2d4
        let opp_refute = Move::new(52, 36, Move::FLAG_DOUBLE_PAWN);
        let opp_quiet = Move::new(51, 35, Move::FLAG_DOUBLE_PAWN);

        let h_root = 100u64;
        let h_after_trap = 200u64;
        let h_after_safe = 300u64;
        let h_refuted_leaf = 400u64;
        let h_quiet_leaf = 401u64;

        let mut dag = HashMap::new();
        // OUR root: initially prefers mv_trap (+40) over mv_safe (+20).
        dag.insert(
            h_root,
            DagNode {
                ply: 6,
                is_our_turn: true,
                edges: vec![
                    DagEdge {
                        mv: mv_trap,
                        child_hash: h_after_trap,
                        raw_score_cp: Some(40),
                        is_curated: false,
                    },
                    DagEdge {
                        mv: mv_safe,
                        child_hash: h_after_safe,
                        raw_score_cp: Some(20),
                        is_curated: false,
                    },
                ],
            },
        );
        // OPP after mv_trap: has refutation (-95) and quiet (+35); pessimistic min = -95!
        dag.insert(
            h_after_trap,
            DagNode {
                ply: 7,
                is_our_turn: false,
                edges: vec![
                    DagEdge {
                        mv: opp_refute,
                        child_hash: h_refuted_leaf,
                        raw_score_cp: Some(-95),
                        is_curated: false,
                    },
                    DagEdge {
                        mv: opp_quiet,
                        child_hash: h_quiet_leaf,
                        raw_score_cp: Some(35),
                        is_curated: false,
                    },
                ],
            },
        );
        // Deep OUR leaf after refutation confirms -95.
        dag.insert(
            h_refuted_leaf,
            DagNode {
                ply: 8,
                is_our_turn: true,
                edges: vec![DagEdge {
                    mv: mv_safe,
                    child_hash: 999,
                    raw_score_cp: Some(-95),
                    is_curated: false,
                }],
            },
        );

        let mut results = HashMap::new();
        results.insert(
            h_root,
            DeepBookEntry {
                hash: h_root,
                mv: mv_trap,
                score_cp: 40,
            },
        );
        results.insert(
            h_refuted_leaf,
            DeepBookEntry {
                hash: h_refuted_leaf,
                mv: mv_safe,
                score_cp: -95,
            },
        );

        let stats = run_minimax_backprop(&dag, &mut results);
        assert_eq!(stats.move_corrections, 1);
        assert_eq!(results[&h_root].mv, mv_safe);
        assert_eq!(results[&h_root].score_cp, 20);

        // Now verify curated anchor within 25cp stays anchored, while >25cp drop gets rescued.
        let h_cur = 500u64;
        let mut dag2 = HashMap::new();
        dag2.insert(
            h_cur,
            DagNode {
                ply: 4,
                is_our_turn: true,
                edges: vec![
                    DagEdge {
                        mv: mv_safe,
                        child_hash: 501,
                        raw_score_cp: Some(15),
                        is_curated: true,
                    },
                    DagEdge {
                        mv: mv_trap,
                        child_hash: 502,
                        raw_score_cp: Some(35), // only 20cp better -> curated stays anchored
                        is_curated: false,
                    },
                ],
            },
        );
        let mut res2 = HashMap::new();
        res2.insert(
            h_cur,
            DeepBookEntry {
                hash: h_cur,
                mv: mv_safe,
                score_cp: 15,
            },
        );
        let stats2 = run_minimax_backprop(&dag2, &mut res2);
        assert_eq!(stats2.move_corrections, 0);
        assert_eq!(res2[&h_cur].mv, mv_safe);

        // Increase non-curated edge to +50 (35cp better > 25cp margin) -> rescue triggers!
        dag2.get_mut(&h_cur).unwrap().edges[1].raw_score_cp = Some(50);
        let stats3 = run_minimax_backprop(&dag2, &mut res2);
        assert_eq!(stats3.move_corrections, 1);
        assert_eq!(res2[&h_cur].mv, mv_trap);
        assert_eq!(res2[&h_cur].score_cp, 50);
    }

    #[test]
    fn spkb_write_and_parse_roundtrip() {
        let path = "/tmp/spike_spkb_unit_test.book";
        let mut entries = vec![
            DeepBookEntry {
                hash: 0xDEAD_BEEF_CAFE_0002,
                mv: Move::new(11, 27, Move::FLAG_DOUBLE_PAWN),
                score_cp: 28,
            },
            DeepBookEntry {
                hash: 0xDEAD_BEEF_CAFE_0001,
                mv: Move::new(12, 28, Move::FLAG_DOUBLE_PAWN),
                score_cp: -14,
            },
        ];
        write_spkb(path, &mut entries).expect("write_spkb failed");
        let bytes = std::fs::read(path).expect("read failed");
        let parsed = parse_spkb(&bytes).expect("parse_spkb failed");
        let _ = std::fs::remove_file(path);
        assert_eq!(parsed.len(), 2);
        assert_eq!(parsed[0].hash, 0xDEAD_BEEF_CAFE_0001);
        assert_eq!(parsed[0].score_cp, -14);
        assert_eq!(parsed[1].hash, 0xDEAD_BEEF_CAFE_0002);
        assert_eq!(parsed[1].score_cp, 28);
    }
}
