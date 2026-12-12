use crate::board::Board;
use crate::eval::{SEE_VAL, evaluate, see_ge};
use crate::movegen::{generate_all, generate_tactical};
use crate::tt::{
    BOUND_EXACT, BOUND_LOWER, BOUND_UPPER, MATE_SCORE, MATE_THRESHOLD, TranspositionTable,
    score_from_tt,
};
use crate::types::{Move, MoveList, Piece};
use std::sync::OnceLock;
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::Instant;

pub const MAX_PLY: usize = 128;
const INF: i32 = 32_000;
const HISTORY_MAX: i32 = 16_384;

static LMR_TABLE: OnceLock<[[i32; 64]; 64]> = OnceLock::new();

fn lmr_reduction(depth: i32, move_num: usize) -> i32 {
    let table = LMR_TABLE.get_or_init(|| {
        let mut t = [[0i32; 64]; 64];
        for d in 1..64 {
            for m in 1..64 {
                let r = 0.75 + (d as f64).ln() * (m as f64).ln() / 2.25;
                t[d][m] = r.round() as i32;
            }
        }
        t
    });
    table[(depth as usize).min(63)][move_num.min(63)]
}

#[derive(Clone, Debug)]
pub struct SearchLimits {
    pub max_depth: i32,
    pub max_nodes: u64,
    pub soft_time_ms: u128,
    pub hard_time_ms: u128,
    pub infinite: bool,
    pub silent: bool,
}

impl Default for SearchLimits {
    fn default() -> Self {
        SearchLimits {
            max_depth: 64,
            max_nodes: u64::MAX,
            soft_time_ms: u128::MAX,
            hard_time_ms: u128::MAX,
            infinite: false,
            silent: false,
        }
    }
}

#[allow(dead_code)]
pub struct SearchResult {
    pub best_move: Move,
    pub score: i32,
    pub depth: i32,
    pub nodes: u64,
    pub elapsed_ms: u128,
}

pub struct Searcher {
    pub nodes: u64,
    pub seldepth: usize,
    pub contempt: i32,
    start_time: Instant,
    limits: SearchLimits,
    stop_flag: bool,
    ext_stop: Option<std::sync::Arc<AtomicBool>>,
    killers: [[Move; 2]; MAX_PLY],
    history: [[[i32; 64]; 64]; 2],
    countermoves: [[Move; 64]; 64],
    pv_table: [[Move; MAX_PLY]; MAX_PLY],
    pv_len: [usize; MAX_PLY],
    eval_stack: [i32; MAX_PLY],
}

impl Searcher {
    pub fn new(contempt: i32) -> Self {
        Searcher {
            nodes: 0,
            seldepth: 0,
            contempt,
            start_time: Instant::now(),
            limits: SearchLimits::default(),
            stop_flag: false,
            ext_stop: None,
            killers: [[Move::NULL; 2]; MAX_PLY],
            history: [[[0; 64]; 64]; 2],
            countermoves: [[Move::NULL; 64]; 64],
            pv_table: [[Move::NULL; MAX_PLY]; MAX_PLY],
            pv_len: [0; MAX_PLY],
            eval_stack: [0; MAX_PLY],
        }
    }

    pub fn set_external_stop(&mut self, flag: std::sync::Arc<AtomicBool>) {
        self.ext_stop = Some(flag);
    }

    pub fn clear_heuristics(&mut self) {
        self.killers = [[Move::NULL; 2]; MAX_PLY];
        self.history = [[[0; 64]; 64]; 2];
        self.countermoves = [[Move::NULL; 64]; 64];
    }

    fn age_history(&mut self) {
        for c in 0..2 {
            for f in 0..64 {
                for t in 0..64 {
                    self.history[c][f][t] /= 2;
                }
            }
        }
    }

    #[inline(always)]
    fn check_limits(&mut self) -> bool {
        if self.stop_flag {
            return true;
        }
        if (self.nodes & 1023) == 0 {
            if let Some(ref ext) = self.ext_stop
                && ext.load(Ordering::Relaxed)
            {
                self.stop_flag = true;
                return true;
            }
            if !self.limits.infinite {
                if self.nodes >= self.limits.max_nodes
                    || self.start_time.elapsed().as_millis() >= self.limits.hard_time_ms
                {
                    self.stop_flag = true;
                    return true;
                }
            }
        }
        false
    }

    #[inline(always)]
    fn draw_score(&self, ply: usize) -> i32 {
        // Positive contempt makes the engine avoid draws when equal; alternating sign by ply
        // keeps negamax consistent from the root side's perspective.
        if ply % 2 == 0 {
            -self.contempt
        } else {
            self.contempt
        }
    }

    #[inline]
    fn update_history(&mut self, side: usize, m: Move, bonus: i32) {
        let entry = &mut self.history[side][m.from_sq()][m.to_sq()];
        let clamped = bonus.clamp(-HISTORY_MAX, HISTORY_MAX);
        *entry += clamped - (*entry * clamped.abs()) / HISTORY_MAX;
    }

    #[inline]
    fn score_move(
        &self,
        board: &Board,
        m: Move,
        tt_move: Move,
        ply: usize,
        prev_move: Move,
    ) -> i32 {
        if m == tt_move {
            return 2_000_000;
        }
        if m.is_promotion() {
            let bonus = match m.promo_piece() {
                Piece::Queen => 1_500_000,
                Piece::Knight => 1_400_000,
                Piece::Rook => 1_300_000,
                _ => 1_200_000,
            };
            return bonus;
        }
        if m.is_capture() {
            let victim = if m.is_ep() {
                Piece::Pawn
            } else {
                board.mailbox[m.to_sq()]
            };
            let attacker = board.mailbox[m.from_sq()];
            let mvv_lva = SEE_VAL[victim.index()] * 10 - SEE_VAL[attacker.index()];
            if see_ge(board, m, 0) {
                return 1_000_000 + mvv_lva;
            } else {
                return -100_000 + mvv_lva;
            }
        }
        if ply < MAX_PLY {
            if m == self.killers[ply][0] {
                return 900_000;
            }
            if m == self.killers[ply][1] {
                return 850_000;
            }
        }
        if !prev_move.is_null() && m == self.countermoves[prev_move.from_sq()][prev_move.to_sq()] {
            return 800_000;
        }
        self.history[board.side.index()][m.from_sq()][m.to_sq()]
    }

    #[inline]
    fn pick_next(list: &mut MoveList, scores: &mut [i32; 256], start: usize) -> Move {
        let mut best_i = start;
        let mut best_s = scores[start];
        for i in (start + 1)..list.len {
            if scores[i] > best_s {
                best_s = scores[i];
                best_i = i;
            }
        }
        if best_i != start {
            list.moves.swap(start, best_i);
            scores.swap(start, best_i);
        }
        list.moves[start]
    }

    pub fn search(
        &mut self,
        board: &mut Board,
        tt: &mut TranspositionTable,
        limits: SearchLimits,
    ) -> SearchResult {
        self.nodes = 0;
        self.seldepth = 0;
        self.start_time = Instant::now();
        self.limits = limits;
        self.stop_flag = false;
        self.age_history();
        self.killers = [[Move::NULL; 2]; MAX_PLY];
        tt.new_search();

        // Emergency fallback: find first legal move immediately so we NEVER return Move::NULL
        let mut legal_moves = MoveList::new();
        let mut raw = MoveList::new();
        generate_all(board, &mut raw);
        for &m in raw.as_slice() {
            if board.make_move(m) {
                legal_moves.push(m);
                board.unmake_move(m);
            }
        }
        if legal_moves.len == 0 {
            return SearchResult {
                best_move: Move::NULL,
                score: 0,
                depth: 0,
                nodes: 0,
                elapsed_ms: 0,
            };
        }

        let mut best_move = legal_moves.moves[0];
        let mut best_score = 0i32;
        let mut completed_depth = 0i32;

        // If only 1 legal move and not infinite, play fast after depth 1 eval!
        let max_d = if legal_moves.len == 1 && !self.limits.infinite && self.limits.max_depth > 4 {
            4
        } else {
            self.limits.max_depth.min((MAX_PLY - 2) as i32)
        };

        let mut prev_score = 0i32;

        for depth in 1..=max_d {
            self.seldepth = 0;

            let score = if depth >= 5 && prev_score.abs() < MATE_THRESHOLD - 100 {
                let mut delta = 18;
                let mut alpha = (prev_score - delta).max(-INF);
                let mut beta = (prev_score + delta).min(INF);
                let mut d = depth;
                loop {
                    let s = self.negamax(board, tt, d, 0, alpha, beta, true, Move::NULL);
                    if self.stop_flag {
                        break s;
                    }
                    if s <= alpha {
                        beta = (alpha + beta) / 2;
                        alpha = (s - delta).max(-INF);
                        d = depth;
                    } else if s >= beta {
                        beta = (s + delta).min(INF);
                        if d > 1 {
                            d -= 1;
                        }
                    } else {
                        break s;
                    }
                    delta += delta / 2 + 12;
                    if delta > 1200 {
                        alpha = -INF;
                        beta = INF;
                    }
                }
            } else {
                self.negamax(board, tt, depth, 0, -INF, INF, true, Move::NULL)
            };

            if self.stop_flag && depth > 1 {
                break;
            }

            if self.pv_len[0] > 0 && !self.pv_table[0][0].is_null() {
                best_move = self.pv_table[0][0];
            }
            best_score = score;
            prev_score = score;
            completed_depth = depth;

            let elapsed = self.start_time.elapsed().as_millis();
            if !self.limits.silent {
                let nps = if elapsed > 0 {
                    (self.nodes as u128 * 1000) / elapsed
                } else {
                    self.nodes as u128 * 1000
                };
                let score_str = if score.abs() >= MATE_THRESHOLD {
                    let plies = MATE_SCORE - score.abs();
                    let moves = (plies + 1) / 2;
                    if score > 0 {
                        format!("mate {moves}")
                    } else {
                        format!("mate -{moves}")
                    }
                } else {
                    format!("cp {score}")
                };

                let mut pv_str = String::new();
                for i in 0..self.pv_len[0].min(16) {
                    if i > 0 {
                        pv_str.push(' ');
                    }
                    pv_str.push_str(&self.pv_table[0][i].to_uci());
                }

                println!(
                    "info depth {depth} seldepth {} score {score_str} nodes {} nps {nps} hashfull {} time {elapsed} pv {pv_str}",
                    self.seldepth,
                    self.nodes,
                    tt.hashfull_permille()
                );
            }

            if !self.limits.infinite && elapsed >= self.limits.soft_time_ms {
                break;
            }
            // Stop early if forced mate is found and well within depth
            if !self.limits.infinite && score.abs() >= MATE_THRESHOLD && depth >= 6 {
                break;
            }
        }

        SearchResult {
            best_move,
            score: best_score,
            depth: completed_depth,
            nodes: self.nodes,
            elapsed_ms: self.start_time.elapsed().as_millis(),
        }
    }

    #[allow(clippy::too_many_arguments)]
    fn negamax(
        &mut self,
        board: &mut Board,
        tt: &mut TranspositionTable,
        mut depth: i32,
        ply: usize,
        mut alpha: i32,
        beta: i32,
        can_null: bool,
        prev_move: Move,
    ) -> i32 {
        if ply < MAX_PLY {
            self.pv_len[ply] = 0;
        }
        if ply > self.seldepth {
            self.seldepth = ply;
        }

        if self.check_limits() {
            return 0;
        }

        let is_root = ply == 0;
        let is_pv = beta - alpha > 1;

        if !is_root {
            if board.is_draw(ply) {
                return self.draw_score(ply);
            }
            // Mate distance pruning
            let r_alpha = alpha.max(-MATE_SCORE + ply as i32);
            let r_beta = beta.min(MATE_SCORE - ply as i32 - 1);
            if r_alpha >= r_beta {
                return r_alpha;
            }
        }

        if ply >= MAX_PLY - 1 {
            return evaluate(board);
        }

        let in_check = board.in_check(board.side);
        if in_check {
            depth += 1;
        }

        if depth <= 0 {
            return self.quiesce(board, alpha, beta, ply);
        }

        self.nodes += 1;

        // 1. Transposition Table Probe
        let mut tt_move = Move::NULL;
        let mut tt_eval = None;
        if let Some(entry) = tt.probe(board.hash) {
            tt_move = entry.best_move;
            tt_eval = Some(entry.static_eval as i32);
            if !is_pv && entry.depth as i32 >= depth {
                let tt_score = score_from_tt(entry.score as i32, ply);
                match entry.bound() {
                    BOUND_EXACT => return tt_score,
                    BOUND_LOWER if tt_score >= beta => return tt_score,
                    BOUND_UPPER if tt_score <= alpha => return tt_score,
                    _ => {}
                }
            }
        }

        // Static eval (for pruning heuristics)
        let static_eval = if in_check {
            -INF
        } else if let Some(ev) = tt_eval {
            ev
        } else {
            evaluate(board)
        };
        self.eval_stack[ply] = static_eval;
        let improving = !in_check && ply >= 2 && static_eval > self.eval_stack[ply - 2];

        // 2. Non-PV pruning heuristics
        if !is_pv && !in_check {
            // Reverse Futility Pruning (Static Null Move Pruning)
            if depth <= 7 && beta.abs() < MATE_THRESHOLD {
                let margin = 80 * depth - if improving { 25 } else { 0 };
                if static_eval - margin >= beta {
                    return static_eval - margin;
                }
            }

            // Razoring
            if depth <= 2 && static_eval + 260 * depth <= alpha {
                let q = self.quiesce(board, alpha, beta, ply);
                if q <= alpha {
                    return q;
                }
            }

            // Null Move Pruning
            if can_null
                && depth >= 3
                && static_eval >= beta
                && board.has_non_pawn_material(board.side)
            {
                let r = 3 + depth / 3 + ((static_eval - beta) / 200).min(3);
                board.make_null_move();
                tt.prefetch(board.hash);
                let score = -self.negamax(
                    board,
                    tt,
                    (depth - 1 - r).max(0),
                    ply + 1,
                    -beta,
                    -beta + 1,
                    false,
                    Move::NULL,
                );
                board.unmake_null_move();

                if self.stop_flag {
                    return 0;
                }
                if score >= beta {
                    return if score >= MATE_THRESHOLD { beta } else { score };
                }
            }
        }

        // Internal Iterative Reductions (IIR): if no TT move at decent depth, reduce slightly
        if depth >= 4 && tt_move.is_null() {
            depth -= 1;
        }

        // 3. Move Generation & Scoring
        let mut list = MoveList::new();
        generate_all(board, &mut list);
        let mut scores = [0i32; 256];
        for i in 0..list.len {
            scores[i] = self.score_move(board, list.moves[i], tt_move, ply, prev_move);
        }

        let orig_alpha = alpha;
        let mut best_score = -INF;
        let mut best_move = Move::NULL;
        let mut legal_count = 0usize;
        let mut quiet_tried = [Move::NULL; 64];
        let mut quiet_count = 0usize;

        let f_prune_base = !is_pv
            && !in_check
            && depth <= 3
            && alpha.abs() < MATE_THRESHOLD
            && static_eval + 115 * depth <= alpha;

        for i in 0..list.len {
            let m = Self::pick_next(&mut list, &mut scores, i);
            let is_quiet = !m.is_tactical();

            // Late Move Pruning & Futility Pruning on quiet moves
            if legal_count > 0 && is_quiet && best_score > -MATE_THRESHOLD {
                if !is_pv && !in_check && depth <= 4 {
                    let lmp_limit = 3 + depth as usize * depth as usize;
                    if legal_count >= lmp_limit {
                        continue;
                    }
                }
                if f_prune_base && scores[i] < 800_000 {
                    continue;
                }
            }

            if !board.make_move(m) {
                continue;
            }
            tt.prefetch(board.hash);
            legal_count += 1;

            let gives_check = board.in_check(board.side);
            let mut score;

            if legal_count == 1 {
                score = -self.negamax(board, tt, depth - 1, ply + 1, -beta, -alpha, true, m);
            } else {
                // Late Move Reductions (LMR)
                let mut r = 0;
                if depth >= 3 && legal_count >= 3 && is_quiet && !in_check && !gives_check {
                    r = lmr_reduction(depth, legal_count);
                    if is_pv {
                        r -= 1;
                    }
                    if improving {
                        r -= 1;
                    }
                    if scores[i] >= 800_000 {
                        r -= 1;
                    }
                    let hist = self.history[board.side.flip().index()][m.from_sq()][m.to_sq()];
                    r -= (hist / 4096).clamp(-2, 2);
                    r = r.clamp(0, depth - 2);
                }

                // PVS zero-window search
                score = -self.negamax(
                    board,
                    tt,
                    depth - 1 - r,
                    ply + 1,
                    -alpha - 1,
                    -alpha,
                    true,
                    m,
                );

                // Re-search at full depth if LMR failed high
                if score > alpha && r > 0 {
                    score = -self.negamax(
                        board,
                        tt,
                        depth - 1,
                        ply + 1,
                        -alpha - 1,
                        -alpha,
                        true,
                        m,
                    );
                }

                // Re-search with full window if PVS failed high in a PV node
                if score > alpha && score < beta {
                    score = -self.negamax(board, tt, depth - 1, ply + 1, -beta, -alpha, true, m);
                }
            }

            board.unmake_move(m);

            if self.stop_flag {
                return 0;
            }

            if score > best_score {
                best_score = score;
                best_move = m;

                if score > alpha {
                    alpha = score;

                    // Update PV line
                    if ply < MAX_PLY - 1 {
                        self.pv_table[ply][0] = m;
                        let child_len = self.pv_len[ply + 1].min(MAX_PLY - ply - 2);
                        for k in 0..child_len {
                            self.pv_table[ply][k + 1] = self.pv_table[ply + 1][k];
                        }
                        self.pv_len[ply] = child_len + 1;
                    }

                    if alpha >= beta {
                        // Beta cutoff — update quiet heuristics
                        if is_quiet {
                            if ply < MAX_PLY && self.killers[ply][0] != m {
                                self.killers[ply][1] = self.killers[ply][0];
                                self.killers[ply][0] = m;
                            }
                            if !prev_move.is_null() {
                                self.countermoves[prev_move.from_sq()][prev_move.to_sq()] = m;
                            }
                            let side = board.side.index();
                            let bonus = (depth * depth * 16).min(1600);
                            self.update_history(side, m, bonus);
                            for &qm in &quiet_tried[..quiet_count] {
                                self.update_history(side, qm, -bonus);
                            }
                        }
                        break;
                    }
                }
            }

            if is_quiet && quiet_count < 64 {
                quiet_tried[quiet_count] = m;
                quiet_count += 1;
            }
        }

        if legal_count == 0 {
            return if in_check {
                -MATE_SCORE + ply as i32
            } else {
                self.draw_score(ply)
            };
        }

        let bound = if best_score >= beta {
            BOUND_LOWER
        } else if best_score > orig_alpha {
            BOUND_EXACT
        } else {
            BOUND_UPPER
        };
        tt.store(
            board.hash,
            best_move,
            best_score,
            if in_check { best_score } else { static_eval },
            depth,
            bound,
            ply,
        );

        best_score
    }

    fn quiesce(&mut self, board: &mut Board, mut alpha: i32, beta: i32, ply: usize) -> i32 {
        if ply > self.seldepth {
            self.seldepth = ply;
        }
        if self.check_limits() {
            return 0;
        }
        self.nodes += 1;

        let stand_pat = evaluate(board);
        if ply >= MAX_PLY - 1 {
            return stand_pat;
        }
        if stand_pat >= beta {
            return beta;
        }
        if stand_pat > alpha {
            alpha = stand_pat;
        }

        let mut list = MoveList::new();
        generate_tactical(board, &mut list);
        let mut scores = [0i32; 256];
        for i in 0..list.len {
            let m = list.moves[i];
            if m.is_promotion() {
                scores[i] = 1_000_000;
            } else {
                let victim = if m.is_ep() {
                    Piece::Pawn
                } else {
                    board.mailbox[m.to_sq()]
                };
                let attacker = board.mailbox[m.from_sq()];
                scores[i] = SEE_VAL[victim.index()] * 10 - SEE_VAL[attacker.index()];
            }
        }

        for i in 0..list.len {
            let m = Self::pick_next(&mut list, &mut scores, i);

            // Delta pruning + SEE pruning on losing captures
            if !m.is_promotion() {
                let victim_val = if m.is_ep() {
                    SEE_VAL[Piece::Pawn.index()]
                } else {
                    SEE_VAL[board.mailbox[m.to_sq()].index()]
                };
                if stand_pat + victim_val + 200 < alpha {
                    continue;
                }
                if !see_ge(board, m, 0) {
                    continue;
                }
            }

            if !board.make_move(m) {
                continue;
            }
            let score = -self.quiesce(board, -beta, -alpha, ply + 1);
            board.unmake_move(m);

            if self.stop_flag {
                return 0;
            }
            if score >= beta {
                return beta;
            }
            if score > alpha {
                alpha = score;
            }
        }

        alpha
    }
}
