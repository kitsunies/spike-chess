#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
g++ -O2 -std=c++20 -o spike-64k cpp/spike_submit.cpp
echo "built ./spike-64k ($(wc -c < cpp/spike_submit.cpp) bytes of source)"