#!/usr/bin/env bash
# Correctness check: every version and thread count must reproduce the hand-checkable
# G6 values from the assignment (d = 0.85): 0.186037 0.104066 0.273216 0.141117 0.189870 0.105695
set -u
cd "$(dirname "$0")/.."
make -s bin/pr || exit 1
EXPECT="0.186037 0.104066 0.273216 0.141117 0.189870 0.105695"
fail=0
for v in V0 V1 V2 V3 V4 V5; do
  for t in 1 2 4; do
    out=$(./bin/pr -f data/g6.el -v $v -t $t -n 3 --tol 1e-10 --dangling 1 --print-scores)
    got=$(echo "$out" | awk '/^score/{printf "%s ", $3}' | sed 's/ $//')
    iters=$(echo "$out" | awk '/^summary/{print $9, $11, $13}')
    if awk -v a="$got" -v b="$EXPECT" 'BEGIN{n=split(a,x," ");split(b,y," ");
          if(n!=6) exit 1; for(i=1;i<=6;i++){d=x[i]-y[i]; if(d<0)d=-d; if(d>2e-6) exit 1}}'; then
      printf "PASS  %-3s threads=%d  iterations(min/med/max)=%s\n" $v $t "$iters"
    else
      printf "FAIL  %-3s threads=%d  got: %s\n" $v $t "$got"; fail=1
    fi
  done
done
[ $fail -eq 0 ] && echo "All G6 checks passed." || { echo "Some checks FAILED."; exit 1; }
