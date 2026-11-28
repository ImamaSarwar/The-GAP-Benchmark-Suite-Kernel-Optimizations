# Parallel PageRank on the GAP Benchmark Suite (Group H2I)

Serial and OpenMP PageRank (pull-based, CSR), versions V0–V5, with the Jacobi vs
Gauss-Seidel iteration study and a 1000-iteration cap.

## Folder layout

```
pagerank/
├── Makefile
├── src/
│   ├── graph.h          load .el / .sg, build in-CSR (counting method), reorder, edge-balanced ranges
│   ├── pr_kernels.h     V0 serial, V1–V4 parallel Jacobi, V5 Gauss-Seidel, GAP verifier
│   └── pr.cpp           driver: runs one configuration, verifies, writes CSV
├── data/g6.el           6-vertex hand-checkable graph (from Assignment 2)
├── data/cc_small.el     11-vertex graph with 5 known components (CC test)
└── scripts/
    ├── test_g6.sh       correctness test: every version must reproduce the G6 values
    ├── gen_graphs.sh    downloads gapbs and generates Kron + Urand
    ├── run_all.sh       runs the full experiment matrix -> results/*.csv
    └── plot.py          tables (.md/.csv) + plots (.png)
```

## Versions

| Version | What changes | Code |
|---|---|---|
| V0 | Serial Jacobi, no OpenMP | `pr_serial_jacobi` |
| V1 | `omp parallel for schedule(static)`, reductions for residual and dangling sum | `pr_jacobi`, part=static |
| V2 | `schedule(dynamic,1024)` (guided also available) | part=dynamic |
| V3 | Edge-balanced partitioning: each thread gets an equal share of (in-edges + vertices), found by binary search on `in_ptr` | part=edge |
| V4 | V3 on a graph relabelled by out-degree (highest first) | part=edge, reorder=1 |
| V5 | Gauss-Seidel: one array updated in place (preset: edge-balanced, natural order) | `pr_gauss_seidel` |

Every option combines freely: method (`jacobi`/`gs`) × partitioning
(`static`/`dynamic`/`guided`/`edge`) × reordering (on/off) × threads. That gives the
full configuration table sir asked for.

Notes for the report:
- **Jacobi**: two arrays, swapped by pointer. Deterministic, so the iteration count is the same for every thread count and schedule.
- **Gauss-Seidel**: a thread reads neighbours' scores while other threads write them. Those reads and writes use relaxed `#pragma omp atomic read/write`, so there's no data race; on x86 they're ordinary loads and stores. Whether a thread sees a new or old value depends on timing, so the **iteration count can change with threads, schedule and reordering**. That's why each configuration runs several trials and reports min/median/max.
- **Cap**: `--max-iter` (default 1000). A run that reaches it is printed and written to the CSV as `converged = no` with its final residual. It's never dropped.
- **Residual**: L1 change per sweep, `sum |r_new - r_old|`, with tol 1e-4, the same for both methods.
- **Verification**: after every trial, the GAP verifier does one extra serial iteration on the result and checks that the change is below tol (`verify_ok` column). `--check` also compares against serial V0 (L1 difference and top-10 overlap).
- **Timing**: kernel time only. Graph loading isn't timed. Reordering and mapping scores back are reported in `preprocess_ms` and included in `total_ms`, as the GAP rules require.
- **Dangling term**: off by default, as in the GAP spec. Turn it on with `--dangling 1` for web graphs or the G6 check.

## Step-by-step on Ubuntu

### 1. Install the tools (once)
```bash
sudo apt update
sudo apt install -y build-essential git python3-pandas python3-matplotlib
```

### 2. Build and run the correctness test
```bash
cd pagerank
make
./scripts/test_g6.sh
```
Every line should say `PASS`, and the last line should be `All G6 checks passed.`

### 3. Generate the graphs (once, takes a minute or two)
```bash
./scripts/gen_graphs.sh 18        # creates data/kron18.sg and data/urand18.sg
```
Scale 18 has 262k vertices and about 8M arcs. If your laptop has 16 GB of RAM, try
`./scripts/gen_graphs.sh 20` too. Bigger graphs show memory-bandwidth effects more
clearly, because they don't fit in cache.

### 4. Try one run by hand
```bash
./bin/pr -f data/kron18.sg -v V3 -t 4 -n 5
./bin/pr -f data/kron18.sg --method gs --part dynamic --reorder 0 -t 4 -n 5
./bin/pr -h                      # all options
```

### 5. Run all experiments
```bash
./scripts/run_all.sh                                       # scale 18, threads 1 2 4 8 + your core count
GRAPHS="data/kron20.sg data/urand20.sg" ./scripts/run_all.sh   # if you generated scale 20
```
This runs:
1. The correctness checks.
2. The main matrix: 2 graphs × threads × {Jacobi, GS} × {static, dynamic, edge} × reorder {0,1}, 5 trials each, plus V0 and the guided schedule.
3. The stress runs: d = 0.99 and 0.999 with tol 1e-8. These show the 1000-iteration cap being hit.

Close other programs while it runs. Plug in your laptop if it's battery-powered.

### 6. Make the tables and plots
```bash
python3 scripts/plot.py
```

| File | Use it for |
|---|---|
| `results/pr_iteration_table.md` | **Sir's iteration comparison**: every configuration, Jacobi vs GS, min/median/max iterations, converged yes/no |
| `results/pr_stress_table.md` | Runs that hit the cap |
| `results/pr_timing_table.md` | Time, speedup, efficiency, time per iteration |
| `plots/speedup_*.png` | Speedup vs threads for V1–V5 |
| `plots/ablation_*.png` | V0–V5 at max threads; hatched part = reordering cost |
| `plots/iterations_*.png` | Iterations vs threads, Jacobi vs every GS configuration |
| `plots/residual_*.png` | Residual vs iteration (log scale) |
| `plots/stress_residual_*.png` | d = 0.99 / 0.999 vs the cap |

### Optional: the web-Google graph (directed, has dangling pages)
```bash
wget https://snap.stanford.edu/data/web-Google.txt.gz && gunzip web-Google.txt.gz
mv web-Google.txt data/webgoogle.el
./bin/pr -f data/webgoogle.el --compact --dangling 1 -v V3 -t 4 -n 5
```
Add it to `GRAPHS=...` together with the flags if you want it in the main run.
(`run_all.sh` passes no extra flags, so the simplest approach is to run it by hand.)

## What we saw on small test graphs (scale 16, 2 cores)

These numbers are only to tell you what to look for. Use your own runs in the report.
- Jacobi: the iteration count was identical for every thread count, schedule and reordering (8 on Kron).
- Gauss-Seidel in natural order converged in **fewer** iterations (5 single-threaded). With more threads it needed more, sometimes as many as 12, because threads see a mix of old and new values.
- Gauss-Seidel on the **degree-reordered** graph needed **25** iterations instead of 5. Sweep order matters a lot for GS. We cross-checked this against an independent Python implementation, which gave the same count.
- Jacobi with reordering (V4) had the fastest kernel, because the most-read scores sit together in cache. But on a small graph the reordering cost is larger than the saving. Report both `time_ms` and `total_ms`, plus the break-even point: reorder cost ÷ time saved per iteration.
- With d = 0.999 and tol 1e-8, Gauss-Seidel hit the 1000 cap (`NOT CONVERGED`) while Jacobi converged in about 34 iterations.

  The likely explanation: from a uniform start, Jacobi keeps each component's total score constant, so its error avoids the slowest-decaying (rate ≈ d) direction. Gauss-Seidel doesn't conserve it. This is our hypothesis; mention it as one in the report.

---

# Connected Components (CC)

Label propagation. Every vertex starts with its own id as its label, and in each sweep it takes the smallest
label among itself and its neighbours. When a sweep changes nothing, every component carries one label: the
smallest vertex id in it. The number of sweeps grows with the graph's **diameter**, so this is where the
1000-iteration cap really matters.

## Versions

| Version | What | Code |
|---|---|---|
| V0 | Serial Jacobi (two label arrays) | `cc_serial_jacobi` |
| V1 | OpenMP Jacobi: reads only last sweep's labels -> deterministic sweep count | `cc_jacobi` |
| V2 | OpenMP Gauss-Seidel: one array updated in place, a small label can travel far in one sweep | `cc_gauss_seidel` |
| V3 | V1 + pointer jumping after every sweep: `label[v] = label[label[v]]` | `--jump 1` |
| V4 | V2 + pointer jumping | `--jump 1` |

Presets `-v V0..V4` use edge-balanced partitioning. Every option combines freely:
`--method jacobi|gs`, `--jump 0|1`, `--part static|dynamic|guided|edge`, `--reorder 0|1`, `-t N`.

- **Sweep count:** includes the final sweep that changes nothing. A run that reaches `--max-iter`
  (default 1000) is reported as `converged = no` with the number of labels still changing.
- **Verification:** every run is checked by an independent serial BFS. Each BFS component must have exactly
  one label, and different components must have different labels (`verify_ok`, `verify_errors`).
  `--check` also confirms the same partition as serial V0.
- **Concurrency:** in Gauss-Seidel and pointer jumping, shared labels are read and written with relaxed
  OpenMP atomics. Labels only ever decrease, so a stale read only delays progress; it never gives a wrong answer.

## Graphs

- Kron and Urand from `./scripts/gen_graphs.sh` (low diameter).
- **1000×1000 grid** (diameter 1998), made by `./bin/gen_grid`:
  - `grid1000.el`: natural row-by-row ids. These match the sweep order, which flatters Gauss-Seidel and
    pointer jumping.
  - `gridshuf1000.el`: the same grid with shuffled ids, which is the realistic case (road networks have no
    convenient numbering).

  `run_cc.sh` creates both grids if they are missing.

## Run

```bash
make
./scripts/test_cc.sh                  # 98 correctness checks on a graph with known components
./scripts/run_cc.sh                   # Kron18 + Urand18 + both grids, about 20-30 min on 4 cores
python3 scripts/plot_cc.py
```
Options: `GRAPHS="data/kron20.sg data/urand20.sg"`, `TRIALS=5`, `GRID_TRIALS=3`, `SKIP_GRIDS=1`.

| File | Use it for |
|---|---|
| `results/cc_iteration_table.md` | Jacobi vs Gauss-Seidel (± jumping) sweeps for every configuration, converged yes/no |
| `results/cc_timing_table.md` | Time and speedup vs V0 (not defined where V0 hits the cap) |
| `plots/cc_iterations_*.png` | Sweeps vs threads for the four variants, with the cap line |
| `plots/cc_time_*.png` | Time at max threads; hatched bars = hit the cap |
| `plots/cc_changes_*.png` | Labels changed per sweep (log), showing how each variant converges |
| `plots/cc_speedup_*.png` | Speedup vs threads (Kron/Urand) |

## What we saw on test graphs (2 cores; use your own numbers in the report)

- **Shuffled grid:** Jacobi hit the 1000 cap with about 370,000 vertices still wrong. Jacobi + jumping took
  711 sweeps, Gauss-Seidel 467, and Gauss-Seidel + jumping 176.
- **Natural-id grid:** everything except plain Jacobi finished in 2–3 sweeps, because the numbering matches
  the sweep order. Gauss-Seidel with a **dynamic** schedule on 2 threads needed 60 sweeps, because dynamic
  chunks break that order.
- **Kron/Urand:** 3–6 sweeps. Degree reordering *reduces* sweeps here (for example 6 to 5, and 3 to 2 with
  Gauss-Seidel + jumping), the opposite of PageRank Gauss-Seidel. With reordering, the smallest label belongs
  to the biggest hub, in the middle of the graph.
