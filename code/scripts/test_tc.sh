#!/usr/bin/env bash
# TC correctness check on a graph with a known answer:
#   K5 (10 triangles) + G6 from Assignment 2 (2) + a 4-cycle (0)  ->  12 triangles.
# Every version, schedule, relabelling setting and thread count must report exactly 12,
# and must agree with the independent forward-algorithm count.
set -u
cd "$(dirname "$0")/.."
make -s bin/tc || exit 1
fail=0; count=0
run() {
  local desc="$1"; shift
  out=$(./bin/tc -f data/tc_small.el --sym -n 2 "$@")
  got=$(echo "$out" | awk '/^summary/{print $2}')
  ok=$(echo "$out" | grep -c "check ok")
  count=$((count+1))
  if [ "$got" != "12" ] || [ "$ok" -lt 2 ]; then echo "FAIL  $desc  got $got"; fail=1; fi
}
run "V0 serial" -v V0
run "V0 serial relabelled" -v V0 --reorder 1
for p in static dynamic guided edge; do for r in 0 1 auto; do for t in 1 2 4; do
  run "$p reorder=$r t=$t" --part $p --reorder $r -t $t
done; done; done
if [ $fail -eq 0 ]; then echo "All $count TC checks passed (12 triangles every time)."; else echo "Some TC checks FAILED."; exit 1; fi
