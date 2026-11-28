#!/usr/bin/env python3
"""Turns results/cc_results.csv into the Connected Components tables and plots.

Usage:  python3 scripts/plot_cc.py            (needs pandas + matplotlib)

Writes
  results/cc_iteration_table.csv / .md    sweeps per configuration (min / median / max), converged
  results/cc_timing_table.md              median time, speedup vs serial V0
  plots/cc_iterations_<graph>.png         sweeps vs threads for the four variants
  plots/cc_time_<graph>.png               time at max threads for each variant (cap runs hatched)
  plots/cc_speedup_<graph>.png            speedup vs threads (graphs where V0 converges)
  plots/cc_changes_<graph>.png            labels changed per sweep (log), max threads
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

COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]
MARKERS = ["o", "s", "^", "D", "v", "P"]
GRAY = "#8a8a8a"
TEXT = "#333333"
plt.rcParams.update({
    "figure.dpi": 150, "savefig.bbox": "tight", "font.size": 10,
    "axes.edgecolor": "#cccccc", "axes.labelcolor": TEXT, "xtick.color": TEXT, "ytick.color": TEXT,
    "axes.grid": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.8, "axes.axisbelow": True,
    "axes.spines.top": False, "axes.spines.right": False, "lines.linewidth": 2, "lines.markersize": 6,
})

VARIANTS = [  # (label, method, jump) - fixed order = fixed colour
    ("Jacobi", "jacobi", 0),
    ("Jacobi + pointer jumping", "jacobi", 1),
    ("Gauss-Seidel", "gs", 0),
    ("Gauss-Seidel + pointer jumping", "gs", 1),
]


def to_md(df):
    cols = list(df.columns)
    lines = ["| " + " | ".join(map(str, cols)) + " |", "|" + "---|" * len(cols)]
    for _, row in df.iterrows():
        lines.append("| " + " | ".join(str(row[c]) for c in cols) + " |")
    return "\n".join(lines) + "\n"


def select(frame, **kw):
    for k, v in kw.items():
        frame = frame[frame[k] == v]
    return frame


path = os.path.join(RES, "cc_results.csv")
if not os.path.exists(path):
    sys.exit("results/cc_results.csv not found - run ./scripts/run_cc.sh first")
df = pd.read_csv(path)
cap = int(df["max_iter"].iloc[0])

keys = ["graph", "method", "jump", "schedule", "reorder", "threads"]
it = (df.groupby(keys)
        .agg(runs=("iterations", "size"), iter_min=("iterations", "min"),
             iter_median=("iterations", "median"), iter_max=("iterations", "max"),
             converged=("converged", lambda s: "yes" if (s == "yes").all()
                        else ("no" if (s == "no").all() else "some")),
             last_changes=("last_changes", "median"),
             verify_ok=("verify_ok", "min"),
             time_ms_median=("time_ms", "median"))
        .reset_index())
it["time_ms_median"] = it["time_ms_median"].round(2)
it.to_csv(os.path.join(RES, "cc_iteration_table.csv"), index=False)
with open(os.path.join(RES, "cc_iteration_table.md"), "w") as f:
    f.write(f"# Connected Components: sweeps to converge (cap = {cap})\n\n")
    f.write("A sweep count includes the final sweep that changes nothing. converged = no means the run hit "
            "the cap; verify_ok = 0 then shows the labels are not finished.\n\n")
    f.write(to_md(it))

serial = df[df.version.isin(["V0"])].groupby("graph")["time_ms"].median()
serial_ok = df[df.version.isin(["V0"])].groupby("graph")["converged"].apply(lambda s: (s == "yes").all())
tim = (df.groupby(["graph", "version"] + keys[1:])
         .agg(time_ms=("time_ms", "median"), total_ms=("total_ms", "median"),
              iterations=("iterations", "median"),
              converged=("converged", lambda s: "yes" if (s == "yes").all() else "no"))
         .reset_index())
tim["speedup_vs_V0"] = tim.apply(
    lambda r: round(serial[r.graph] / r.time_ms, 2) if serial_ok.get(r.graph, False) else "V0 hit cap", axis=1)
tim[["time_ms", "total_ms"]] = tim[["time_ms", "total_ms"]].round(2)
with open(os.path.join(RES, "cc_timing_table.md"), "w") as f:
    f.write("# Connected Components timing (median of trials)\n\n")
    f.write("time_ms = kernel only; total_ms adds reordering + mapping labels back. "
            "Speedup is not defined where serial V0 hit the cap.\n\n")
    f.write(to_md(tim))

for g in sorted(df.graph.unique()):
    dg = df[df.graph == g]
    sched = "edge" if "edge" in set(dg.schedule) else "static"
    threads = sorted(t for t in dg.threads.unique())
    tmax = max(threads)

    # sweeps vs threads
    fig, ax = plt.subplots(figsize=(6.2, 4))
    for i, (lab, m, j) in enumerate(VARIANTS):
        s = select(dg, method=m, jump=j, schedule=sched, reorder=0)
        if s.empty:
            continue
        q = s.groupby("threads")["iterations"].agg(["min", "median", "max"])
        ax.errorbar(q.index, q["median"], yerr=[q["median"] - q["min"], q["max"] - q["median"]],
                    marker=MARKERS[i], color=COLORS[i], capsize=3, label=lab)
    if dg.iterations.max() > 50 * max(1, dg.iterations.min()):
        ax.set_yscale("log")   # sweeps range from a few to the cap: log keeps both readable
    if dg.iterations.max() >= cap:
        ax.axhline(cap, color=GRAY, ls="--", lw=1.2)
        ax.text(threads[0], cap, f" cap {cap}", va="bottom", fontsize=8, color=TEXT)
    ax.set_xticks(threads)
    ax.set_xlabel("threads"); ax.set_ylabel("sweeps (median, min-max bars)")
    ax.set_title(f"CC sweeps to converge - {g} ({sched} schedule)", color=TEXT, loc="left")
    ax.legend(frameon=False, fontsize=8, loc="upper left", bbox_to_anchor=(1.0, 1.0))
    fig.savefig(os.path.join(PLOTS, f"cc_iterations_{g}.png")); plt.close(fig)

    # time at max threads, per variant
    fig, ax = plt.subplots(figsize=(6.5, 3.8))
    labels, vals, conv = [], [], []
    v0 = select(dg, version="V0")
    if len(v0):
        labels.append("V0 serial"); vals.append(v0.time_ms.median()); conv.append((v0.converged == "yes").all())
    for lab, m, j in VARIANTS:
        s = select(dg, method=m, jump=j, schedule=sched, reorder=0, threads=tmax)
        if len(s):
            labels.append(lab.replace(" + pointer jumping", " + jump"))
            vals.append(s.time_ms.median()); conv.append((s.converged == "yes").all())
    cols = [GRAY] + COLORS[:len(labels) - 1]
    for x, (v, c, okc) in enumerate(zip(vals, cols, conv)):
        ax.bar(x, v, color=c if okc else "white", edgecolor=c if okc else TEXT,
               hatch=None if okc else "///", width=0.6)
        ax.text(x, v, f"{v:.0f}" + ("" if okc else "\nhit cap"), ha="center", va="bottom", fontsize=8, color=TEXT)
    ax.set_xticks(range(len(labels))); ax.set_xticklabels(labels, rotation=15, ha="right", fontsize=8)
    ax.set_ylim(0, max(vals) * 1.18)
    ax.set_ylabel("median kernel time (ms)")
    ax.set_title(f"CC time at {tmax} threads - {g}\n(hatched = hit the cap, not converged)", color=TEXT, loc="left", fontsize=10)
    fig.savefig(os.path.join(PLOTS, f"cc_time_{g}.png")); plt.close(fig)

    # speedup (only meaningful if serial converged)
    if serial_ok.get(g, False):
        fig, ax = plt.subplots(figsize=(6, 4))
        ax.plot([1, tmax], [1, tmax], ls="--", color=GRAY, lw=1.2, label="ideal")
        for i, (lab, m, j) in enumerate(VARIANTS):
            s = select(dg, method=m, jump=j, schedule=sched, reorder=0).groupby("threads")["time_ms"].median()
            if len(s):
                ax.plot(s.index, serial[g] / s.values, marker=MARKERS[i], color=COLORS[i], label=lab)
        ax.set_xticks(threads)
        ax.set_xlabel("threads"); ax.set_ylabel("speedup vs serial V0")
        ax.set_title(f"CC speedup - {g} ({sched} schedule)", color=TEXT, loc="left")
        ax.legend(frameon=False, fontsize=8)
        fig.savefig(os.path.join(PLOTS, f"cc_speedup_{g}.png")); plt.close(fig)

tpath = os.path.join(RES, "cc_trace.csv")
if os.path.exists(tpath):
    tr = pd.read_csv(tpath)
    for g in sorted(tr.graph.unique()):
        t = tr[tr.graph == g]
        sched = "edge" if "edge" in set(t.schedule) else "static"
        tmax = t.threads.max()
        fig, ax = plt.subplots(figsize=(6.2, 4))
        for i, (lab, m, j) in enumerate(VARIANTS):
            s = select(t, method=m, jump=j, schedule=sched, reorder=0, threads=tmax)
            s = s[s.changes > 0]
            if len(s):
                ax.semilogy(s.iteration, s.changes, color=COLORS[i], label=lab,
                            marker=MARKERS[i] if len(s) < 40 else None, markersize=4)
        ax.set_xlabel("sweep"); ax.set_ylabel("labels changed in the sweep (log)")
        ax.set_title(f"CC progress per sweep - {g}, {tmax} threads", color=TEXT, loc="left")
        ax.legend(frameon=False, fontsize=8)
        fig.savefig(os.path.join(PLOTS, f"cc_changes_{g}.png")); plt.close(fig)

print("CC tables in results/, plots in plots/")
