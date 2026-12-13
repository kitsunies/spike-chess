use crate::board::Board;
use crate::eval::{PawnTable, SEE_VAL, evaluate_classical, see_ge};
use crate::movegen::{generate_all, generate_tactical};
#[cfg(feature = "nnue")]
use crate::nnue::NnueState;
use crate::tt::{
    BOUND_EXACT, BOUND_LOWER, BOUND_UPPER, MATE_SCORE, MATE_THRESHOLD, TranspositionTable,
    score_from_tt,
};
use crate::types::{Move, MoveList, Piece};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, OnceLock};
use std::time::Instant;

pub const MAX_PLY: usize = 128;
const INF: i32 = 32_000;
const NO_EVAL: i16 = i16::MIN;
const HISTORY_MAX: i32 = 16_384;
const CORR_SIZE: usize = 16_384;
const CORR_MASK: usize = CORR_SIZE - 1;
const CORR_SCALE: i32 = 256;
const CORR_MAX: i32 = CORR_SCALE * 32;
const PAWN_HIST_SIZE: usize = 256;
const PAWN_HIST_MASK: usize = PAWN_HIST_SIZE - 1;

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
    pub soft_nodes: u64,
    pub soft_time_ms: u128,
    pub hard_time_ms: u128,
    pub fixed_time: bool,
    pub infinite: bool,
    pub silent: bool,
    pub ponder_flag: Option<Arc<AtomicBool>>,
    pub tt_aged_by_caller: bool,
}

impl Default for SearchLimits {
    fn default() -> Self {
        SearchLimits {
            max_depth: 64,
            max_nodes: u64::MAX,
            soft_nodes: u64::MAX,
            soft_time_ms: u128::MAX,
            hard_time_ms: u128::MAX,
            fixed_time: false,
            infinite: false,
            silent: false,
            ponder_flag: None,
            tt_aged_by_caller: false,
        }
    }
}

#[allow(dead_code)]
pub struct SearchResult {
    pub best_move: Move,
    pub ponder_move: Move,
    pub score: i32,
    pub depth: i32,
    pub nodes: u64,
    pub elapsed_ms: u128,
}

pub struct Searcher {
    pub nodes: u64,
    pub seldepth: usize,
    pub contempt: i32,
    pub nnue_blend: i32, // 0..=100 (100 = pure NNUE when loaded, 0 = pure classical)
    pub thread_id: usize,
    start_time: Instant,
    limits: SearchLimits,
    stop_flag: bool,
    was_pondering: bool,
    ext_stop: Option<Arc<AtomicBool>>,
    killers: [[Move; 2]; MAX_PLY],
    history: [[[i32; 64]; 64]; 2],
    cap_history: [[[i32; 6]; 64]; 6],
    // Compact 1-ply continuation history: [prev_piece][prev_to][cur_to] (48KB, L2-resident!)
    conthist1: Box<[[[i16; 64]; 64]; 6]>,
    // Pawn-structure quiet move history: [pawn_hash & 255][piece][to] (192KB, L2-resident)
    pawn_hist: Box<[[[i16; 64]; 6]; PAWN_HIST_SIZE]>,
    // Correction histories: 16K i16 pawn + white/black non-pawn + minor + 1+2-ply continuation
    pawn_corr: Box<[[i16; CORR_SIZE]; 2]>,
    non_pawn_corr: Box<[[[i16; CORR_SIZE]; 2]; 2]>,
    minor_corr: Box<[[i16; CORR_SIZE]; 2]>,
    cont_corr1: Box<[[[i16; 64]; 6]; 2]>,
    cont_corr2: Box<[[[i16; 64]; 6]; 2]>,
    countermoves: [[Move; 64]; 64],
    pv_table: [[Move; MAX_PLY]; MAX_PLY],
    pv_len: [usize; MAX_PLY],
    eval_stack: [i32; MAX_PLY],
    double_exts: [u8; MAX_PLY],
    nmp_min_ply: usize,
    move_piece_stack: [Piece; MAX_PLY],
    move_to_stack: [usize; MAX_PLY],
    excluded_move: [Move; MAX_PLY],
    root_move_nodes: [u64; 4096],
    iter_best_move: Move,
    iter_best_score: i32,
    pawn_table: PawnTable,
    #[cfg(feature = "nnue")]
    nnue: NnueState,
}

impl Searcher {
    pub fn new(contempt: i32) -> Self {
        Searcher {
            nodes: 0,
            seldepth: 0,
            contempt,
            nnue_blend: 100,
            thread_id: 0,
            start_time: Instant::now(),
            limits: SearchLimits::default(),
            stop_flag: false,
            was_pondering: false,
            ext_stop: None,
            killers: [[Move::NULL; 2]; MAX_PLY],
            history: [[[0; 64]; 64]; 2],
            cap_history: [[[0; 6]; 64]; 6],
            conthist1: Box::new([[[0i16; 64]; 64]; 6]),
            pawn_hist: Box::new([[[0i16; 64]; 6]; PAWN_HIST_SIZE]),
            pawn_corr: Box::new([[0i16; CORR_SIZE]; 2]),
            non_pawn_corr: Box::new([[[0i16; CORR_SIZE]; 2]; 2]),
            minor_corr: Box::new([[0i16; CORR_SIZE]; 2]),
            cont_corr1: Box::new([[[0i16; 64]; 6]; 2]),
            cont_corr2: Box::new([[[0i16; 64]; 6]; 2]),
            countermoves: [[Move::NULL; 64]; 64],
            pv_table: [[Move::NULL; MAX_PLY]; MAX_PLY],
            pv_len: [0; MAX_PLY],
            eval_stack: [0; MAX_PLY],
            double_exts: [0; MAX_PLY],
            nmp_min_ply: 0,
            move_piece_stack: [Piece::None; MAX_PLY],
            move_to_stack: [0; MAX_PLY],
            excluded_move: [Move::NULL; MAX_PLY],
            root_move_nodes: [0; 4096],
            iter_best_move: Move::NULL,
            iter_best_score: -INF,
            pawn_table: PawnTable::new(),
            #[cfg(feature = "nnue")]
            nnue: NnueState::new(),
        }
    }

    pub fn set_external_stop(&mut self, flag: Arc<AtomicBool>) {
        self.ext_stop = Some(flag);
    }

    pub fn clear_heuristics(&mut self) {
        self.killers = [[Move::NULL; 2]; MAX_PLY];
        self.history = [[[0; 64]; 64]; 2];
        self.cap_history = [[[0; 6]; 64]; 6];
        for a in self.conthist1.iter_mut() {
            for b in a.iter_mut() {
                b.fill(0);
            }
        }
        for a in self.pawn_hist.iter_mut() {
            for b in a.iter_mut() {
                b.fill(0);
            }
        }
        self.pawn_corr[0].fill(0);
        self.pawn_corr[1].fill(0);
        self.minor_corr[0].fill(0);
        self.minor_corr[1].fill(0);
        for s in 0..2 {
            self.non_pawn_corr[s][0].fill(0);
            self.non_pawn_corr[s][1].fill(0);
            for p in 0..6 {
                self.cont_corr1[s][p].fill(0);
                self.cont_corr2[s][p].fill(0);
            }
        }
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
        for a in 0..6 {
            for t in 0..64 {
                for v in 0..6 {
                    self.cap_history[a][t][v] /= 2;
                }
            }
        }
        for a in self.conthist1.iter_mut() {
            for b in a.iter_mut() {
                for x in b.iter_mut() {
                    *x /= 2;
                }
            }
        }
    }

    #[inline(always)]
    fn raw_eval(&mut self, board: &Board) -> i32 {
        let mut score = {
            #[cfg(feature = "nnue")]
            {
                if self.nnue_blend > 0
                    && let Some(nn) = self.nnue.evaluate(board)
                {
                    if self.nnue_blend >= 100 {
                        nn
                    } else {
                        let cl = evaluate_classical(board, &mut self.pawn_table);
                        (nn * self.nnue_blend + cl * (100 - self.nnue_blend)) / 100
                    }
                } else {
                    evaluate_classical(board, &mut self.pawn_table)
                }
            }
            #[cfg(not(feature = "nnue"))]
            {
                evaluate_classical(board, &mut self.pawn_table)
            }
        };
        // 50-move rule damping (avoids walking into 50-move draws when winning)
        if board.halfmove > 12 {
            let scale = (200 - board.halfmove as i32).max(100);
            score = (score * scale) / 200;
        }
        score
    }

    #[inline(always)]
    fn corr_delta(&self, board: &Board, ply: usize) -> i32 {
        let s = board.side.index();
        let pc = self.pawn_corr[s][(board.pawn_hash as usize) & CORR_MASK] as i32;
        let wnc = self.non_pawn_corr[s][0][(board.non_pawn_hash[0] as usize) & CORR_MASK] as i32;
        let bnc = self.non_pawn_corr[s][1][(board.non_pawn_hash[1] as usize) & CORR_MASK] as i32;
        let mc = self.minor_corr[s][(board.minor_hash as usize) & CORR_MASK] as i32;
        let mut cc = 0i32;
        if ply >= 1 {
            let pp = self.move_piece_stack[ply - 1];
            if pp != Piece::None {
                cc += self.cont_corr1[s][pp.index()][self.move_to_stack[ply - 1]] as i32;
            }
        }
        if ply >= 2 {
            let pp2 = self.move_piece_stack[ply - 2];
            if pp2 != Piece::None {
                cc += self.cont_corr2[s][pp2.index()][self.move_to_stack[ply - 2]] as i32;
            }
        }
        (pc * 3 + wnc * 2 + bnc * 2 + mc * 2 + cc) / (CORR_SCALE * 7)
    }

    #[inline(always)]
    fn corrected_eval(&mut self, board: &Board, ply: usize) -> i32 {
        let raw = self.raw_eval(board);
        (raw + self.corr_delta(board, ply)).clamp(-MATE_THRESHOLD + 100, MATE_THRESHOLD - 100)
    }

    #[inline(always)]
    fn update_corr_slot(slot: &mut i16, scaled_diff: i32, weight: i32) {
        let v = *slot as i32;
        *slot = ((v * (256 - weight) + scaled_diff * weight) / 256).clamp(-CORR_MAX, CORR_MAX) as i16;
    }

    #[inline(always)]
    fn update_corr_hist(&mut self, board: &Board, ply: usize, diff: i32, depth: i32) {
        let weight = ((depth * depth + 2 * depth + 1) / 4).clamp(1, 32);
        let scaled_diff = (diff * CORR_SCALE).clamp(-CORR_MAX, CORR_MAX);
        let s = board.side.index();

        Self::update_corr_slot(
            &mut self.pawn_corr[s][(board.pawn_hash as usize) & CORR_MASK],
            scaled_diff,
            weight,
        );
        Self::update_corr_slot(
            &mut self.non_pawn_corr[s][0][(board.non_pawn_hash[0] as usize) & CORR_MASK],
            scaled_diff,
            weight,
        );
        Self::update_corr_slot(
            &mut self.non_pawn_corr[s][1][(board.non_pawn_hash[1] as usize) & CORR_MASK],
            scaled_diff,
            weight,
        );
        Self::update_corr_slot(
            &mut self.minor_corr[s][(board.minor_hash as usize) & CORR_MASK],
            scaled_diff,
            weight,
        );
        if ply >= 1 {
            let pp = self.move_piece_stack[ply - 1];
            if pp != Piece::None {
                let pt = self.move_to_stack[ply - 1];
                Self::update_corr_slot(&mut self.cont_corr1[s][pp.index()][pt], scaled_diff, weight);
            }
        }
        if ply >= 2 {
            let pp2 = self.move_piece_stack[ply - 2];
            if pp2 != Piece::None {
                let pt2 = self.move_to_stack[ply - 2];
                Self::update_corr_slot(&mut self.cont_corr2[s][pp2.index()][pt2], scaled_diff, weight);
            }
        }
    }

    #[inline(always)]
    fn make_search_move(&mut self, board: &mut Board, m: Move) -> bool {
        #[cfg(feature = "nnue")]
        let (moved, captured) = (
            board.mailbox[m.from_sq()],
            if m.is_ep() {
                Piece::Pawn
            } else {
                board.mailbox[m.to_sq()]
            },
        );
        if !board.make_move(m) {
            return false;
        }
        #[cfg(feature = "nnue")]
        if self.nnue.is_active() {
            self.nnue.push_after_move(board, m, moved, captured);
        }
        true
    }

    #[inline(always)]
    fn unmake_search_move(&mut self, board: &mut Board, m: Move) {
        board.unmake_move(m);
        #[cfg(feature = "nnue")]
        self.nnue.pop_move();
    }

    #[inline(always)]
    fn is_pondering(&mut self) -> bool {
        if !self.was_pondering {
            return false;
        }
        if let Some(ref pf) = self.limits.ponder_flag
            && pf.load(Ordering::Relaxed)
        {
            return true;
        }
        // Transitioned from `go ponder` to normal search via `ponderhit`:
        // reset clock so the post-ponderhit budget applies cleanly.
        self.was_pondering = false;
        self.start_time = Instant::now();
        false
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
            if !self.limits.infinite
                && !self.is_pondering()
                && (self.nodes >= self.limits.max_nodes
                    || self.start_time.elapsed().as_millis() >= self.limits.hard_time_ms)
            {
                self.stop_flag = true;
                return true;
            }
        }
        false
    }

    #[inline(always)]
    fn draw_score(&self, board: &Board, ply: usize) -> i32 {
        // Dynamic contempt: aggressive anti-draw in opening/middlegame (punishes weaker/ML bots),
        // tapering cleanly to 0 in late endgames (prevents over-pressing into losses vs strong C++ engines!)
        let pieces = board.occ().count_ones() as i32;
        let scaled_contempt = if pieces <= 10 {
            0
        } else if pieces >= 22 {
            self.contempt
        } else {
            (self.contempt * (pieces - 10)) / 12
        };
        if ply % 2 == 0 {
            -scaled_contempt
        } else {
            scaled_contempt
        }
    }

    #[inline]
    fn update_history(&mut self, side: usize, m: Move, bonus: i32) {
        let entry = &mut self.history[side][m.from_sq()][m.to_sq()];
        let clamped = bonus.clamp(-HISTORY_MAX, HISTORY_MAX);
        *entry += clamped - (*entry * clamped.abs()) / HISTORY_MAX;
    }

    #[inline]
    fn update_conthist(&mut self, ply: usize, _piece: Piece, to: usize, bonus: i32) {
        let clamped = bonus.clamp(-HISTORY_MAX, HISTORY_MAX);
        if ply >= 1 {
            let pp = self.move_piece_stack[ply - 1];
            if pp != Piece::None {
                let pt = self.move_to_stack[ply - 1];
                let entry = &mut self.conthist1[pp.index()][pt][to];
                let v = *entry as i32;
                *entry = (v + clamped - (v * clamped.abs()) / HISTORY_MAX)
                    .clamp(-HISTORY_MAX, HISTORY_MAX) as i16;
            }
        }
    }

    #[inline]
    fn get_conthist(&self, ply: usize, _piece: Piece, to: usize) -> i32 {
        if ply >= 1 {
            let pp = self.move_piece_stack[ply - 1];
            if pp != Piece::None {
                return self.conthist1[pp.index()][self.move_to_stack[ply - 1]][to] as i32;
            }
        }
        0
    }

    #[inline]
    fn update_pawn_hist(&mut self, board: &Board, piece: Piece, to: usize, bonus: i32) {
        if piece == Piece::None {
            return;
        }
        let clamped = bonus.clamp(-HISTORY_MAX, HISTORY_MAX);
        let entry = &mut self.pawn_hist[(board.pawn_hash as usize) & PAWN_HIST_MASK][piece.index()][to];
        let v = *entry as i32;
        *entry = (v + clamped - (v * clamped.abs()) / HISTORY_MAX)
            .clamp(-HISTORY_MAX, HISTORY_MAX) as i16;
    }

    #[inline]
    fn get_pawn_hist(&self, board: &Board, piece: Piece, to: usize) -> i32 {
        if piece == Piece::None {
            return 0;
        }
        self.pawn_hist[(board.pawn_hash as usize) & PAWN_HIST_MASK][piece.index()][to] as i32
    }

    #[inline]
    fn update_cap_history(&mut self, attacker: Piece, to: usize, victim: Piece, bonus: i32) {
        if attacker == Piece::None || victim == Piece::None {
            return;
        }
        let entry = &mut self.cap_history[attacker.index()][to][victim.index()];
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
            return match m.promo_piece() {
                Piece::Queen => 1_500_000,
                Piece::Knight => 750_000,
                Piece::Rook | Piece::Bishop => -100_000,
                _ => -100_000,
            };
        }
        if m.is_capture() {
            let victim = if m.is_ep() {
                Piece::Pawn
            } else {
                board.mailbox[m.to_sq()]
            };
            let attacker = board.mailbox[m.from_sq()];
            let ch = if attacker != Piece::None && victim != Piece::None {
                self.cap_history[attacker.index()][m.to_sq()][victim.index()]
            } else {
                0
            };
            let mvv_lva = SEE_VAL[victim.index()] * 10 - SEE_VAL[attacker.index()];
            if see_ge(board, m, 0) {
                return 1_000_000 + mvv_lva + ch / 8;
            } else {
                return -100_000 + mvv_lva + ch / 8;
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
        let moved = board.mailbox[m.from_sq()];
        self.history[board.side.index()][m.from_sq()][m.to_sq()]
            + self.get_conthist(ply, moved, m.to_sq())
            + self.get_pawn_hist(board, moved, m.to_sq())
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
        tt: &TranspositionTable,
        limits: SearchLimits,
    ) -> SearchResult {
        self.nodes = 0;
        self.seldepth = 0;
        self.start_time = Instant::now();
        self.limits = limits;
        self.stop_flag = false;
        self.was_pondering = self
            .limits
            .ponder_flag
            .as_ref()
            .is_some_and(|pf| pf.load(Ordering::Relaxed));
        self.age_history();
        self.killers = [[Move::NULL; 2]; MAX_PLY];
        self.excluded_move = [Move::NULL; MAX_PLY];
        self.move_piece_stack = [Piece::None; MAX_PLY];
        self.double_exts = [0; MAX_PLY];
        self.nmp_min_ply = 0;
        self.root_move_nodes.fill(0);
        #[cfg(feature = "nnue")]
        self.nnue.refresh(board);

        if self.thread_id == 0 && !self.limits.tt_aged_by_caller {
            tt.new_search();
        }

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
            while self.is_pondering() {
                if let Some(ref ext) = self.ext_stop
                    && ext.load(Ordering::Relaxed)
                {
                    break;
                }
                std::thread::sleep(std::time::Duration::from_millis(1));
            }
            return SearchResult {
                best_move: Move::NULL,
                ponder_move: Move::NULL,
                score: 0,
                depth: 0,
                nodes: 0,
                elapsed_ms: 0,
            };
        }

        let mut best_move = legal_moves.moves[0];
        let mut best_score = 0i32;
        let mut completed_depth = 0i32;

        let max_d = if legal_moves.len == 1
            && !self.limits.infinite
            && !self.was_pondering
            && self.limits.max_depth > 4
        {
            4
        } else {
            self.limits.max_depth.min((MAX_PLY - 2) as i32)
        };

        let mut prev_score = 0i32;
        let mut prev_best_move = Move::NULL;
        let mut stability = 0u32;

        for depth in 1..=max_d {
            if self.thread_id > 0 && depth > 3 && ((depth as usize + self.thread_id) % 4 == 0) {
                continue;
            }

            self.seldepth = 0;
            self.iter_best_move = Move::NULL;
            self.iter_best_score = -INF;

            let score = if depth >= 5 && prev_score.abs() < MATE_THRESHOLD - 100 {
                let mut delta = 14 + ((self.thread_id as i32) * 3) % 10;
                let mut alpha = (prev_score - delta).max(-INF);
                let mut beta = (prev_score + delta).min(INF);
                let mut d = depth;
                loop {
                    let s = self.negamax(board, tt, d, 0, alpha, beta, true, false, Move::NULL);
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
                self.negamax(board, tt, depth, 0, -INF, INF, true, false, Move::NULL)
            };

            if self.stop_flag && depth > 1 {
                // Adopt an already-proven root improvement from the interrupted iteration (B5).
                if !self.iter_best_move.is_null() && self.iter_best_score > best_score {
                    best_move = self.iter_best_move;
                    best_score = self.iter_best_score;
                    if !self.limits.silent && self.thread_id == 0 {
                        let elapsed = self.start_time.elapsed().as_millis();
                        let nps = (self.nodes as u128 * 1000) / elapsed.max(1);
                        println!(
                            "info depth {depth} seldepth {} score cp {best_score} nodes {} nps {nps} hashfull {} time {elapsed} pv {}",
                            self.seldepth,
                            self.nodes,
                            tt.hashfull_permille(),
                            best_move.to_uci()
                        );
                    }
                }
                break;
            }

            if self.pv_len[0] > 0 && !self.pv_table[0][0].is_null() {
                best_move = self.pv_table[0][0];
            }
            if best_move == prev_best_move {
                stability += 1;
            } else {
                stability = 0;
                prev_best_move = best_move;
            }

            let score_drop = prev_score - score;
            best_score = score;
            prev_score = score;
            completed_depth = depth;

            let elapsed = self.start_time.elapsed().as_millis();
            if !self.limits.silent && self.thread_id == 0 {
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

            if !self.limits.infinite
                && !self.is_pondering()
                && !self.limits.fixed_time
                && self.limits.soft_time_ms < u128::MAX
            {
                let bm_idx = (best_move.from_sq() << 6) | best_move.to_sq();
                let bm_frac = if self.nodes > 0 {
                    self.root_move_nodes[bm_idx] as f64 / self.nodes as f64
                } else {
                    0.5
                };
                let mut scale = if depth >= 7 {
                    (1.5 - bm_frac).clamp(0.55, 1.35)
                } else {
                    1.0
                };
                if stability >= 5 && score_drop <= 10 {
                    scale *= 0.85;
                }
                if score_drop >= 35 {
                    scale *= 1.45;
                }
                if score_drop >= 80 {
                    scale *= 1.45;
                }
                let dyn_soft = ((self.limits.soft_time_ms as f64 * scale) as u128)
                    .min(self.limits.hard_time_ms);
                if elapsed >= dyn_soft {
                    break;
                }
            }

            if !self.limits.infinite && !self.is_pondering() && self.nodes >= self.limits.soft_nodes {
                break;
            }

            // Early exit only when WE have a forced win; never stop early while getting mated (B16) or pondering.
            if !self.limits.infinite && !self.is_pondering() && score >= MATE_THRESHOLD && depth >= 6 {
                break;
            }
        }

        // UCI spec: never output bestmove while still pondering; wait for ponderhit or stop.
        while !self.stop_flag && self.is_pondering() {
            if let Some(ref ext) = self.ext_stop
                && ext.load(Ordering::Relaxed)
            {
                self.stop_flag = true;
                break;
            }
            std::thread::sleep(std::time::Duration::from_millis(1));
        }

        // Extract and validate ponder move from PV[1] (or TT fallback after playing best_move).
        let mut ponder_move = Move::NULL;
        if !best_move.is_null() {
            let mut after = board.clone();
            if after.make_move(best_move) {
                let mut cand = if self.pv_len[0] >= 2 && self.pv_table[0][0] == best_move {
                    self.pv_table[0][1]
                } else {
                    Move::NULL
                };
                if cand.is_null()
                    && let Some(entry) = tt.probe(after.hash)
                {
                    cand = entry.best_move;
                }
                if !cand.is_null() {
                    let mut reply_raw = MoveList::new();
                    generate_all(&after, &mut reply_raw);
                    for &rm in reply_raw.as_slice() {
                        if rm == cand && after.make_move(rm) {
                            ponder_move = rm;
                            break;
                        }
                    }
                }
            }
        }

        SearchResult {
            best_move,
            ponder_move,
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
        tt: &TranspositionTable,
        mut depth: i32,
        ply: usize,
        mut alpha: i32,
        beta: i32,
        can_null: bool,
        cut_node: bool,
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
        let excluded = self.excluded_move[ply];

        if !is_root {
            if board.is_draw(ply) {
                return self.draw_score(board, ply);
            }
            let r_alpha = alpha.max(-MATE_SCORE + ply as i32);
            let r_beta = beta.min(MATE_SCORE - ply as i32 - 1);
            if r_alpha >= r_beta {
                return r_alpha;
            }
        }

        if ply >= MAX_PLY - 1 {
            return self.corrected_eval(board, ply);
        }

        let in_check = board.in_check(board.side);
        if in_check {
            depth += 1;
        }

        if depth <= 0 {
            return self.quiesce(board, tt, alpha, beta, ply, false);
        }

        self.nodes += 1;

        // 1. Transposition Table Probe
        let mut tt_move = Move::NULL;
        let mut tt_entry = None;
        if excluded.is_null()
            && let Some(entry) = tt.probe(board.hash)
        {
            tt_move = entry.best_move;
            tt_entry = Some(entry);
            if !is_pv && entry.depth as i32 >= depth {
                let tt_score = score_from_tt(entry.score as i32, ply);
                match entry.bound {
                    BOUND_EXACT => return tt_score,
                    BOUND_LOWER if tt_score >= beta => return tt_score,
                    BOUND_UPPER if tt_score <= alpha => return tt_score,
                    _ => {}
                }
            }
        }

        // Static eval with Pawn Correction History
        let raw_static = if in_check {
            -INF
        } else if let Some(e) = tt_entry
            && e.static_eval != NO_EVAL
        {
            e.static_eval as i32
        } else {
            self.raw_eval(board)
        };
        let static_eval = if in_check {
            -INF
        } else {
            (raw_static + self.corr_delta(board, ply))
                .clamp(-MATE_THRESHOLD + 100, MATE_THRESHOLD - 100)
        };

        self.eval_stack[ply] = static_eval;
        if ply > 0 {
            self.double_exts[ply] = self.double_exts[ply - 1];
        } else {
            self.double_exts[0] = 0;
        }
        let improving = !in_check
            && ply >= 2
            && self.eval_stack[ply - 2] != -INF
            && static_eval > self.eval_stack[ply - 2];

        // 2. Non-PV Pruning Heuristics
        if !is_pv && !in_check && excluded.is_null() {
            // Reverse Futility Pruning
            if depth <= 7 && beta.abs() < MATE_THRESHOLD {
                let margin = 75 * depth - if improving { 24 } else { 0 };
                if static_eval - margin >= beta {
                    return static_eval - margin;
                }
            }

            // Razoring
            if depth <= 2 && static_eval + 240 * depth <= alpha {
                let q = self.quiesce(board, tt, alpha, beta, ply, false);
                if q <= alpha {
                    return q;
                }
            }

            // Null Move Pruning (skip if TT upper bound < beta; verify at depth >= 14)
            let tt_allows_nmp = tt_entry.is_none_or(|e| {
                !(e.bound == BOUND_UPPER && score_from_tt(e.score as i32, ply) < beta)
            });
            if can_null
                && tt_allows_nmp
                && depth >= 3
                && ply >= self.nmp_min_ply
                && static_eval >= beta
                && board.has_non_pawn_material(board.side)
            {
                let r = 3 + depth / 3 + ((static_eval - beta) / 200).min(3);
                let nmp_depth = (depth - 1 - r).max(0);
                self.move_piece_stack[ply] = Piece::None;
                board.make_null_move();
                tt.prefetch(board.hash);
                let score = -self.negamax(
                    board,
                    tt,
                    nmp_depth,
                    ply + 1,
                    -beta,
                    -beta + 1,
                    false,
                    !cut_node,
                    Move::NULL,
                );
                board.unmake_null_move();

                if self.stop_flag {
                    return 0;
                }
                if score >= beta {
                    let ret = if score >= MATE_THRESHOLD { beta } else { score };
                    if depth < 14 || self.nmp_min_ply > 0 {
                        return ret;
                    }
                    self.nmp_min_ply = ply + (3 * nmp_depth as usize) / 4;
                    let v = self.negamax(
                        board,
                        tt,
                        nmp_depth,
                        ply,
                        beta - 1,
                        beta,
                        false,
                        false,
                        prev_move,
                    );
                    self.nmp_min_ply = 0;
                    if self.stop_flag {
                        return 0;
                    }
                    if v >= beta {
                        return ret;
                    }
                }
            }

            // ProbCut
            if depth >= 5 && beta.abs() < MATE_THRESHOLD {
                let pc_beta = (beta + 200).min(MATE_THRESHOLD - 1);
                let pc_depth = depth - 4;
                let mut caps = MoveList::new();
                generate_tactical(board, &mut caps);
                for &cm in caps.as_slice() {
                    if !see_ge(board, cm, pc_beta - static_eval) {
                        continue;
                    }
                    let moved = board.mailbox[cm.from_sq()];
                    if !self.make_search_move(board, cm) {
                        continue;
                    }
                    self.move_piece_stack[ply] = moved;
                    self.move_to_stack[ply] = cm.to_sq();
                    tt.prefetch(board.hash);
                    let pc_in_check = board.in_check(board.side);
                    let mut pc_score = -self.quiesce(board, tt, -pc_beta, -pc_beta + 1, ply + 1, pc_in_check);
                    if pc_score >= pc_beta {
                        pc_score = -self.negamax(
                            board,
                            tt,
                            pc_depth,
                            ply + 1,
                            -pc_beta,
                            -pc_beta + 1,
                            true,
                            !cut_node,
                            cm,
                        );
                    }
                    self.unmake_search_move(board, cm);
                    if self.stop_flag {
                        return 0;
                    }
                    if pc_score >= pc_beta {
                        return pc_score;
                    }
                }
            }
        }

        // Internal Iterative Reductions
        if depth >= 4 && tt_move.is_null() && excluded.is_null() {
            depth -= 1;
        }

        // 3. Move Generation & Ordering
        let mut list = MoveList::new();
        generate_all(board, &mut list);
        let mut scores = [0i32; 256];
        for i in 0..list.len {
            scores[i] = self.score_move(board, list.moves[i], tt_move, ply, prev_move);
        }

        let orig_alpha = alpha;
        let tt_capture = !tt_move.is_null() && tt_move.is_tactical();
        let mut best_score = -INF;
        let mut best_move = Move::NULL;
        let mut legal_count = 0usize;
        let mut quiet_tried = [(Move::NULL, Piece::None); 64];
        let mut quiet_count = 0usize;
        let mut cap_tried = [(Piece::None, 0usize, Piece::None); 32];
        let mut cap_count = 0usize;

        let f_prune_base = !is_pv
            && !in_check
            && depth <= 3
            && alpha.abs() < MATE_THRESHOLD
            && static_eval + 110 * depth <= alpha;

        for i in 0..list.len {
            let m = Self::pick_next(&mut list, &mut scores, i);
            if m == excluded {
                continue;
            }
            let is_quiet = !m.is_tactical();
            let is_queen_promo = m.is_promotion() && m.promo_piece() == Piece::Queen;

            // Main-Search Pruning (LMP, Futility, Quiet & Capture SEE Pruning)
            if legal_count > 0 && best_score > -MATE_THRESHOLD && !in_check {
                if is_quiet {
                    if !is_pv && depth <= 4 {
                        let lmp_limit = (3 + depth as usize * depth as usize)
                            / if improving { 1 } else { 2 };
                        if legal_count >= lmp_limit.max(2) {
                            continue;
                        }
                    }
                    if f_prune_base && scores[i] < 800_000 {
                        continue;
                    }
                    if depth <= 5 && scores[i] < 800_000 && !see_ge(board, m, -60 * depth) {
                        continue;
                    }
                    if !is_pv && depth <= 4 && scores[i] < -2048 * depth {
                        continue;
                    }
                } else if depth <= 5 && !is_queen_promo && !see_ge(board, m, -100 * depth) {
                    continue;
                }
            }

            // Singular Extensions (+ Multi-Cut + Double/Negative Extensions)
            let mut ext = 0;
            if !is_root
                && depth >= 8
                && m == tt_move
                && excluded.is_null()
                && let Some(e) = tt_entry
                && e.depth as i32 >= depth - 3
                && (e.bound == BOUND_LOWER || e.bound == BOUND_EXACT)
            {
                let tt_score = score_from_tt(e.score as i32, ply);
                if tt_score.abs() < MATE_THRESHOLD - 100 {
                    let s_beta = (tt_score - depth * 2).max(-MATE_THRESHOLD + 1);
                    let s_depth = (depth - 1) / 2;
                    self.excluded_move[ply] = m;
                    let s_score = self.negamax(
                        board,
                        tt,
                        s_depth,
                        ply,
                        s_beta - 1,
                        s_beta,
                        true,
                        cut_node,
                        prev_move,
                    );
                    self.excluded_move[ply] = Move::NULL;
                    if ply < MAX_PLY {
                        self.pv_len[ply] = 0;
                    }
                    if self.stop_flag {
                        return 0;
                    }
                    if s_score < s_beta {
                        ext = 1;
                        if !is_pv && s_score < s_beta - 25 && self.double_exts[ply] < 6 {
                            ext = 2;
                            self.double_exts[ply] += 1;
                        }
                    } else if s_beta >= beta {
                        // Multi-cut: multiple moves beat beta
                        return s_beta;
                    } else if tt_score >= beta {
                        ext = -1;
                    }
                }
            }

            let attacker = board.mailbox[m.from_sq()];
            let victim = if m.is_ep() {
                Piece::Pawn
            } else {
                board.mailbox[m.to_sq()]
            };
            // Pre-compute quiet LMR history BEFORE make_search_move so pawn_hash & side match (L4).
            let quiet_lmr_hist = if is_quiet {
                self.history[board.side.index()][m.from_sq()][m.to_sq()]
                    + self.get_conthist(ply, attacker, m.to_sq())
                    + self.get_pawn_hist(board, attacker, m.to_sq())
            } else {
                0
            };

            if !self.make_search_move(board, m) {
                continue;
            }
            self.move_piece_stack[ply] = attacker;
            self.move_to_stack[ply] = m.to_sq();
            tt.prefetch(board.hash);
            legal_count += 1;

            let nodes_before = self.nodes;
            let gives_check = board.in_check(board.side);
            let new_depth = (depth - 1 + ext).max(0);
            let mut score;

            if legal_count == 1 {
                score = -self.negamax(
                    board,
                    tt,
                    new_depth,
                    ply + 1,
                    -beta,
                    -alpha,
                    true,
                    if is_pv { false } else { !cut_node },
                    m,
                );
            } else {
                let mut r = 0;
                let lmr_eligible = is_quiet || (m.is_promotion() && !is_queen_promo && !m.is_capture());
                if depth >= 3 && legal_count >= 3 && lmr_eligible && !in_check && !gives_check {
                    r = lmr_reduction(depth, legal_count);
                    if is_pv {
                        r -= 1;
                    } else if cut_node {
                        r += 1;
                    }
                    if improving {
                        r -= 1;
                    }
                    if tt_capture {
                        r += 1;
                    }
                    if scores[i] >= 800_000 {
                        r -= 1;
                    }
                    r -= (quiet_lmr_hist / 6000).clamp(-2, 2);
                    r = r.clamp(0, new_depth.saturating_sub(1));
                }

                score = -self.negamax(
                    board,
                    tt,
                    new_depth - r,
                    ply + 1,
                    -alpha - 1,
                    -alpha,
                    true,
                    true,
                    m,
                );

                if score > alpha && r > 0 {
                    let do_deeper = score > best_score + 40 + 2 * new_depth;
                    let do_shallower = score < best_score + new_depth;
                    let research_depth = (new_depth + do_deeper as i32 - do_shallower as i32).max(1);
                    score = -self.negamax(
                        board,
                        tt,
                        research_depth,
                        ply + 1,
                        -alpha - 1,
                        -alpha,
                        true,
                        !cut_node,
                        m,
                    );
                }

                if score > alpha && score < beta {
                    score = -self.negamax(board, tt, new_depth, ply + 1, -beta, -alpha, true, false, m);
                }
            }

            self.unmake_search_move(board, m);

            if is_root {
                let idx = (m.from_sq() << 6) | m.to_sq();
                self.root_move_nodes[idx] += self.nodes - nodes_before;
            }

            if self.stop_flag {
                return 0;
            }

            if score > best_score {
                best_score = score;
                best_move = m;

                if score > alpha {
                    alpha = score;
                    if is_root {
                        self.iter_best_move = m;
                        self.iter_best_score = score;
                    }

                    if ply < MAX_PLY - 1 {
                        self.pv_table[ply][0] = m;
                        let child_len = self.pv_len[ply + 1].min(MAX_PLY - ply - 2);
                        for k in 0..child_len {
                            self.pv_table[ply][k + 1] = self.pv_table[ply + 1][k];
                        }
                        self.pv_len[ply] = child_len + 1;
                    }

                    if alpha >= beta {
                        let bonus = (300 * depth - 250).clamp(0, 2400);
                        if is_quiet {
                            if ply < MAX_PLY && self.killers[ply][0] != m {
                                self.killers[ply][1] = self.killers[ply][0];
                                self.killers[ply][0] = m;
                            }
                            if !prev_move.is_null() {
                                self.countermoves[prev_move.from_sq()][prev_move.to_sq()] = m;
                            }
                            let side = board.side.index();
                            self.update_history(side, m, bonus);
                            self.update_conthist(ply, attacker, m.to_sq(), bonus);
                            self.update_pawn_hist(board, attacker, m.to_sq(), bonus);
                            for &(qm, qp) in &quiet_tried[..quiet_count] {
                                self.update_history(side, qm, -bonus);
                                self.update_conthist(ply, qp, qm.to_sq(), -bonus);
                                self.update_pawn_hist(board, qp, qm.to_sq(), -bonus);
                            }
                        } else if m.is_capture() {
                            self.update_cap_history(attacker, m.to_sq(), victim, bonus);
                            for &(ca, ct, cv) in &cap_tried[..cap_count] {
                                self.update_cap_history(ca, ct, cv, -bonus);
                            }
                        }
                        break;
                    }
                }
            }

            if is_quiet && quiet_count < 64 {
                quiet_tried[quiet_count] = (m, attacker);
                quiet_count += 1;
            } else if m.is_capture() && cap_count < 32 {
                cap_tried[cap_count] = (attacker, m.to_sq(), victim);
                cap_count += 1;
            }
        }

        if legal_count == 0 {
            return if !excluded.is_null() {
                alpha
            } else if in_check {
                -MATE_SCORE + ply as i32
            } else {
                self.draw_score(board, ply)
            };
        }

        if excluded.is_null() {
            let bound = if best_score >= beta {
                BOUND_LOWER
            } else if best_score > orig_alpha {
                BOUND_EXACT
            } else {
                BOUND_UPPER
            };

            // Update Pawn Correction History when static eval meaningfully disagrees with quiet search result
            if !in_check
                && best_score.abs() < MATE_THRESHOLD - 100
                && (best_move.is_null() || !best_move.is_tactical())
                && !(bound == BOUND_LOWER && best_score <= static_eval)
                && !(bound == BOUND_UPPER && best_score >= static_eval)
            {
                self.update_corr_hist(board, ply, best_score - static_eval, depth);
            }

            tt.store(
                board.hash,
                best_move,
                best_score,
                if in_check { NO_EVAL as i32 } else { raw_static },
                depth,
                bound,
                ply,
            );
        }

        best_score
    }

    fn quiesce(
        &mut self,
        board: &mut Board,
        tt: &TranspositionTable,
        mut alpha: i32,
        beta: i32,
        ply: usize,
        in_check: bool,
    ) -> i32 {
        if ply > self.seldepth {
            self.seldepth = ply;
        }
        if self.check_limits() {
            return 0;
        }
        self.nodes += 1;

        let is_pv = beta - alpha > 1;
        let mut tt_move = Move::NULL;
        let mut tt_eval = None;
        if let Some(entry) = tt.probe(board.hash) {
            tt_move = entry.best_move;
            if entry.static_eval != NO_EVAL {
                tt_eval = Some(entry.static_eval as i32);
            }
            if !is_pv {
                let tt_score = score_from_tt(entry.score as i32, ply);
                match entry.bound {
                    BOUND_EXACT => return tt_score,
                    BOUND_LOWER if tt_score >= beta => return tt_score,
                    BOUND_UPPER if tt_score <= alpha => return tt_score,
                    _ => {}
                }
            }
        }

        if ply >= MAX_PLY - 1 {
            return if in_check { 0 } else { self.corrected_eval(board, ply) };
        }

        let orig_alpha = alpha;
        let (raw_eval, stand_pat, mut best_score) = if in_check {
            (NO_EVAL as i32, -INF, -INF)
        } else {
            let re = tt_eval.unwrap_or_else(|| self.raw_eval(board));
            let sp = (re + self.corr_delta(board, ply))
                .clamp(-MATE_THRESHOLD + 100, MATE_THRESHOLD - 100);
            if sp >= beta {
                return sp;
            }
            if sp > alpha {
                alpha = sp;
            }
            (re, sp, sp)
        };

        let mut list = MoveList::new();
        if in_check {
            generate_all(board, &mut list);
        } else {
            generate_tactical(board, &mut list);
        }

        let mut scores = [0i32; 256];
        for i in 0..list.len {
            let m = list.moves[i];
            if m == tt_move {
                scores[i] = 2_000_000;
            } else if m.is_promotion() {
                scores[i] = 1_000_000;
            } else if m.is_capture() {
                let victim = if m.is_ep() {
                    Piece::Pawn
                } else {
                    board.mailbox[m.to_sq()]
                };
                let attacker = board.mailbox[m.from_sq()];
                scores[i] = 500_000 + SEE_VAL[victim.index()] * 10 - SEE_VAL[attacker.index()];
            } else {
                scores[i] = self.history[board.side.index()][m.from_sq()][m.to_sq()];
            }
        }

        let mut best_move = Move::NULL;
        let mut legal_count = 0usize;

        for i in 0..list.len {
            let m = Self::pick_next(&mut list, &mut scores, i);

            if !in_check && !m.is_promotion() {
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
            } else if in_check
                && legal_count > 0
                && best_score > -MATE_THRESHOLD
                && !m.is_tactical()
                && !see_ge(board, m, -100)
            {
                continue;
            }

            if !self.make_search_move(board, m) {
                continue;
            }
            legal_count += 1;
            tt.prefetch(board.hash);
            let child_in_check = board.in_check(board.side);
            let score = -self.quiesce(board, tt, -beta, -alpha, ply + 1, child_in_check);
            self.unmake_search_move(board, m);

            if self.stop_flag {
                return 0;
            }
            if score > best_score {
                best_score = score;
                best_move = m;
                if score > alpha {
                    alpha = score;
                    if score >= beta {
                        break;
                    }
                }
            }
        }

        if in_check && legal_count == 0 {
            return -MATE_SCORE + ply as i32;
        }

        let bound = if best_score >= beta {
            BOUND_LOWER
        } else if best_score > orig_alpha {
            BOUND_EXACT
        } else {
            BOUND_UPPER
        };
        tt.store(board.hash, best_move, best_score, raw_eval, 0, bound, ply);

        best_score
    }
}

/// Lazy SMP multi-threaded search sharing a single lock-free Transposition Table.
/// Reuses persistent helper `Searcher` instances across moves to preserve warm history,
/// continuation history, correction history, and Finny tables.
pub fn search_smp(
    main_searcher: &mut Searcher,
    helpers: &mut Vec<Searcher>,
    board: &mut Board,
    tt: &TranspositionTable,
    limits: SearchLimits,
    threads: usize,
    stop_flag: &Arc<AtomicBool>,
) -> SearchResult {
    if threads <= 1 {
        return main_searcher.search(board, tt, limits);
    }

    let need = threads - 1;
    let contempt = main_searcher.contempt;
    let nnue_blend = main_searcher.nnue_blend;
    while helpers.len() < need {
        let tid = helpers.len() + 1;
        let mut h = Searcher::new(contempt);
        h.thread_id = tid;
        h.set_external_stop(stop_flag.clone());
        helpers.push(h);
    }
    helpers.truncate(need);
    for (idx, h) in helpers.iter_mut().enumerate() {
        h.thread_id = idx + 1;
        h.contempt = contempt;
        h.nnue_blend = nnue_blend;
        h.set_external_stop(stop_flag.clone());
    }

    // Age TT before spawning helper threads so their first stores use the new generation (B17).
    tt.new_search();
    let mut main_limits = limits.clone();
    main_limits.tt_aged_by_caller = true;

    let main_result = std::thread::scope(|scope| {
        for helper in helpers.iter_mut() {
            let mut b_clone = board.clone();
            let mut h_limits = limits.clone();
            h_limits.silent = true;
            h_limits.infinite = true;
            h_limits.ponder_flag = None;
            h_limits.tt_aged_by_caller = true;
            h_limits.max_depth = (MAX_PLY - 2) as i32;
            h_limits.soft_time_ms = u128::MAX;
            h_limits.hard_time_ms = u128::MAX;
            h_limits.max_nodes = u64::MAX;
            h_limits.soft_nodes = u64::MAX;
            scope.spawn(move || {
                helper.search(&mut b_clone, tt, h_limits);
            });
        }

        let res = main_searcher.search(board, tt, main_limits);
        stop_flag.store(true, Ordering::Release);
        res
    });

    stop_flag.store(false, Ordering::Release);
    main_result
}
