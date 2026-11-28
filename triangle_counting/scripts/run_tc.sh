#!/usr/bin/env bash
# Runs the Triangle Counting experiments and writes CSVs to results/.
#
#   GRAPHS        graph files      (default: data/kron18.sg data/urand18.sg)
#   THREADS       thread counts    (default: 1 2 4 8 and your core count, up to the core count)
#   TRIALS        trials per configuration (default 5; the GAP paper uses 3 for TC)
#   GAPBS_CHECK=0 skip the cross-check against the gapbs reference tc program
#
# Output
#   results/tc_results.csv    one row per trial
#   results/tc_gapbs_check.txt  our count vs the gapbs reference count, per graph
#   results/logs/tc_*.log     full program output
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
MAXT=$(echo $THREADS | tr ' ' '\n' | sort -n | tail -1)
export OMP_PROC_BIND=close OMP_PLACES=cores

mkdir -p results/logs
stamp=$(date +%Y%m%d_%H%M%S)
[ -f results/tc_results.csv ] && mv results/tc_results.csv results/tc_results.$stamp.bak.csv
CSV=results/tc_results.csv

echo "Graphs: $GRAPHS | threads: $THREADS | trials: $TRIALS"
echo "== 1. correctness =="
./scripts/test_tc.sh | tee results/logs/test_tc.log | tail -1

if [ "${GAPBS_CHECK:-1}" = 1 ]; then
  echo "== 2. cross-check against the gapbs reference implementation =="
  if [ ! -d third_party/gapbs ]; then
    mkdir -p third_party
    git clone --depth 1 https://github.com/sbeamer/gapbs.git third_party/gapbs >/dev/null 2>&1 \
      || echo "  could not download gapbs (no internet?) - skipping"
  fi
  if [ -d third_party/gapbs ] && make -s -C third_party/gapbs tc >/dev/null 2>&1; then
    : > results/tc_gapbs_check.txt
    for g in $GRAPHS; do
      ours=$(./bin/tc -f $g -v V3 -t $MAXT -n 1 --no-verify | awk '/^summary/{print $2}')
      ref=$(third_party/gapbs/tc -f $g -n 1 -a 2>&1 | grep -i "triangles" | grep -oE "[0-9]+" | head -1)
      if [ -n "$ref" ] && [ "$ours" = "$ref" ]; then verdict="MATCH"; else verdict="CHECK MANUALLY"; fi
      echo "  $(basename $g): ours $ours, gapbs $ref -> $verdict" | tee -a results/tc_gapbs_check.txt
    done
  else
    echo "  gapbs tc not available - skipping"
  fi
fi

echo "== 3. main matrix: schedule x relabelling x threads =="
for g in $GRAPHS; do
  [ -f "$g" ] || { echo "missing $g - copy it into data/ or run ./scripts/gen_graphs.sh"; exit 1; }
  log=results/logs/tc_$(basename $g).log; : > $log
  echo "  $(basename $g): V0 serial"
  ./bin/tc -f $g -v V0 -n $TRIALS --csv $CSV >> $log
  ./bin/tc -f $g -v V0 --reorder 1 -n $TRIALS --csv $CSV >> $log
  for t in $THREADS; do
    echo "  $(basename $g): $t threads"
    for part in static dynamic guided edge; do for r in 0 1; do
      ./bin/tc -f $g --part $part --reorder $r -t $t -n $TRIALS --csv $CSV >> $log
    done; done
  done
  grep -m1 "heuristic says" $log | sed "s|^|    $(basename $g): |"
done
echo "Done. Now run:  python3 scripts/plot_tc.py"
