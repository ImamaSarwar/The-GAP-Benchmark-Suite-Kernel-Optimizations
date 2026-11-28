# Parallel Triangle Counting on the GAP Benchmark Suite (Group H2I)

Serial and OpenMP Triangle Counting (GAP kernel 6), with degree relabelling and the GAP rule
for when to relabel. Uses the same graph loader as our PageRank and CC code.

## Folder layout

```
triangle_counting/
├── Makefile
├── src/
│   ├── graph.h          load .el / .sg, CSR, degree relabelling, edge-balanced ranges (shared with PR/CC)
│   ├── tc_kernels.h     ordered-count kernel (serial + OpenMP), GAP relabel heuristic, independent verifier
│   └── tc.cpp           driver: runs one configuration, checks the count, writes CSV
├── data/tc_small.el     test graph with a known answer (12 triangles)
└── scripts/
    ├── test_tc.sh       38 correctness checks
    ├── gen_graphs.sh    generates Kron + Urand with gapbs (not needed if you copy the .sg files)
    ├── run_tc.sh        cross-check with gapbs + full experiment matrix -> results/tc_results.csv
    └── plot_tc.py       tables (.md) + plots (.png)
```

## Method

Each triangle is counted exactly once by accepting it in one orientation only, **u > v > w** (the
"ordered count" used by the GAP reference code):

    for every vertex u
        for every neighbour v of u with v < u
            count common neighbours w of u and v with w < v     (merge of two sorted lists)

Neighbour lists are sorted, so every scan stops early once it passes v or u. Each u is independent,
so the parallel version is `omp parallel for` over u with `reduction(+:count)`; no atomics are needed.
TC is not iterative, so there is no Jacobi/Gauss-Seidel question and no iteration cap for this kernel.

| Version | What | Why |
|---|---|---|
| V0 | Serial | Baseline |
| V1 | `schedule(static)` | Simplest. Work per vertex is very uneven on skewed graphs |
| V2 | `schedule(dynamic, 64)` (guided and edge-balanced also measured) | Balances the uneven work at run time (64 = gapbs's chunk) |
| V3 | V2 on a graph relabelled by degree (highest degree gets id 0) | Hubs then have almost no smaller-id neighbours, so their huge lists are rarely scanned |

- **Relabelling time counts.** Following the GAP rules for TC, it is redone and timed in every
  trial, and speedups are computed on total time (kernel + relabelling).
- **`--reorder auto`** applies the GAP reference's rule: relabel only if average degree >= 10 and
  (sample average degree / 1.3) > sample median degree, i.e. only for skewed graphs.
- **Correctness:**
  - Every run's count is checked against an independent algorithm (the "forward" algorithm with a
    bitmap, run once per process and not timed).
  - `run_tc.sh` also compares our count with the gapbs reference `tc` program.
  - `test_tc.sh` checks a graph with a known answer: K5 (10) + G6 from Assignment 2 (2) + a 4-cycle (0)
    = 12 triangles.
- **Single-thread overhead:** with 1 thread the OpenMP versions run about 10% slower than V0 (same
  code, plus OpenMP's loop machinery). This is why speedup is always measured against V0.

## Step by step (Ubuntu)

Put this folder on your Desktop as `triangle_counting`, then:

```bash
cd ~/Desktop/triangle_counting
chmod +x scripts/*.sh
cp ~/Desktop/pagerank/data/*.sg data/      # reuse the graphs you already generated
make
./scripts/test_tc.sh                       # should end: All 38 TC checks passed
./scripts/run_tc.sh                        # about 10-15 min (kron18 + urand18)
python3 scripts/plot_tc.py
```

`run_tc.sh` downloads gapbs once (about 1 minute) for the cross-check; `GAPBS_CHECK=0` skips it.
Optional, larger graphs (TC on kron20 is several times slower, so use fewer trials):
`GRAPHS="data/kron20.sg data/urand20.sg" TRIALS=3 ./scripts/run_tc.sh`. Note that `run_tc.sh`
moves the previous `results/tc_results.csv` to a `.bak` file first.

| File | Use it for |
|---|---|
| `results/tc_timing_table.md` | Every configuration: triangles, kernel / relabel / total time, speedup, efficiency |
| `results/tc_gapbs_check.txt` | Our count vs the gapbs reference count |
| `plots/tc_speedup_*.png` | Speedup vs threads (total time) |
| `plots/tc_ablation_*.png` | V0-V3 at max threads; hatched part = relabelling cost |
| `plots/tc_relabel_effect.png` | Relabelling on/off for each graph, with the GAP rule's decision |

## What we saw on test graphs (2 threads; use your own numbers in the report)

- **Kron16**, 15,690,247 triangles (identical to gapbs):
  - static scheduling gave no speedup (the heavy vertices end up in one thread's block);
  - dynamic gave 1.6x;
  - dynamic + relabelling gave 3.2x vs serial, even including the relabelling time.
- **Urand16**, 5,504 triangles: relabelling made the total *slower*, because its cost outweighs the
  small kernel gain.
- **The GAP rule** chose "relabel" for Kron and "don't" for Urand, which matches what the
  measurements show.
