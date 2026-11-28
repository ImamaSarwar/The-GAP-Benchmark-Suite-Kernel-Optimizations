#!/usr/bin/env bash
# Reproduces every result in the report, in order:
#   1. generate the GAP graphs (Kron + Urand, scale 18 and 20) with gapbs, if missing
#   2. PageRank: scale 18 (with stress runs) and scale 20
#   3. Connected Components: scale 18 + the two grid graphs
#   4. Triangle Counting: scale 18 (with the gapbs cross-check)
#   5. all tables and plots
# Total time on a 4-core machine: roughly 1.5-2 hours. Each step can also be run on its own.
set -uo pipefail
cd "$(dirname "$0")/.."
make -s || exit 1
for s in 18 20; do
  [ -f data/kron$s.sg ] && [ -f data/urand$s.sg ] || ./scripts/gen_graphs.sh $s
done
TRIALS=10 ./scripts/run_pr.sh
mkdir -p results/pr_scale18 && cp results/pr_*.csv results/pr_scale18/
GRAPHS="data/kron20.sg data/urand20.sg" TRIALS=5 SKIP_STRESS=1 ./scripts/run_pr.sh
# merge the two PageRank runs (the second run moved the first one's files to *.bak.csv)
for f in pr_results pr_trace; do
  tail -n +2 results/pr_scale18/$f.csv >> results/$f.csv
done
cp results/pr_scale18/pr_stress*.csv results/
./scripts/run_cc.sh
./scripts/run_tc.sh
python3 scripts/plot_pr.py && python3 scripts/plot_cc.py && python3 scripts/plot_tc.py
echo "All done: tables in results/, plots in plots/"
