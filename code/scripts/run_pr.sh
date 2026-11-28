#!/usr/bin/env bash
# PageRank: runs the full experiment matrix and writes CSVs to results/.
#
#   GRAPHS   graph files                 (default: data/kron18.sg data/urand18.sg)
#   THREADS  thread counts               (default: 1 2 4 8 and your core count)
#   TRIALS   trials per configuration    (default: 5)
#   SKIP_STRESS=1  skip part 3 (keeps the existing stress results)
#
# Example:  GRAPHS="data/kron20.sg data/urand20.sg" TRIALS=5 ./scripts/run_pr.sh
#
# Output
#   results/pr_results.csv   one row per trial (time, iterations, converged, residual, ...)
#   results/pr_trace.csv     residual after each iteration (trial 0 of each configuration)
#   results/pr_stress.csv    d = 0.99 / 0.999 runs that show the 1000-iteration cap
#   results/logs/*.log       full program output
set -uo pipefail
cd "$(dirname "$0")/.."
make -s bin/pr || exit 1

GRAPHS=${GRAPHS:-"data/kron18.sg data/urand18.sg"}
NCORES=$(nproc)
if [ -z "${THREADS:-}" ]; then
  THREADS=""
  for t in 1 2 4 8; do [ $t -le $NCORES ] && THREADS="$THREADS $t"; done
  [[ " $THREADS " == *" $NCORES "* ]] || THREADS="$THREADS $NCORES"
fi
TRIALS=${TRIALS:-5}
MAXT=$(echo $THREADS | tr ' ' '\n' | sort -n | tail -1)

export OMP_PROC_BIND=close OMP_PLACES=cores   # pin threads for stable timings

mkdir -p results/logs
stamp=$(date +%Y%m%d_%H%M%S)
FILES="pr_results pr_trace"; [ "${SKIP_STRESS:-0}" = 1 ] || FILES="$FILES pr_stress pr_stress_trace"
for f in $FILES; do
  [ -f results/$f.csv ] && mv results/$f.csv results/$f.$stamp.bak.csv
done
CSV=results/pr_results.csv
TRACE=results/pr_trace.csv

echo "Graphs: $GRAPHS | threads: $THREADS | trials: $TRIALS"
echo "== 1. correctness (G6 + check against serial) =="
./scripts/test_pr.sh | tee results/logs/test_pr.log | tail -1
for g in $GRAPHS; do
  [ -f "$g" ] || { echo "missing $g - run ./scripts/gen_graphs.sh first"; exit 1; }
  for v in V1 V2 V3 V4 V5; do
    ./bin/pr -f $g -v $v -t $MAXT -n 1 --check > results/logs/check_$(basename $g)_$v.log
    printf "  %-14s %s  %s\n" "$(basename $g)" $v "$(grep -E 'overlap' results/logs/check_$(basename $g)_$v.log)"
  done
done

echo "== 2. main matrix =="
total=0
for g in $GRAPHS; do
  log=results/logs/$(basename $g).log
  : > $log
  echo "  $(basename $g): V0 serial"
  ./bin/pr -f $g -v V0 -n $TRIALS --csv $CSV --trace $TRACE >> $log
  for t in $THREADS; do
    echo "  $(basename $g): $t threads"
    for m in jacobi gs; do
      for part in static dynamic edge; do
        for r in 0 1; do
          ./bin/pr -f $g --method $m --part $part --reorder $r -t $t -n $TRIALS \
                   --csv $CSV --trace $TRACE >> $log
          total=$((total+1))
        done
      done
    done
    ./bin/pr -f $g --method jacobi --part guided --reorder 0 -t $t -n $TRIALS --csv $CSV >> $log
  done
done

if [ "${SKIP_STRESS:-0}" = 1 ]; then echo "== 3. stress runs skipped (SKIP_STRESS=1) =="; else
echo "== 3. stress: d = 0.99 and 0.999, tol 1e-8 (shows the 1000-iteration cap) =="
for g in $GRAPHS; do
  for d in 0.99 0.999; do
    for m in jacobi gs; do
      for r in 0 1; do
        ./bin/pr -f $g --method $m --part static --reorder $r -t $MAXT -n 1 --d $d --tol 1e-8 \
                 --csv results/pr_stress.csv --trace results/pr_stress_trace.csv \
          | grep "trial 0" | sed "s|^|  $(basename $g) d=$d $m reorder=$r: |"
      done
    done
  done
done
fi
echo "Done. Now run:  python3 scripts/plot_pr.py"
