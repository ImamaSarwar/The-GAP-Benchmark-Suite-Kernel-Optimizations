#!/usr/bin/env bash
# CC correctness check on a small graph with known components:
#   {0,1,2} {3,4} {5,6,7} {8 isolated} {9,10}  -> 5 components, largest 3
# Every version, partitioning, jumping, reordering and thread count must find exactly these
# (checked by the independent BFS verifier), and without reordering the labels must be the
# smallest id of each component.
set -u
cd "$(dirname "$0")/.."
make -s bin/cc || exit 1
EXPECT="0 0 0 3 3 5 5 5 8 9 9"
fail=0; count=0
run() {  # args: description, then cc options
  local desc="$1"; shift
  out=$(./bin/cc -f data/cc_small.el --sym -n 3 --print-labels "$@")
  ok=$(echo "$out" | grep -c "verify ok")
  comps=$(echo "$out" | awk '/^summary/{print $(NF-2)}' | tr -d ,)
  labels=$(echo "$out" | awk '/^label/{printf "%s ", $3}' | sed 's/ $//')
  count=$((count+1))
  if [ "$ok" -eq 3 ] && [ "$comps" = "5" ] && { [[ "$*" == *"--reorder 1"* ]] || [ "$labels" = "$EXPECT" ]; }; then
    :
  else
    echo "FAIL  $desc  labels: $labels  components: $comps"; fail=1
  fi
}
run "V0 serial" -v V0
run "V0 serial + jump" -v V0 --jump 1
for m in jacobi gs; do for j in 0 1; do for r in 0 1; do for p in static dynamic guided edge; do for t in 1 2 4; do
  run "$m jump=$j reorder=$r $p t=$t" --method $m --jump $j --reorder $r --part $p -t $t
done; done; done; done; done
if [ $fail -eq 0 ]; then echo "All $count CC checks passed."; else echo "Some CC checks FAILED."; exit 1; fi
