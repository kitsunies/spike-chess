mod attacks;
mod board;
mod book;
mod eval;
mod movegen;
#[cfg(feature = "nnue")]
mod nnue;
mod search;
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
            _ => {}
        }
    }
    uci::uci_loop();
}
