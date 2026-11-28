#!/usr/bin/env bash
# Runs the Connected Components experiments and writes CSVs to results/.
#
#   GRAPHS       GAP graphs        (default: data/kron18.sg data/urand18.sg)
#   THREADS      thread counts     (default: 1 2 4 8 and your core count, up to the core count)
#   TRIALS       trials per configuration on GAP graphs (default 5)
#   GRID_TRIALS  trials per configuration on the grids  (default 3; grid runs are slow)
#   SKIP_GRIDS=1 skip the grid graphs
#
# Output
#   results/cc_results.csv   one row per trial
#   results/cc_trace.csv     labels changed per sweep (trial 0 of each configuration)
#   results/logs/cc_*.log    full program output
set -uo pipefail
cd "$(dirname "$0")/.."
make -s || exit 1

GRAPHS=${GRAPHS:-"data/kron18.sg data/urand18.sg"}
NCORES=$(nproc)
if [ -z "${THREADS:-}" ]; then
  THREADS=""
  for t in 1 2 4 8; do [ $t -le $NCORES ] && THREADS="$THREADS $t"; done
  [[ " $THREADS " == *" $NCORES "* ]] || THREADS="$THREADS $NCORES"
fi
TRIALS=${TRIALS:-5}
GRID_TRIALS=${GRID_TRIALS:-3}
export OMP_PROC_BIND=close OMP_PLACES=cores

mkdir -p results/logs
stamp=$(date +%Y%m%d_%H%M%S)
for f in cc_results cc_trace; do
  [ -f results/$f.csv ] && mv results/$f.csv results/$f.$stamp.bak.csv
done
CSV=results/cc_results.csv
TRACE=results/cc_trace.csv

# high-diameter graphs: 1000 x 1000 grid (diameter 1998), natural and shuffled vertex ids
if [ "${SKIP_GRIDS:-0}" != 1 ]; then
  [ -f data/grid1000.el ]     || ./bin/gen_grid 1000 1000 data/grid1000.el
  [ -f data/gridshuf1000.el ] || ./bin/gen_grid 1000 1000 data/gridshuf1000.el shuffle
fi

echo "Graphs: $GRAPHS | threads: $THREADS | trials: $TRIALS (grids: $GRID_TRIALS)"
echo "== 1. correctness =="
./scripts/test_cc.sh | tee results/logs/test_cc.log | tail -1

echo "== 2. GAP graphs: method x jumping x schedule x reorder x threads =="
for g in $GRAPHS; do
  [ -f "$g" ] || { echo "missing $g - run ./scripts/gen_graphs.sh first"; exit 1; }
  log=results/logs/cc_$(basename $g).log; : > $log
  echo "  $(basename $g): V0 serial"
  ./bin/cc -f $g -v V0 -n $TRIALS --csv $CSV --trace $TRACE >> $log
  for t in $THREADS; do
    echo "  $(basename $g): $t threads"
    for m in jacobi gs; do for j in 0 1; do for part in static dynamic edge; do for r in 0 1; do
      ./bin/cc -f $g --method $m --jump $j --part $part --reorder $r -t $t -n $TRIALS --check \
               --csv $CSV --trace $TRACE >> $log
    done; done; done; done
  done
done

if [ "${SKIP_GRIDS:-0}" != 1 ]; then
  echo "== 3. grids (high diameter; shows the 1000-iteration cap) =="
  for g in data/grid1000.el data/gridshuf1000.el; do
    log=results/logs/cc_$(basename $g).log; : > $log
    echo "  $(basename $g): V0 serial"
    ./bin/cc -f $g --sym -v V0 -n $GRID_TRIALS --csv $CSV --trace $TRACE >> $log
    for t in $THREADS; do
      echo "  $(basename $g): $t threads"
      for m in jacobi gs; do for j in 0 1; do for part in static dynamic; do
        ./bin/cc -f $g --sym --method $m --jump $j --part $part -t $t -n $GRID_TRIALS \
                 --csv $CSV --trace $TRACE >> $log
      done; done; done
    done
    grep -c "NOT CONVERGED" $log | sed "s|^|    runs that hit the cap on $(basename $g): |"
  done
fi
echo "Done. Now run:  python3 scripts/plot_cc.py"
