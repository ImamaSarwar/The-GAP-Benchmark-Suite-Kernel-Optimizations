#!/usr/bin/env python3
"""Turns results/*.csv into the tables and plots for the report.

Usage:  python3 scripts/plot_pr.py            (needs pandas + matplotlib)

Writes
  results/pr_iteration_table.csv / .md   Jacobi vs Gauss-Seidel iterations per configuration
  results/pr_timing_table.md             median kernel time, speedup, efficiency
  results/pr_stress_table.md             d = 0.99 / 0.999 runs (cap)
  plots/speedup_<graph>.png              speedup vs threads, V1..V5
  plots/ablation_<graph>.png             median time at max threads, V0..V5
  plots/iterations_<graph>.png           iterations vs threads, Jacobi vs Gauss-Seidel
  plots/residual_<graph>.png             residual vs iteration (log), Jacobi vs Gauss-Seidel
  plots/stress_residual_<graph>.png      residual vs iteration for d = 0.99 / 0.999
"""
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
RES = os.path.join(ROOT, "results")
PLOTS = os.path.join(ROOT, "plots")
os.makedirs(PLOTS, exist_ok=True)

# fixed categorical order (colour follows the series, never its rank)
COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]
MARKERS = ["o", "s", "^", "D", "v", "P"]
GRAY = "#8a8a8a"
TEXT = "#333333"

plt.rcParams.update({
    "figure.dpi": 150, "savefig.bbox": "tight", "font.size": 10,
    "axes.edgecolor": "#cccccc", "axes.labelcolor": TEXT, "xtick.color": TEXT, "ytick.color": TEXT,
    "axes.grid": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.8,
    "axes.axisbelow": True, "axes.spines.top": False, "axes.spines.right": False, "lines.linewidth": 2, "lines.markersize": 6,
})


def load(name):
    path = os.path.join(RES, name)
    if not os.path.exists(path):
        return None
    return pd.read_csv(path)


def to_md(df):
    cols = list(df.columns)
    lines = ["| " + " | ".join(map(str, cols)) + " |", "|" + "---|" * len(cols)]
    for _, row in df.iterrows():
        lines.append("| " + " | ".join(str(row[c]) for c in cols) + " |")
    return "\n".join(lines) + "\n"


df = load("pr_results.csv")
if df is None:
    sys.exit("results/pr_results.csv not found - run ./scripts/run_pr.sh first")

# ---------------------------------------------------------------- iteration table
keys = ["graph", "method", "schedule", "reorder", "threads"]
it = (df.groupby(keys)
        .agg(runs=("iterations", "size"),
             iter_min=("iterations", "min"),
             iter_median=("iterations", "median"),
             iter_max=("iterations", "max"),
             converged=("converged", lambda s: "yes" if (s == "yes").all()
                        else ("no" if (s == "no").all() else "some")),
             final_residual=("final_residual", "median"),
             time_ms_median=("time_ms", "median"))
        .reset_index())
it["iter_median"] = it["iter_median"].round(1)
it["final_residual"] = it["final_residual"].map(lambda x: f"{x:.2e}")
it["time_ms_median"] = it["time_ms_median"].round(2)
it.to_csv(os.path.join(RES, "pr_iteration_table.csv"), index=False)
with open(os.path.join(RES, "pr_iteration_table.md"), "w") as f:
    f.write("# PageRank: iterations to converge (cap = %d)\n\n" % df["max_iter"].iloc[0])
    f.write("Jacobi: one value per configuration (deterministic). "
            "Gauss-Seidel: min / median / max over the trials.\n\n")
    f.write(to_md(it))

# ---------------------------------------------------------------- timing table
serial = df[df.version == "V0"].groupby("graph")["time_ms"].median()
tim = (df.groupby(["graph", "version", "method", "schedule", "reorder", "threads"])
         .agg(time_ms=("time_ms", "median"), total_ms=("total_ms", "median"),
              iterations=("iterations", "median"))
         .reset_index())
tim["speedup"] = tim.apply(lambda r: serial.get(r.graph, float("nan")) / r.time_ms, axis=1).round(2)
tim["efficiency"] = (tim["speedup"] / tim["threads"]).round(2)
tim["time_per_iter_ms"] = (tim["time_ms"] / tim["iterations"]).round(3)
tim[["time_ms", "total_ms"]] = tim[["time_ms", "total_ms"]].round(2)
with open(os.path.join(RES, "pr_timing_table.md"), "w") as f:
    f.write("# PageRank timing (median of trials; speedup vs serial V0 kernel time)\n\n")
    f.write("time_ms = kernel only; total_ms = kernel + reordering + mapping scores back.\n\n")
    f.write(to_md(tim))

LADDER = [  # (label, filter) - the version ladder used in the plots
    ("V1 static", dict(method="jacobi", schedule="static", reorder=0)),
    ("V2 dynamic", dict(method="jacobi", schedule="dynamic", reorder=0)),
    ("V3 edge-balanced", dict(method="jacobi", schedule="edge", reorder=0)),
    ("V4 edge + reorder", dict(method="jacobi", schedule="edge", reorder=1)),
    ("V5 Gauss-Seidel (edge-balanced)", dict(method="gs", schedule="edge", reorder=0)),
]


def select(frame, **kw):
    for k, v in kw.items():
        frame = frame[frame[k] == v]
    return frame


for g in sorted(df.graph.unique()):
    dg = df[df.graph == g]
    base = serial.get(g)

    # -- speedup vs threads
    fig, ax = plt.subplots(figsize=(6, 4))
    tmax = dg.threads.max()
    ax.plot([1, tmax], [1, tmax], ls="--", color=GRAY, lw=1.2, label="ideal")
    for i, (lab, flt) in enumerate(LADDER):
        s = select(dg, **flt).groupby("threads")["time_ms"].median()
        if len(s) and base:
            ax.plot(s.index, base / s.values, marker=MARKERS[i], color=COLORS[i], label=lab)
    ax.set_xlabel("threads"); ax.set_ylabel("speedup vs serial V0 (kernel time)")
    ax.set_title(f"PageRank speedup - {g}", color=TEXT, loc="left")
    ax.set_xticks(sorted(dg.threads.unique()))
    ax.legend(frameon=False, fontsize=8)
    fig.savefig(os.path.join(PLOTS, f"speedup_{g}.png")); plt.close(fig)

    # -- ablation at max threads
    fig, ax = plt.subplots(figsize=(6.5, 3.8))
    labels, kern, pre = ["V0 serial"], [base], [0.0]
    for lab, flt in LADDER:
        s = select(dg, threads=tmax, **flt)
        labels.append(lab.split(" (")[0])
        kern.append(s["time_ms"].median()); pre.append(s["preprocess_ms"].median())
    xs = range(len(labels))
    ax.bar(xs, kern, color=[GRAY] + COLORS[:len(LADDER)], width=0.6, label="kernel")
    ax.bar(xs, pre, bottom=kern, color="none", edgecolor=TEXT, hatch="///", width=0.6,
           label="reordering + mapping")
    for x, k, p in zip(xs, kern, pre):
        ax.text(x, k + p, f"{k:.0f}", ha="center", va="bottom", fontsize=8, color=TEXT)
    ax.set_xticks(list(xs)); ax.set_xticklabels(labels, rotation=20, ha="right", fontsize=8)
    ax.set_ylabel("median time (ms)")
    ax.set_title(f"Version ladder at {tmax} threads - {g}", color=TEXT, loc="left")
    ax.legend(frameon=False, fontsize=8)
    fig.savefig(os.path.join(PLOTS, f"ablation_{g}.png")); plt.close(fig)

    # -- iterations vs threads: Jacobi vs Gauss-Seidel per (schedule, reorder)
    fig, ax = plt.subplots(figsize=(6.5, 4))
    i = 0
    for sch in ["static", "dynamic", "edge"]:
        for r in [0, 1]:
            s = select(dg, method="gs", schedule=sch, reorder=r)
            if s.empty:
                continue
            q = s.groupby("threads")["iterations"].agg(["min", "median", "max"])
            ax.errorbar(q.index, q["median"], yerr=[q["median"] - q["min"], q["max"] - q["median"]],
                        marker=MARKERS[i % 6], color=COLORS[i % 6], capsize=3,
                        label=f"GS {sch}{' + reorder' if r else ''}")
            i += 1
    j = select(dg, method="jacobi").groupby("threads")["iterations"].median()
    ax.plot(j.index, j.values, ls="--", color=TEXT, lw=2.5, marker="X", markersize=8, zorder=10,
            label="Jacobi (every config)")
    ax.set_xlabel("threads"); ax.set_ylabel("iterations to converge (median, min-max bars)")
    ax.set_xticks(sorted(dg.threads.unique()))
    ax.set_title(f"Jacobi vs Gauss-Seidel iterations - {g}", color=TEXT, loc="left")
    ax.legend(frameon=False, fontsize=7, ncol=3, loc="upper center", bbox_to_anchor=(0.5, -0.16))
    fig.savefig(os.path.join(PLOTS, f"iterations_{g}.png")); plt.close(fig)

tr = load("pr_trace.csv")
if tr is not None:
    for g in sorted(tr.graph.unique()):
        t = tr[(tr.graph == g)]
        tmax = t.threads.max()
        fig, ax = plt.subplots(figsize=(6, 4))
        series = [("Jacobi", dict(method="jacobi", schedule="static", reorder=0, threads=tmax)),
                  ("Gauss-Seidel", dict(method="gs", schedule="static", reorder=0, threads=tmax)),
                  ("Gauss-Seidel + reorder", dict(method="gs", schedule="static", reorder=1, threads=tmax)),
                  ("Gauss-Seidel, 1 thread", dict(method="gs", schedule="static", reorder=0, threads=1))]
        for i, (lab, flt) in enumerate(series):
            s = select(t, **flt)
            if len(s):
                ax.semilogy(s.iteration, s.residual, marker=MARKERS[i], markersize=4, color=COLORS[i], label=lab)
        ax.axhline(1e-4, color=GRAY, ls=":", lw=1.2)
        ax.text(ax.get_xlim()[1], 1e-4, " tol 1e-4", va="bottom", ha="right", fontsize=8, color=TEXT)
        ax.set_xlabel("iteration"); ax.set_ylabel("residual  sum |r_new - r_old|  (log)")
        ax.set_title(f"Convergence, static schedule - {g}", color=TEXT, loc="left")
        ax.legend(frameon=False, fontsize=8)
        fig.savefig(os.path.join(PLOTS, f"residual_{g}.png")); plt.close(fig)

st = load("pr_stress.csv")
if st is not None:
    cols = ["graph", "d", "tol", "method", "reorder", "threads", "iterations", "converged",
            "final_residual", "time_ms"]
    with open(os.path.join(RES, "pr_stress_table.md"), "w") as f:
        f.write("# Stress runs: high damping, tol 1e-8, cap %d\n\n" % st["max_iter"].iloc[0])
        f.write(to_md(st[cols]))
    stt = load("pr_stress_trace.csv")
    if stt is not None:
        for g in sorted(stt.graph.unique()):
            fig, ax = plt.subplots(figsize=(6, 4))
            i = 0
            for d in sorted(stt.d.unique()):
                for m in ["jacobi", "gs"]:
                    s = select(stt[stt.graph == g], d=d, method=m, reorder=0)
                    if len(s):
                        ax.semilogy(s.iteration, s.residual, color=COLORS[i],
                                    label=f"{'Jacobi' if m == 'jacobi' else 'Gauss-Seidel'}, d = {d}")
                        i += 1
            ax.axhline(1e-8, color=GRAY, ls=":", lw=1.2)
            ax.axvline(st["max_iter"].iloc[0], color=GRAY, ls="--", lw=1.2)
            ax.text(st["max_iter"].iloc[0], ax.get_ylim()[1], "cap ", ha="right", va="top", fontsize=8, color=TEXT)
            ax.set_xlabel("iteration"); ax.set_ylabel("residual (log)")
            ax.set_title(f"High damping stress test - {g}", color=TEXT, loc="left")
            ax.legend(frameon=False, fontsize=8)
            fig.savefig(os.path.join(PLOTS, f"stress_residual_{g}.png")); plt.close(fig)

print("tables in results/, plots in plots/")
