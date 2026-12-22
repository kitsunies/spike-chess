// Stockfish .binpack -> SPKD v1. Build as src/bin/spkd_convert.rs inside sfbinpack 0.6.5
// (github.com/Disservin/binpack-rust): cargo build --release --bin spkd_convert

use std::env;
use std::fs::File;
use std::io::{self, BufReader, BufWriter, Read, Seek, SeekFrom, Write};
use std::time::Instant;

use sfbinpack::chess::color::Color;
use sfbinpack::chess::coords::Square;
use sfbinpack::chess::piece::Piece;
use sfbinpack::chess::piecetype::PieceType;
use sfbinpack::ChunkReader;

const RECORD: usize = 72;
const BATCH: usize = 8192;

fn usage() -> ! {
    eprintln!("usage: spkd_convert <input.binpack> <output.spkd> [--max N] [--dump-first N] [--keep-all] [--skip N] [--shard K/N] [--filter 33 keep probabilities]; output - streams to stdout");
    std::process::exit(2);
}

// Stockfish win_rate_model: probability of the recorded White-POV result given White-POV cp.
fn result_prob(cp: f64, outcome: u8, ply: f64) -> f64 {
    let m = ply.min(240.0) / 64.0;
    let a = ((-3.68389304 * m + 30.07065921) * m - 60.52878723) * m + 149.53378557;
    let b = (((-2.0181857 * m + 15.85685038) * m - 29.83452023) * m + 47.59078827) * 1.5;
    let x = cp.clamp(-2000.0, 2000.0);
    let (w, l) = (1.0 / (1.0 + ((a - x) / b).exp()), 1.0 / (1.0 + ((a + x) / b).exp()));
    match outcome { 2 => w, 0 => l, _ => 1.0 - w - l }
}

fn main() -> io::Result<()> {
    let args: Vec<String> = env::args().collect();
    if args.len() < 3 { usage(); }
    let input = &args[1];
    let output = &args[2];
    let mut max: u64 = u64::MAX;
    let mut dump_first: u64 = 0;
    let mut keep_all = false;
    let mut skip: u64 = 0;
    let mut skipped: u64 = 0;
    let mut shard: (u64, u64) = (0, 1);
    let mut pc_keep: Vec<f64> = Vec::new();
    let mut i = 3;
    while i < args.len() {
        match args[i].as_str() {
            "--max" => { i += 1; if i >= args.len() { usage(); } max = args[i].parse().unwrap_or_else(|_| usage()); }
            "--keep-all" => keep_all = true,
            // K/N: only read every N-th chunk, so N processes split one file.
            "--shard" => { i += 1; let v: Vec<u64> = args[i].split('/').map(|x| x.parse().unwrap_or_else(|_| usage())).collect(); shard = (v[0], v[1]); }
            // 33 keep probabilities by piece count; also enables the filters of train/filter_spkd.py.
            "--filter" => { i += 1; pc_keep = args[i].split(',').map(|x| x.parse().unwrap_or_else(|_| usage())).collect(); if pc_keep.len() != 33 { usage(); } }
            "--skip" => { i += 1; if i >= args.len() { usage(); } skip = args[i].parse().unwrap_or_else(|_| usage()); }
            "--dump-first" => { i += 1; if i >= args.len() { usage(); } dump_first = args[i].parse().unwrap_or_else(|_| usage()); }
            _ => usage(),
        }
        i += 1;
    }

    let file = File::open(input)?;
    let file_len = file.metadata()?.len();
    let mut reader = BufReader::with_capacity(1 << 20, file);

    // "-" streams headerless records to stdout (for filter_spkd.py - ...).
    let to_stdout = output == "-";
    let mut writer: Box<dyn Write> = if to_stdout {
        Box::new(BufWriter::with_capacity(1 << 20, io::stdout().lock()))
    } else {
        let mut w = BufWriter::with_capacity(1 << 20, File::create(output)?);
        w.write_all(&[0u8; 16])?; // placeholder header, patched at end
        Box::new(w)
    };
    let mut rng: u64 = 0x9E3779B97F4A7C15 ^ (shard.0 + 1).wrapping_mul(0xD1B54A32D192ED03);
    let mut chunk_no: u64 = 0;

    let start = Instant::now();
    let mut count: u64 = 0;
    let mut pos: u64 = 0;
    let mut batch = vec![0u8; RECORD * BATCH];
    let mut batch_n: usize = 0;
    let mut truncated = false;
    let mut done = false;

    let mut chunk: Vec<u8> = Vec::with_capacity(1 << 20);
    loop {
        if done { break; }
        // chunk header: "BINP" + u32 LE size
        let mut hdr = [0u8; 8];
        match reader.read_exact(&mut hdr) {
            Ok(()) => {}
            Err(e) if e.kind() == io::ErrorKind::UnexpectedEof => { truncated = true; break; }
            Err(e) => return Err(e),
        }
        pos += 8;
        if &hdr[0..4] != b"BINP" {
            eprintln!("warning: bad chunk magic at {}, stopping", pos - 8);
            truncated = true;
            break;
        }
        let chunk_size = u32::from_le_bytes(hdr[4..8].try_into().unwrap()) as u64;
        if chunk_size > 100 * 1024 * 1024 {
            eprintln!("warning: implausible chunk size {} at {}, stopping", chunk_size, pos - 8);
            truncated = true;
            break;
        }
        if chunk_size > file_len.saturating_sub(pos) {
            eprintln!("warning: partial trailing chunk (need {}, have {}) skipped gracefully", chunk_size, file_len.saturating_sub(pos));
            truncated = true;
            break;
        }
        chunk_no += 1;
        if (chunk_no - 1) % shard.1 != shard.0 { reader.seek_relative(chunk_size as i64)?; pos += chunk_size; continue; }
        chunk.resize(chunk_size as usize, 0);
        reader.read_exact(&mut chunk)?;
        pos += chunk_size;

        let mut creader = ChunkReader::default();
        while creader.has_next(&chunk) {
            let entry = creader.next(&chunk);
            let p = &entry.pos;
            let stm = p.side_to_move();
            let side: u8 = stm.ordinal(); // 0=white, 1=black
            // VALUE_NONE (32002) marks an unscored position; nnue-pytorch skips it too.
            if entry.score == 32002 { continue; }
            // Stockfish random_fen_skipping: keep 1 in (skip + 1), spread over the whole file.
            if skip > 0 {
                rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
                if rng % (skip + 1) != 0 { continue; }
            }
            // Stockfish's default `filtered`: skip in-check and capture-best-move positions.
            let target = p.piece_at(entry.mv.to());
            if !keep_all && (p.is_checked(stm) || (target != Piece::none() && target.color() != stm)) {
                skipped += 1;
                continue;
            }
            let mut rec = [0u8; RECORD];
            rec[32..64].fill(255);
            let mut n: usize = 0;
            for sq in 0..64u32 {
                let piece: Piece = p.piece_at(Square::new(sq));
                if piece == Piece::none() { continue; }
                let pt = piece.piece_type();
                if pt == PieceType::None { continue; }
                if n < 32 {
                    rec[n] = sq as u8;
                    rec[32 + n] = piece.color().ordinal() * 6 + pt.ordinal();
                }
                n += 1;
            }
            let n_written = n.min(32) as u8;
            rec[64] = n_written;
            rec[65] = side;
            rec[66] = p.king_sq(Color::White).index() as u8;
            rec[67] = p.king_sq(Color::Black).index() as u8;
            // White-POV result x2 (0 B win, 1 draw, 2 W win); entry.result is STM-relative.
            let res_white = if stm == Color::White { entry.result } else { -entry.result };
            rec[68] = (res_white.clamp(-1, 1) + 1) as u8;
            rec[69] = entry.ply.min(255) as u8; // game ply, used by filter_spkd.py early-ply skip
            // Binpack scores are Stockfish internal units (208 = 1 pawn); SPKD stores centipawns.
            let score_stm = (entry.score as i32 * 100 + if entry.score >= 0 { 104 } else { -104 }) / 208;
            let cp_white_raw = if stm == Color::White { score_stm } else { -score_stm };
            let cp_white = cp_white_raw.clamp(-1500, 1500) as i16;

            if !pc_keep.is_empty() {
                let mut u = || { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; (rng >> 11) as f64 / (1u64 << 53) as f64 };
                let (ply, x) = (entry.ply as f64, cp_white as f64);
                let accept = pc_keep[n.min(32)]
                    * ((ply - 18.0) / 14.0).clamp(0.0, 1.0)            // early plies
                    * if x.abs() >= 1000.0 { 0.3 } else { 1.0 }        // decided positions
                    * result_prob(x, rec[68], ply.min(255.0));         // result contradicts the eval
                if u() >= accept { skipped += 1; continue; }
            }

            if count < dump_first {
                let fen = p.fen().unwrap_or_else(|_| String::from("<fen-error>"));
                eprintln!("DUMP {} {} cp_white={}", count, fen, cp_white);
            }

            rec[70..72].copy_from_slice(&cp_white.to_le_bytes());
            batch[batch_n * RECORD..(batch_n + 1) * RECORD].copy_from_slice(&rec);
            batch_n += 1;
            count += 1;
            if batch_n == BATCH {
                writer.write_all(&batch)?;
                batch_n = 0;
            }
            if count >= max {
                done = true;
                break;
            }
            if count % 10_000_000 == 0 {
                let el = start.elapsed().as_secs_f64();
                eprintln!("{} positions {:.1} pos/s", count, count as f64 / el);
            }
        }
    }
    if batch_n > 0 {
        writer.write_all(&batch[..batch_n * RECORD])?;
    }
    writer.flush()?;
    // patch header: <4sHHQ magic SPKD, version 1, width 72, count u64 LE
    let mut hdr = Vec::with_capacity(16);
    hdr.extend_from_slice(b"SPKD");
    hdr.extend_from_slice(&1u16.to_le_bytes());
    hdr.extend_from_slice(&(RECORD as u16).to_le_bytes());
    hdr.extend_from_slice(&count.to_le_bytes());
    drop(writer);
    if !to_stdout {
        let mut f = std::fs::OpenOptions::new().write(true).open(output)?;
        f.seek(SeekFrom::Start(0))?;
        f.write_all(&hdr)?;
    }
    let el = start.elapsed().as_secs_f64();
    eprintln!("done: {} positions ({} skipped in-check/capture) in {:.3}s = {:.0} pos/s (truncated_input={})", count, skipped, el, count as f64 / el.max(1e-9), truncated);
    Ok(())
}
