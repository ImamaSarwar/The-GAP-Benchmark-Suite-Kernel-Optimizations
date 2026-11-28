#!/usr/bin/env bash
# Generates the GAP synthetic graphs with the official gapbs generator.
# Usage: ./scripts/gen_graphs.sh [SCALE] [DEGREE]     (default 18 16)
#   SCALE 18 -> 262,144 vertices; ~8M arcs.  Use 20 if your RAM allows (~1M vertices).
#   Pick a scale whose graph is clearly bigger than your CPU's last-level cache.
set -euo pipefail
cd "$(dirname "$0")/.."
SCALE=${1:-18}
DEG=${2:-16}
mkdir -p third_party data
if [ ! -d third_party/gapbs ]; then
  git clone --depth 1 https://github.com/sbeamer/gapbs.git third_party/gapbs
fi
make -C third_party/gapbs converter
CONV=third_party/gapbs/converter
# -g = Kronecker (skewed), -u = uniform random, -k = average degree,
# -s = symmetrize (GAP's Kron/Urand are undirected), -b = write serialized .sg
$CONV -g$SCALE -k$DEG -s -b data/kron$SCALE.sg
$CONV -u$SCALE -k$DEG -s -b data/urand$SCALE.sg
ls -lh data/*.sg
echo "Done. Graphs are in data/."
