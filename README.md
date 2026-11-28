# Parallel Graph Kernels from the GAP Benchmark Suite

**CS-3006 Parallel and Distributed Computing, Semester Project**
**Group H2I · Section B · Paper No. 5**
Members: Imama Sarwar (23i-3048), Hareem Zia (23f-0842), Hiyam Rehan (23i-0039)

Paper: S. Beamer, K. Asanović, D. Patterson, *The GAP Benchmark Suite*, UC Berkeley,
arXiv:1508.03619 (v4, 2017).

We implement three of the paper's six kernels in C++17 with OpenMP:

- **PageRank (PR)**
- **Connected Components (CC)**
- **Triangle Counting (TC)**

Each kernel has a serial baseline, OpenMP versions, and optimizations. For the two iterative
kernels (PR and CC) we compare Jacobi and Gauss-Seidel iteration counts in every configuration,
with a 1000-iteration cap. The full analysis is in `Technical_Report.pdf`.

## Contents of this ZIP

```
H2I_SecB_Paper5_GAP/
├── README.md                 this file
├── Technical_Report.pdf      report (6 pages, references and appendix included)
├── report_source/            LaTeX source of the report (pdflatex report.tex)
├── code/
│   ├── Makefile              builds bin/pr, bin/cc, bin/tc, bin/gen_grid
│   ├── src/
│   │   ├── graph.h           graph loading (.el / .sg), CSR build, degree reordering,
│   │   │                     edge-balanced partitioning (shared by all kernels)
│   │   ├── pr_kernels.h      PageRank V0-V5 (serial, OpenMP Jacobi, Gauss-Seidel) + GAP verifier
│   │   ├── pr.cpp            PageRank driver
│   │   ├── cc_kernels.h      CC label propagation (Jacobi / Gauss-Seidel / pointer jumping) + BFS verifier
│   │   ├── cc.cpp            CC driver
│   │   ├── tc_kernels.h      TC ordered count (serial / OpenMP), GAP relabel rule, independent verifier
│   │   ├── tc.cpp            TC driver
│   │   └── gen_grid.cpp      2-D grid generator (high-diameter test graph for CC)
│   ├── data/                 test graphs with known answers
│   │   ├── g6.el             6-vertex PageRank graph with hand-checked ranks
│   │   ├── cc_small.el       11 vertices, 5 known components
│   │   └── tc_small.el       15 vertices, 12 known triangles
│   └── scripts/
│       ├── gen_graphs.sh     downloads gapbs and generates Kron / Urand graphs
│       ├── test_pr.sh  test_cc.sh  test_tc.sh       correctness tests (known answers)
│       ├── run_pr.sh   run_cc.sh   run_tc.sh        experiment matrices -> results/*.csv
│       ├── plot_pr.py  plot_cc.py  plot_tc.py       tables (.md) and plots (.png)
│       └── run_everything.sh                        reproduces every result in the report
└── measured_results/         our raw measurements (CSV), tables (.md) and plots (.png)
    ├── pagerank/             scale 18 + 20, stress runs (cap demonstration)
    ├── connected_components/ scale 18 + grids
    └── triangle_counting/    scale 18, gapbs cross-check
```

## Dependencies

| Need | Version | Ubuntu package |
|---|---|---|
| C++ compiler with C++17 and OpenMP | GCC 9 or newer (developed and tested with GCC 13.3.0, Ubuntu 24.04) | `build-essential` |
| GNU make, bash, git | any recent | `build-essential git` |
| Python 3 with pandas + matplotlib (plots only) | Python 3.8+ | `python3-pandas python3-matplotlib` |
| gapbs (graph generator, reference TC count) | downloaded automatically by the scripts | needs internet once |

```bash
sudo apt update
sudo apt install -y build-essential git python3-pandas python3-matplotlib
```

**Machine used for the measurements:**
- Intel Core i7-1360P host
- Ubuntu VMware virtual machine with 4 virtual CPUs and 7.7 GiB RAM
- 18 MB shared L3 cache

## Compilation

```bash
cd code
make          # g++ -O3 -march=native -std=c++17 -fopenmp -Wall -Wextra
```

This produces `bin/pr`, `bin/cc`, `bin/tc` and `bin/gen_grid`. The build has no warnings.

## Execution

### 1. Correctness tests (seconds)

```bash
./scripts/test_pr.sh    # all PR versions x 1/2/4 threads reproduce the G6 ranks   -> "All G6 checks passed."
./scripts/test_cc.sh    # 98 configurations find the 5 known components          -> "All 98 CC checks passed."
./scripts/test_tc.sh    # 38 configurations count exactly 12 triangles           -> "All 38 TC checks passed ..."
```

### 2. Generate the benchmark graphs (once, about 1 minute each)

```bash
./scripts/gen_graphs.sh 18    # data/kron18.sg, data/urand18.sg  (262,144 vertices, ~8M arcs)
./scripts/gen_graphs.sh 20    # data/kron20.sg, data/urand20.sg  (1,048,576 vertices, ~33M arcs)
```

The grid graphs for CC (`data/grid1000.el`, `data/gridshuf1000.el`) are created automatically
by `run_cc.sh`.

### 3. Experiments

Each script writes `results/*.csv` and logs. Run the matching plot script afterwards.

```bash
TRIALS=10 ./scripts/run_pr.sh                                   # PR, scale 18, incl. stress runs  (~25 min)
GRAPHS="data/kron20.sg data/urand20.sg" TRIALS=5 SKIP_STRESS=1 ./scripts/run_pr.sh   # PR, scale 20
./scripts/run_cc.sh                                             # CC, scale 18 + grids (~30 min)
./scripts/run_tc.sh                                             # TC, scale 18 + gapbs check (~15 min)
python3 scripts/plot_pr.py; python3 scripts/plot_cc.py; python3 scripts/plot_tc.py
```

To reproduce everything in one go, run `./scripts/run_everything.sh` (about 1.5–2 hours).

Script options (environment variables):

| Variable | Effect |
|---|---|
| `GRAPHS` | Graph files to run on |
| `THREADS` | Thread counts. Default: 1 2 4 8 plus the core count, capped at the core count |
| `TRIALS` | Trials per configuration |
| `SKIP_STRESS=1` | PR: skip the high-damping cap demonstration |
| `SKIP_GRIDS=1` | CC: skip the grid graphs |
| `GRID_TRIALS` | CC: trials per configuration on the grids |
| `GAPBS_CHECK=0` | TC: skip the cross-check against gapbs |

Note that every `run_*.sh` moves the previous `results/<kernel>_results.csv` to a `.bak.csv`
file before writing a new one.

### 4. Running a single configuration

Every binary prints its options with `-h`. Common options:

| Option | Meaning |
|---|---|
| `-f FILE` | Input graph |
| `-v Vn` | Version preset |
| `-t N` | Threads |
| `-n N` | Trials |
| `--part static\|dynamic\|guided\|edge` | How the vertex loop is split among threads |
| `--reorder 0\|1` | Degree reordering (TC also accepts `auto`) |
| `--csv FILE` | Append one CSV row per trial |

```bash
./bin/pr -f data/kron18.sg -v V3 -t 4 -n 5                    # PR, edge-balanced Jacobi
./bin/pr -f data/kron18.sg --method gs --part dynamic -t 4    # PR, Gauss-Seidel
./bin/cc -f data/kron18.sg -v V4 -t 4                         # CC, Gauss-Seidel + pointer jumping
./bin/tc -f data/kron18.sg -v V3 -t 4                         # TC, dynamic + degree relabelling
```

Kernel-specific options:

- **PR:** `--method jacobi|gs`, `--d 0.85`, `--tol 1e-4`, `--max-iter 1000`, `--dangling 0|1`, `--check`, `--print-scores`
- **CC:** `--method jacobi|gs`, `--jump 0|1`, `--max-iter 1000`, `--check`, `--print-labels`
- **TC:** `--reorder auto` applies the GAP rule: relabel only if the degrees are skewed

The version presets are:

| | PR | CC | TC |
|---|---|---|---|
| V0 | serial Jacobi | serial Jacobi | serial |
| V1 | OpenMP static | OpenMP Jacobi | OpenMP static |
| V2 | dynamic | Gauss-Seidel | dynamic (chunk 64) |
| V3 | edge-balanced | Jacobi + pointer jumping | dynamic + degree relabelling |
| V4 | edge-balanced + degree reordering | Gauss-Seidel + pointer jumping | |
| V5 | Gauss-Seidel | | |

## Input format

**`.el` (text edge list).**
- One edge per line: `src dst`, with non-negative integer vertex ids, separated by spaces or tabs.
- Lines starting with `#` or `%` are comments; extra columns (such as weights) are ignored.
- This is the format of the SNAP datasets and of `gapbs converter -e`.
- Vertex ids are used as given, so n = largest id + 1. Use `--compact` for files with sparse ids, such as SNAP web graphs, to relabel them to 0..n−1.
- PR treats the file as directed. CC and TC make it undirected automatically; `--sym` does the same for PR.

```
# G6 from Assignment 2
0 1
0 2
1 2
```

**`.sg` (gapbs serialized graph).**
- The binary CSR format written by `gapbs converter -b`, which loads in under a second.
- It must be unweighted; the loader checks the file size and stops with a clear message otherwise.

**All loaders** remove self-loops and duplicate edges, as gapbs does.

## Expected output

**Every run** prints:
- the graph's statistics
- the configuration
- one line per trial
- a summary

**PageRank** on the hand-checked graph. The ranks match Assignment 2's reference values (0.186037, 0.104066, 0.273216, 0.141117, 0.189870, 0.105695):

```
$ ./bin/pr -f data/g6.el -v V3 -t 2 -n 1 --dangling 1 --tol 1e-10 --print-scores
graph: n = 6, arcs = 10, directed, dangling (outdeg 0) = 0
config: V3 method=jacobi schedule=edge reorder=0 threads=2 d=0.850 tol=1.0e-10 max_iter=1000 dangling=1
trial 0:   56 iterations converged, residual 8.425e-11, kernel 0.18 ms, total 0.18 ms, verify 6.156e-11 (ok)
sum of scores = 1.0000000000
score 0 0.186037
score 1 0.104066
score 2 0.273216
score 3 0.141117
score 4 0.189870
score 5 0.105695
```

A run that reaches the cap prints
`1000 iterations NOT CONVERGED (hit cap), residual ..., verify ... (FAIL)`.

**Connected Components:**

```
$ ./bin/cc -f data/cc_small.el --sym -v V2 -t 2 -n 1
trial 0:    2 iterations converged, last changes 0, kernel 0.01 ms, total 0.01 ms, components 5 (largest 3), verify ok
```

**Triangle Counting:**

```
$ ./bin/tc -f data/tc_small.el --sym -v V3 -t 2 -n 1
independent check (forward algorithm): 12 triangles (0.0 ms, not timed)
trial 0: 12 triangles, kernel 0.03 ms, relabel 0.01 ms, total 0.03 ms, check ok
```

**Reference values on the GAP graphs** generated by `gen_graphs.sh` (the generator uses a fixed seed):

| Graph | Value |
|---|---|
| kron18 | 82,728,113 triangles and 88,202 connected components |
| urand18 | 5,406 triangles and 1 component |

Our TC counts are identical to the gapbs reference program's (`measured_results/triangle_counting/tc_gapbs_check.txt`).

### CSV columns (results/*.csv)

One row per trial:

| Kernel | Columns |
|---|---|
| PR | graph, version, method, threads, schedule, reorder, run, iterations, converged, final_residual, time_ms, preprocess_ms, total_ms, verify_residual, verify_ok, ... |
| CC | the same, plus jump, components, largest, verify_errors, same_as_serial |
| TC | graph, version, threads, schedule, reorder, heuristic_says_relabel, run, triangles, time_ms, preprocess_ms, total_ms, verify_ok |

- `time_ms` is the kernel only.
- `preprocess_ms` is reordering or relabelling plus mapping results back.
- `total_ms` is their sum. The GAP rules count it for reordered runs, and for TC.

## Headline results (4 threads; details and caveats in the report)

| Kernel | Result |
|---|---|
| PR | **5.0×** on kron20 (V4, edge-balanced + reordering, kernel time). Jacobi always needs 8 (Kron) / 6 (Urand) iterations. Gauss-Seidel needs 4–9, or 10–25 on the reordered graph. At d = 0.999, Gauss-Seidel hits the 1000 cap |
| CC | 1000×1000 grid: plain Jacobi hits the cap in every configuration. Gauss-Seidel + pointer jumping converges in ~184 sweeps (3.2 s). Pure parallel speedup 3.3× (Jacobi, kron18) |
| TC | **8.1×** on kron18 (dynamic + degree relabelling, relabelling time included). Static scheduling is capped near 1.7×. The paper's relabelling rule is correct on both graphs |
