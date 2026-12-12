mod attacks;
mod board;
mod book;
mod bookgen;
mod datagen;
mod eval;
mod movegen;
#[cfg(feature = "nnue")]
mod nnue;
mod search;
#[cfg(feature = "nnue")]
mod trainer;
mod tt;
mod types;
mod uci;
mod zobrist;

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.len() > 1 {
        match args[1].as_str() {
            "bench" => {
                let depth = args.get(2).and_then(|s| s.parse().ok()).unwrap_or(10);
                uci::run_bench(depth);
                return;
            }
            "perft-suite" => {
                let ok = uci::run_perft_suite();
                if !ok {
                    std::process::exit(1);
                }
                return;
            }
            "datagen" => {
                let mut games = 200usize;
                let mut threads = 4usize;
                let mut nodes = 6000u64;
                let mut seed = 1u64;
                let mut out = "train/data/selfplay.txt".to_string();
                let mut evalfile: Option<String> = None;
                let mut i = 2;
                while i < args.len() {
                    match args[i].as_str() {
                        "--games" if i + 1 < args.len() => {
                            games = args[i + 1].parse().unwrap_or(games);
                            i += 1;
                        }
                        "--threads" if i + 1 < args.len() => {
                            threads = args[i + 1].parse().unwrap_or(threads);
                            i += 1;
                        }
                        "--nodes" if i + 1 < args.len() => {
                            nodes = args[i + 1].parse().unwrap_or(nodes);
                            i += 1;
                        }
                        "--seed" if i + 1 < args.len() => {
                            seed = args[i + 1].parse().unwrap_or(seed);
                            i += 1;
                        }
                        "--out" if i + 1 < args.len() => {
                            out = args[i + 1].clone();
                            i += 1;
                        }
                        "--evalfile" if i + 1 < args.len() => {
                            evalfile = Some(args[i + 1].clone());
                            i += 1;
                        }
                        _ => {}
                    }
                    i += 1;
                }
                #[cfg(feature = "nnue")]
                if let Some(ref ef) = evalfile {
                    nnue::load_from_file(ef).expect("failed to load --evalfile for datagen");
                    println!("Loaded NNUE for datagen: {ef}");
                }
                #[cfg(not(feature = "nnue"))]
                let _ = evalfile;
                datagen::run_datagen(games, threads, nodes, seed, &out);
                return;
            }
            #[cfg(feature = "nnue")]
            "train" => {
                let mut data: Vec<String> = Vec::new();
                let mut out = "spike.nnue".to_string();
                let mut epochs = 20usize;
                let mut threads = 16usize;
                let mut batch = 16384usize;
                let mut lr = 0.002f32;
                let mut wdl = 0.5f32;
                let mut king_buckets = 4usize;
                let mut max_samples = 0usize;
                let mut i = 2;
                while i < args.len() {
                    match args[i].as_str() {
                        "--data" if i + 1 < args.len() => {
                            data.push(args[i + 1].clone());
                            i += 1;
                        }
                        "--out" if i + 1 < args.len() => {
                            out = args[i + 1].clone();
                            i += 1;
                        }
                        "--epochs" if i + 1 < args.len() => {
                            epochs = args[i + 1].parse().unwrap_or(epochs);
                            i += 1;
                        }
                        "--threads" if i + 1 < args.len() => {
                            threads = args[i + 1].parse().unwrap_or(threads);
                            i += 1;
                        }
                        "--batch" if i + 1 < args.len() => {
                            batch = args[i + 1].parse().unwrap_or(batch);
                            i += 1;
                        }
                        "--lr" if i + 1 < args.len() => {
                            lr = args[i + 1].parse().unwrap_or(lr);
                            i += 1;
                        }
                        "--wdl" if i + 1 < args.len() => {
                            wdl = args[i + 1].parse().unwrap_or(wdl);
                            i += 1;
                        }
                        "--king-buckets" if i + 1 < args.len() => {
                            king_buckets = args[i + 1].parse().unwrap_or(king_buckets);
                            i += 1;
                        }
                        "--max-samples" if i + 1 < args.len() => {
                            max_samples = args[i + 1].parse().unwrap_or(max_samples);
                            i += 1;
                        }
                        _ => {}
                    }
                    i += 1;
                }
                if data.is_empty() {
                    eprintln!("Usage: spike train --data <file1> [--data <file2>] --out spike.nnue --epochs 20 --threads 24 --king-buckets 4");
                    std::process::exit(1);
                }
                trainer::run_train(
                    &data,
                    &out,
                    epochs,
                    threads,
                    batch,
                    lr,
                    wdl,
                    king_buckets,
                    max_samples,
                );
                return;
            }
            #[cfg(feature = "nnue")]
            "pack-data" => {
                let mut data: Vec<String> = Vec::new();
                let mut out = "gen3_packed.bin".to_string();
                let mut threads = 16usize;
                let mut max_samples = 0usize;
                let mut i = 2;
                while i < args.len() {
                    match args[i].as_str() {
                        "--data" if i + 1 < args.len() => {
                            data.push(args[i + 1].clone());
                            i += 1;
                        }
                        "--out" if i + 1 < args.len() => {
                            out = args[i + 1].clone();
                            i += 1;
                        }
                        "--threads" if i + 1 < args.len() => {
                            threads = args[i + 1].parse().unwrap_or(threads);
                            i += 1;
                        }
                        "--max-samples" if i + 1 < args.len() => {
                            max_samples = args[i + 1].parse().unwrap_or(max_samples);
                            i += 1;
                        }
                        _ => {}
                    }
                    i += 1;
                }
                if data.is_empty() {
                    eprintln!("Usage: spike pack-data --data <f1> [--data <f2>] --out gen3.bin --threads 24");
                    std::process::exit(1);
                }
                trainer::run_pack_data(&data, &out, threads, max_samples);
                return;
            }
            "build-book" => {
                let mut side = "both".to_string();
                let mut out = "nets/fortress.book".to_string();
                let mut threads = 8usize;
                let mut nodes = 150_000u64;
                let mut opp_nodes = 8_000u64;
                let mut max_ply = 18usize;
                let mut max_entries = 8_000usize;
                let mut hash_mb = 512usize;
                let mut evalfile: Option<String> = None;
                let mut i = 2;
                while i < args.len() {
                    match args[i].as_str() {
                        "--side" if i + 1 < args.len() => {
                            side = args[i + 1].clone();
                            i += 1;
                        }
                        "--out" if i + 1 < args.len() => {
                            out = args[i + 1].clone();
                            i += 1;
                        }
                        "--threads" if i + 1 < args.len() => {
                            threads = args[i + 1].parse().unwrap_or(threads);
                            i += 1;
                        }
                        "--nodes" if i + 1 < args.len() => {
                            nodes = args[i + 1].parse().unwrap_or(nodes);
                            i += 1;
                        }
                        "--opp-nodes" if i + 1 < args.len() => {
                            opp_nodes = args[i + 1].parse().unwrap_or(opp_nodes);
                            i += 1;
                        }
                        "--max-ply" if i + 1 < args.len() => {
                            max_ply = args[i + 1].parse().unwrap_or(max_ply);
                            i += 1;
                        }
                        "--max-entries" if i + 1 < args.len() => {
                            max_entries = args[i + 1].parse().unwrap_or(max_entries);
                            i += 1;
                        }
                        "--hash" if i + 1 < args.len() => {
                            hash_mb = args[i + 1].parse().unwrap_or(hash_mb);
                            i += 1;
                        }
                        "--evalfile" if i + 1 < args.len() => {
                            evalfile = Some(args[i + 1].clone());
                            i += 1;
                        }
                        _ => {}
                    }
                    i += 1;
                }
                #[cfg(feature = "nnue")]
                if let Some(ref ef) = evalfile {
                    nnue::load_from_file(ef).expect("failed to load --evalfile for build-book");
                    println!("Loaded NNUE for build-book: {ef}");
                }
                #[cfg(not(feature = "nnue"))]
                let _ = evalfile;
                bookgen::run_build_book(
                    &side,
                    &out,
                    threads,
                    nodes,
                    opp_nodes,
                    max_ply,
                    max_entries,
                    hash_mb,
                );
                return;
            }
            "merge-book" => {
                let mut inputs: Vec<String> = Vec::new();
                let mut out = "nets/fortress.book".to_string();
                let mut i = 2;
                while i < args.len() {
                    match args[i].as_str() {
                        "--in" if i + 1 < args.len() => {
                            inputs.push(args[i + 1].clone());
                            i += 1;
                        }
                        "--out" if i + 1 < args.len() => {
                            out = args[i + 1].clone();
                            i += 1;
                        }
                        _ => {}
                    }
                    i += 1;
                }
                bookgen::run_merge_book(&inputs, &out);
                return;
            }
            _ => {}
        }
    }
    uci::uci_loop();
}
