//! Ultra-fast multi-threaded pure-Rust sparse AdamW trainer for Spike's
//! King-Bucketed Horizontal-Mirrored NNUE: (768 * KB -> 512)x2 -> 8 Output Buckets (SCReLU).
//!
//! Exports `SPK2` format (with 16-byte header) for `king_buckets=4` (or `1`),
//! zero Python / PyTorch / GPU dependencies, ~400k-650k positions/sec on 24 CPU threads.

use crate::board::Board;
use crate::nnue::{
    BASE_INPUT_SIZE, HIDDEN_SIZE, OUTPUT_BUCKETS, QA, QB, SCALE, SPK2_MAGIC, feature_index,
    king_bucket_and_mirror, output_bucket,
};
use crate::types::{Color, pop_lsb};
use std::fs::File;
use std::io::{BufRead, BufReader, BufWriter, Seek, SeekFrom, Write};
use std::time::Instant;

const MAX_ACTIVE: usize = 32;
const WEIGHT_CLAMP: f32 = 1.98;

#[derive(Clone)]
struct Sample {
    us: [u16; MAX_ACTIVE],
    them: [u16; MAX_ACTIVE],
    n_feats: u8,
    bucket: u8,
    target: f32,
}

#[inline(always)]
fn sigmoid(x: f32) -> f32 {
    1.0 / (1.0 + (-x).exp())
}

fn parse_line(line: &str, wdl_weight: f32, king_buckets: usize) -> Option<Sample> {
    let mut parts = line.split('|');
    let fen = parts.next()?.trim();
    let cp: f32 = parts.next()?.trim().parse().ok()?;
    let wdl: f32 = parts.next()?.trim().parse().ok()?;

    let board = Board::from_fen(fen).ok()?;
    let stm = board.side.index();
    let mut cp_stm = cp;
    let mut wdl_stm = wdl;
    if board.side == Color::Black {
        cp_stm = -cp_stm;
        wdl_stm = 1.0 - wdl_stm;
    }

    let us_color = board.side;
    let them_color = us_color.flip();
    let (us_kb, us_m) = king_bucket_and_mirror(stm, board.king_sq(us_color), king_buckets);
    let (th_kb, th_m) = king_bucket_and_mirror(1 - stm, board.king_sq(them_color), king_buckets);

    let mut us = [0u16; MAX_ACTIVE];
    let mut them = [0u16; MAX_ACTIVE];
    let mut n = 0usize;

    for c in 0..2 {
        for p in 0..6 {
            let mut bb = board.pieces[p] & board.colors[c];
            while bb != 0 && n < MAX_ACTIVE {
                let sq = pop_lsb(&mut bb);
                us[n] = feature_index(stm, us_kb, us_m, c, p, sq) as u16;
                them[n] = feature_index(1 - stm, th_kb, th_m, c, p, sq) as u16;
                n += 1;
            }
        }
    }
    if n < 2 {
        return None;
    }

    let bucket = output_bucket(n as u32) as u8;
    let eval_prob = sigmoid(cp_stm / (SCALE as f32));
    let target = (1.0 - wdl_weight) * eval_prob + wdl_weight * wdl_stm;

    Some(Sample {
        us,
        them,
        n_feats: n as u8,
        bucket,
        target,
    })
}

struct Weights {
    king_buckets: usize,
    ft_w: Vec<f32>,  // (king_buckets * 768) * HIDDEN_SIZE
    ft_b: Vec<f32>,  // HIDDEN_SIZE
    out_w: Vec<f32>, // OUTPUT_BUCKETS * 2 * HIDDEN_SIZE
    out_b: Vec<f32>, // OUTPUT_BUCKETS
}

struct Grads {
    ft_w: Vec<f32>,
    ft_b: Vec<f32>,
    out_w: Vec<f32>,
    out_b: Vec<f32>,
    loss: f64,
    count: usize,
}

impl Grads {
    fn new(input_size: usize) -> Self {
        Grads {
            ft_w: vec![0.0; input_size * HIDDEN_SIZE],
            ft_b: vec![0.0; HIDDEN_SIZE],
            out_w: vec![0.0; OUTPUT_BUCKETS * 2 * HIDDEN_SIZE],
            out_b: vec![0.0; OUTPUT_BUCKETS],
            loss: 0.0,
            count: 0,
        }
    }

    fn zero(&mut self) {
        self.ft_w.fill(0.0);
        self.ft_b.fill(0.0);
        self.out_w.fill(0.0);
        self.out_b.fill(0.0);
        self.loss = 0.0;
        self.count = 0;
    }
}

struct AdamState {
    m: Vec<f32>,
    v: Vec<f32>,
}

impl AdamState {
    fn new(len: usize) -> Self {
        AdamState {
            m: vec![0.0; len],
            v: vec![0.0; len],
        }
    }

    #[allow(clippy::too_many_arguments)]
    fn step(
        &mut self,
        params: &mut [f32],
        grads: &[f32],
        inv_batch: f32,
        lr: f32,
        wd: f32,
        bc1: f32,
        bc2: f32,
        clamp: f32,
    ) {
        const B1: f32 = 0.9;
        const B2: f32 = 0.999;
        const EPS: f32 = 1e-8;
        for i in 0..params.len() {
            let g = grads[i] * inv_batch;
            let m = B1 * self.m[i] + (1.0 - B1) * g;
            let v = B2 * self.v[i] + (1.0 - B2) * g * g;
            self.m[i] = m;
            self.v[i] = v;
            let mh = m / bc1;
            let vh = v / bc2;
            let mut p = params[i] * (1.0 - lr * wd) - lr * mh / (vh.sqrt() + EPS);
            if clamp > 0.0 {
                p = p.clamp(-clamp, clamp);
            }
            params[i] = p;
        }
    }
}

fn eval_and_accum_chunk(samples: &[Sample], w: &Weights, g: &mut Grads, compute_grad: bool) {
    let mut us_h = [0.0f32; HIDDEN_SIZE];
    let mut th_h = [0.0f32; HIDDEN_SIZE];
    let mut us_a = [0.0f32; HIDDEN_SIZE];
    let mut th_a = [0.0f32; HIDDEN_SIZE];

    for s in samples {
        let nf = s.n_feats as usize;
        us_h.copy_from_slice(&w.ft_b);
        th_h.copy_from_slice(&w.ft_b);

        for k in 0..nf {
            let ui = s.us[k] as usize * HIDDEN_SIZE;
            let ti = s.them[k] as usize * HIDDEN_SIZE;
            let uw = &w.ft_w[ui..ui + HIDDEN_SIZE];
            let tw = &w.ft_w[ti..ti + HIDDEN_SIZE];
            for j in 0..HIDDEN_SIZE {
                us_h[j] += uw[j];
                th_h[j] += tw[j];
            }
        }

        let b = s.bucket as usize;
        let ow_base = b * 2 * HIDDEN_SIZE;
        let ow_us = &w.out_w[ow_base..ow_base + HIDDEN_SIZE];
        let ow_th = &w.out_w[ow_base + HIDDEN_SIZE..ow_base + 2 * HIDDEN_SIZE];

        let mut logit = w.out_b[b];
        for j in 0..HIDDEN_SIZE {
            let cu = us_h[j].clamp(0.0, 1.0);
            let ct = th_h[j].clamp(0.0, 1.0);
            us_a[j] = cu;
            th_a[j] = ct;
            logit += (cu * cu) * ow_us[j] + (ct * ct) * ow_th[j];
        }

        let pred = sigmoid(logit);
        let diff = pred - s.target;
        g.loss += (diff * diff) as f64;
        g.count += 1;

        if !compute_grad {
            continue;
        }

        let d_logit = 2.0 * diff * pred * (1.0 - pred);
        g.out_b[b] += d_logit;

        let gow_us = &mut g.out_w[ow_base..ow_base + HIDDEN_SIZE];
        let mut d_us = [0.0f32; HIDDEN_SIZE];
        let mut d_th = [0.0f32; HIDDEN_SIZE];

        for j in 0..HIDDEN_SIZE {
            let cu = us_a[j];
            gow_us[j] += d_logit * (cu * cu);
            d_us[j] = if us_h[j] > 0.0 && us_h[j] < 1.0 {
                d_logit * ow_us[j] * 2.0 * cu
            } else {
                0.0
            };
        }
        let gow_th = &mut g.out_w[ow_base + HIDDEN_SIZE..ow_base + 2 * HIDDEN_SIZE];
        for j in 0..HIDDEN_SIZE {
            let ct = th_a[j];
            gow_th[j] += d_logit * (ct * ct);
            d_th[j] = if th_h[j] > 0.0 && th_h[j] < 1.0 {
                d_logit * ow_th[j] * 2.0 * ct
            } else {
                0.0
            };
        }

        for j in 0..HIDDEN_SIZE {
            g.ft_b[j] += d_us[j] + d_th[j];
        }

        for k in 0..nf {
            let ui = s.us[k] as usize * HIDDEN_SIZE;
            let gu = &mut g.ft_w[ui..ui + HIDDEN_SIZE];
            for j in 0..HIDDEN_SIZE {
                gu[j] += d_us[j];
            }
            let ti = s.them[k] as usize * HIDDEN_SIZE;
            let gt = &mut g.ft_w[ti..ti + HIDDEN_SIZE];
            for j in 0..HIDDEN_SIZE {
                gt[j] += d_th[j];
            }
        }
    }
}

fn export_quantized(w: &Weights, out_path: &str) {
    let f = File::create(out_path).expect("failed to create output .nnue file");
    let mut bw = BufWriter::new(f);

    if w.king_buckets > 1 {
        bw.write_all(SPK2_MAGIC).expect("write magic");
        bw.write_all(&(w.king_buckets as u16).to_le_bytes()).expect("write kb");
        bw.write_all(&(HIDDEN_SIZE as u16).to_le_bytes()).expect("write hid");
        bw.write_all(&(OUTPUT_BUCKETS as u16).to_le_bytes()).expect("write ob");
        bw.write_all(&[0u8; 6]).expect("write pad");
    }

    let write_i16 = |bw: &mut BufWriter<File>, v: i16| {
        bw.write_all(&v.to_le_bytes()).expect("write i16");
    };

    for &v in &w.ft_w {
        let q = (v * QA as f32).round().clamp(-32767.0, 32767.0) as i16;
        write_i16(&mut bw, q);
    }
    for &v in &w.ft_b {
        let q = (v * QA as f32).round().clamp(-32767.0, 32767.0) as i16;
        write_i16(&mut bw, q);
    }
    for b in 0..OUTPUT_BUCKETS {
        let base = b * 2 * HIDDEN_SIZE;
        for j in 0..(2 * HIDDEN_SIZE) {
            let q = (w.out_w[base + j] * QB as f32)
                .round()
                .clamp(-128.0, 127.0) as i16;
            write_i16(&mut bw, q);
        }
        let qb = (w.out_b[b] * (QA * QB) as f32)
            .round()
            .clamp(-32767.0, 32767.0) as i16;
        write_i16(&mut bw, qb);
    }
    bw.flush().expect("flush nnue");
    println!(
        "Exported SPK2 NNUE (kb={}, hidden={HIDDEN_SIZE}, out_buckets={OUTPUT_BUCKETS}) -> {out_path}",
        w.king_buckets
    );
}

struct Rng(u64);
impl Rng {
    fn next_u64(&mut self) -> u64 {
        let mut x = self.0;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        self.0 = x;
        x
    }
    fn next_f32(&mut self) -> f32 {
        ((self.next_u64() >> 40) as f32) / ((1u32 << 24) as f32)
    }
}

#[allow(clippy::too_many_arguments)]
pub fn run_train(
    data_paths: &[String],
    out_path: &str,
    epochs: usize,
    threads: usize,
    batch_size: usize,
    lr_init: f32,
    wdl_weight: f32,
    king_buckets: usize,
    max_samples: usize,
) {
    let kb = if king_buckets >= 8 {
        8
    } else if king_buckets >= 4 {
        4
    } else {
        1
    };
    let input_size = kb * BASE_INPUT_SIZE;
    let t0 = Instant::now();
    println!(
        "=== Spike Native Rust Sparse NNUE Trainer (768x{kb} -> {HIDDEN_SIZE})x2 -> {OUTPUT_BUCKETS} ==="
    );
    println!(
        "Files: {:?} | epochs={epochs} threads={threads} batch={batch_size} lr={lr_init} wdl={wdl_weight} king_buckets={kb}",
        data_paths
    );

    let mut raw_lines: Vec<String> = Vec::new();
    for path in data_paths {
        let f = File::open(path).unwrap_or_else(|e| panic!("Cannot open {path}: {e}"));
        let br = BufReader::with_capacity(4 << 20, f);
        for line in br.lines() {
            if let Ok(l) = line
                && !l.is_empty()
            {
                raw_lines.push(l);
                if max_samples > 0 && raw_lines.len() >= max_samples {
                    break;
                }
            }
        }
        if max_samples > 0 && raw_lines.len() >= max_samples {
            break;
        }
    }
    println!(
        "Read {} lines in {:.2}s; parsing FENs across {threads} threads...",
        raw_lines.len(),
        t0.elapsed().as_secs_f64()
    );

    let chunk_sz = (raw_lines.len() / threads.max(1)).max(1);
    let mut samples: Vec<Sample> = std::thread::scope(|scope| {
        let mut handles = Vec::new();
        for chunk in raw_lines.chunks(chunk_sz) {
            handles.push(scope.spawn(move || {
                let mut out = Vec::with_capacity(chunk.len());
                for line in chunk {
                    if let Some(s) = parse_line(line, wdl_weight, kb) {
                        out.push(s);
                    }
                }
                out
            }));
        }
        let mut all = Vec::with_capacity(raw_lines.len());
        for h in handles {
            all.extend(h.join().unwrap());
        }
        all
    });
    drop(raw_lines);

    let mut rng = Rng(0xCAFE_BABE_1234_5678);
    for i in (1..samples.len()).rev() {
        let j = (rng.next_u64() as usize) % (i + 1);
        samples.swap(i, j);
    }

    let val_n = (samples.len() / 20).clamp(1000, 100_000).min(samples.len() / 5);
    let val_samples = samples.split_off(samples.len() - val_n);
    let mut train_samples = samples;

    println!(
        "Loaded {} train + {} val samples in {:.2}s",
        train_samples.len(),
        val_samples.len(),
        t0.elapsed().as_secs_f64()
    );

    let ft_scale = (1.0 / 32.0f32).sqrt() * 0.5;
    let out_scale = (1.0 / (2 * HIDDEN_SIZE) as f32).sqrt();
    let mut w = Weights {
        king_buckets: kb,
        ft_w: (0..input_size * HIDDEN_SIZE)
            .map(|_| (rng.next_f32() * 2.0 - 1.0) * ft_scale)
            .collect(),
        ft_b: vec![0.0; HIDDEN_SIZE],
        out_w: (0..OUTPUT_BUCKETS * 2 * HIDDEN_SIZE)
            .map(|_| (rng.next_f32() * 2.0 - 1.0) * out_scale)
            .collect(),
        out_b: vec![0.0; OUTPUT_BUCKETS],
    };

    let mut adam_ft_w = AdamState::new(w.ft_w.len());
    let mut adam_ft_b = AdamState::new(w.ft_b.len());
    let mut adam_out_w = AdamState::new(w.out_w.len());
    let mut adam_out_b = AdamState::new(w.out_b.len());

    let mut worker_grads: Vec<Grads> = (0..threads.max(1)).map(|_| Grads::new(input_size)).collect();
    let mut total_grads = Grads::new(input_size);

    let mut step_num = 0usize;
    let total_steps = ((train_samples.len() + batch_size - 1) / batch_size) * epochs;
    let mut best_val = f64::INFINITY;

    for epoch in 1..=epochs {
        let ep_start = Instant::now();
        for i in (1..train_samples.len()).rev() {
            let j = (rng.next_u64() as usize) % (i + 1);
            train_samples.swap(i, j);
        }

        let mut ep_loss = 0.0f64;
        let mut ep_cnt = 0usize;

        for batch in train_samples.chunks(batch_size) {
            step_num += 1;
            let progress = (step_num as f32) / (total_steps.max(1) as f32);
            let lr = lr_init * (0.05 + 0.95 * 0.5 * (1.0 + (std::f32::consts::PI * progress).cos()));

            let sub_sz = (batch.len() + threads.max(1) - 1) / threads.max(1);
            std::thread::scope(|scope| {
                for (wg, sub) in worker_grads.iter_mut().zip(batch.chunks(sub_sz)) {
                    let w_ref = &w;
                    scope.spawn(move || {
                        wg.zero();
                        eval_and_accum_chunk(sub, w_ref, wg, true);
                    });
                }
            });

            total_grads.zero();
            for wg in &worker_grads {
                if wg.count == 0 {
                    continue;
                }
                for i in 0..total_grads.ft_w.len() {
                    total_grads.ft_w[i] += wg.ft_w[i];
                }
                for i in 0..total_grads.ft_b.len() {
                    total_grads.ft_b[i] += wg.ft_b[i];
                }
                for i in 0..total_grads.out_w.len() {
                    total_grads.out_w[i] += wg.out_w[i];
                }
                for i in 0..total_grads.out_b.len() {
                    total_grads.out_b[i] += wg.out_b[i];
                }
                total_grads.loss += wg.loss;
                total_grads.count += wg.count;
            }

            ep_loss += total_grads.loss;
            ep_cnt += total_grads.count;

            let inv_b = 1.0 / (total_grads.count.max(1) as f32);
            let bc1 = 1.0 - 0.9f32.powi(step_num as i32);
            let bc2 = 1.0 - 0.999f32.powi(step_num as i32);

            adam_ft_w.step(&mut w.ft_w, &total_grads.ft_w, inv_b, lr, 0.0, bc1, bc2, WEIGHT_CLAMP);
            adam_ft_b.step(&mut w.ft_b, &total_grads.ft_b, inv_b, lr, 0.0, bc1, bc2, WEIGHT_CLAMP);
            adam_out_w.step(&mut w.out_w, &total_grads.out_w, inv_b, lr, 0.0, bc1, bc2, WEIGHT_CLAMP);
            adam_out_b.step(&mut w.out_b, &total_grads.out_b, inv_b, lr, 0.0, bc1, bc2, 0.0);
        }

        let val_sub = (val_samples.len() + threads.max(1) - 1) / threads.max(1);
        std::thread::scope(|scope| {
            for (wg, sub) in worker_grads.iter_mut().zip(val_samples.chunks(val_sub)) {
                let w_ref = &w;
                scope.spawn(move || {
                    wg.zero();
                    eval_and_accum_chunk(sub, w_ref, wg, false);
                });
            }
        });
        let val_loss: f64 = worker_grads.iter().map(|g| g.loss).sum();
        let val_cnt: usize = worker_grads.iter().map(|g| g.count).sum();
        let val_mse = val_loss / val_cnt.max(1) as f64;
        let train_mse = ep_loss / ep_cnt.max(1) as f64;
        let dt = ep_start.elapsed().as_secs_f64();
        let pos_s = (ep_cnt as f64) / dt.max(1e-6);

        let star = if val_mse < best_val {
            best_val = val_mse;
            export_quantized(&w, out_path);
            " *BEST*"
        } else {
            ""
        };
        println!(
            "Epoch {epoch:02}/{epochs} | train_mse={train_mse:.6} | val_mse={val_mse:.6} | {dt:.1}s ({pos_s:.0} pos/s){star}"
        );
    }

    println!(
        "Training complete in {:.1}s | best_val_mse={best_val:.6} -> {out_path}",
        t0.elapsed().as_secs_f64()
    );
}

const SPKD_MAGIC: &[u8; 4] = b"SPKD";
const SPKD_RECORD_BYTES: usize = 72;

fn pack_line(line: &str) -> Option<[u8; SPKD_RECORD_BYTES]> {
    let mut parts = line.split('|');
    let fen = parts.next()?.trim();
    let cp_f: f32 = parts.next()?.trim().parse().ok()?;
    let wdl_f: f32 = parts.next()?.trim().parse().ok()?;

    let board = Board::from_fen(fen).ok()?;
    let mut rec = [0u8; SPKD_RECORD_BYTES];
    rec[32..64].fill(255u8);

    let mut n = 0usize;
    for c in 0..2 {
        for p in 0..6 {
            let mut bb = board.pieces[p] & board.colors[c];
            while bb != 0 && n < 32 {
                let sq = pop_lsb(&mut bb) as u8;
                rec[n] = sq;
                rec[32 + n] = (c * 6 + p) as u8;
                n += 1;
            }
        }
    }
    if n < 2 {
        return None;
    }

    let wdl_x2 = if wdl_f >= 0.75 {
        2u8
    } else if wdl_f <= 0.25 {
        0u8
    } else {
        1u8
    };
    let cp_i16 = cp_f.round().clamp(-30000.0, 30000.0) as i16;

    rec[64] = n as u8;
    rec[65] = board.side.index() as u8;
    rec[66] = board.king_sq(Color::White) as u8;
    rec[67] = board.king_sq(Color::Black) as u8;
    rec[68] = wdl_x2;
    rec[69] = 0;
    rec[70..72].copy_from_slice(&cp_i16.to_le_bytes());
    Some(rec)
}

/// Stream-pack text datagen FEN files into architecture-independent 72-byte `SPKD` v1 binary records
/// for ultra-fast GPU training on Colab / Kaggle (supports kb=1/4/8, hidden=512/768/1024, any WDL).
pub fn run_pack_data(data_paths: &[String], out_path: &str, threads: usize, max_samples: usize) {
    let t0 = Instant::now();
    if let Some(parent) = std::path::Path::new(out_path).parent()
        && !parent.as_os_str().is_empty()
    {
        std::fs::create_dir_all(parent).expect("failed to create output directory");
    }
    let file = File::create(out_path).unwrap_or_else(|e| panic!("Cannot create {out_path}: {e}"));
    let mut writer = BufWriter::with_capacity(8 << 20, file);

    // Reserve 16-byte header
    let mut hdr = [0u8; 16];
    hdr[0..4].copy_from_slice(SPKD_MAGIC);
    hdr[4..6].copy_from_slice(&1u16.to_le_bytes());
    hdr[6..8].copy_from_slice(&(SPKD_RECORD_BYTES as u16).to_le_bytes());
    writer.write_all(&hdr).expect("write SPKD header");

    let mut total_written: u64 = 0;
    let mut buf_lines: Vec<String> = Vec::with_capacity(500_000);
    let threads = threads.max(1);

    let flush_chunk = |lines: &mut Vec<String>,
                       writer: &mut BufWriter<File>,
                       total_written: &mut u64| {
        if lines.is_empty() {
            return;
        }
        let chunk_sz = (lines.len() + threads - 1) / threads;
        let parts: Vec<Vec<u8>> = std::thread::scope(|scope| {
            let mut handles = Vec::new();
            for ch in lines.chunks(chunk_sz) {
                handles.push(scope.spawn(move || {
                    let mut out = Vec::with_capacity(ch.len() * SPKD_RECORD_BYTES);
                    for l in ch {
                        if let Some(rec) = pack_line(l) {
                            out.extend_from_slice(&rec);
                        }
                    }
                    out
                }));
            }
            handles.into_iter().map(|h| h.join().unwrap()).collect()
        });
        for p in parts {
            *total_written += (p.len() / SPKD_RECORD_BYTES) as u64;
            writer.write_all(&p).expect("write SPKD records");
        }
        lines.clear();
    };

    for path in data_paths {
        let f = File::open(path).unwrap_or_else(|e| panic!("Cannot open {path}: {e}"));
        let br = BufReader::with_capacity(4 << 20, f);
        for line in br.lines() {
            if let Ok(l) = line
                && !l.is_empty()
            {
                buf_lines.push(l);
                if buf_lines.len() >= 500_000 {
                    flush_chunk(&mut buf_lines, &mut writer, &mut total_written);
                    if max_samples > 0 && total_written as usize >= max_samples {
                        break;
                    }
                }
            }
        }
        if max_samples > 0 && total_written as usize >= max_samples {
            break;
        }
    }
    flush_chunk(&mut buf_lines, &mut writer, &mut total_written);

    writer.flush().expect("flush SPKD");
    let mut file = writer.into_inner().expect("unwrap SPKD file");
    file.seek(SeekFrom::Start(8)).expect("seek SPKD count");
    file.write_all(&total_written.to_le_bytes())
        .expect("patch SPKD count");
    file.flush().expect("final flush SPKD");

    let mb = (16 + total_written * SPKD_RECORD_BYTES as u64) as f64 / (1024.0 * 1024.0);
    println!(
        "Packed {total_written} SPKD records ({mb:.1} MiB) in {:.2}s ({:.0} pos/s) -> {out_path}",
        t0.elapsed().as_secs_f64(),
        total_written as f64 / t0.elapsed().as_secs_f64().max(1e-6)
    );
}
