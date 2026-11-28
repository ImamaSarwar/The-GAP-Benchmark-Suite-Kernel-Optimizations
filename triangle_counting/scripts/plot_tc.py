#!/usr/bin/env python3
"""Turns results/tc_results.csv into the Triangle Counting tables and plots.

Usage:  python3 scripts/plot_tc.py            (needs pandas + matplotlib)

Writes
  results/tc_timing_table.md         every configuration: kernel, relabel and total time, speedup
  plots/tc_speedup_<graph>.png       speedup vs threads (total time, relabelling included)
  plots/tc_ablation_<graph>.png      V0..V3 at max threads; hatched part = relabelling cost
  plots/tc_relabel_effect.png        relabelling on/off for every graph (dynamic schedule, max threads)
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


path = os.path.join(RES, "tc_results.csv")
if not os.path.exists(path):
    sys.exit("results/tc_results.csv not found - run ./scripts/run_tc.sh first")
df = pd.read_csv(path)

serial = select(df, version="V0").groupby("graph")["total_ms"].median()
tab = (df.groupby(["graph", "version", "schedule", "reorder", "threads"])
         .agg(triangles=("triangles", "first"), runs=("run", "size"),
              kernel_ms=("time_ms", "median"), relabel_ms=("preprocess_ms", "median"),
              total_ms=("total_ms", "median"), verify_ok=("verify_ok", "min"),
              heuristic_says_relabel=("heuristic_says_relabel", "first"))
         .reset_index())
tab["speedup_vs_V0"] = tab.apply(lambda r: round(serial[r.graph] / r.total_ms, 2), axis=1)
tab["efficiency"] = (tab["speedup_vs_V0"] / tab["threads"]).round(2)
for c in ["kernel_ms", "relabel_ms", "total_ms"]:
    tab[c] = tab[c].round(1)
with open(os.path.join(RES, "tc_timing_table.md"), "w") as f:
    f.write("# Triangle Counting timing (median of trials)\n\n")
    f.write("total_ms = kernel + relabelling (GAP rule: relabelling time counts for TC). "
            "Speedup = serial V0 total / this total.\n\n")
    f.write(to_md(tab))

LINES = [  # (label, schedule, reorder)
    ("V1 static", "static", 0),
    ("V2 dynamic,64", "dynamic", 0),
    ("guided", "guided", 0),
    ("edge-balanced", "edge", 0),
    ("V3 dynamic + relabel (incl. relabel time)", "dynamic", 1),
]

for g in sorted(df.graph.unique()):
    dg = df[df.graph == g]
    threads = sorted(dg[dg.version != "V0"].threads.unique())
    tmax = max(threads)
    base = serial[g]

    fig, ax = plt.subplots(figsize=(6.2, 4))
    ax.plot([1, tmax], [1, tmax], ls="--", color=GRAY, lw=1.2, label="ideal")
    for i, (lab, sch, r) in enumerate(LINES):
        s = select(dg, schedule=sch, reorder=r).groupby("threads")["total_ms"].median()
        if len(s):
            ax.plot(s.index, base / s.values, marker=MARKERS[i], color=COLORS[i], label=lab)
    ax.set_xticks(threads)
    ax.set_xlabel("threads"); ax.set_ylabel("speedup vs serial V0 (total time)")
    ax.set_title(f"TC speedup - {g}", color=TEXT, loc="left")
    ax.legend(frameon=False, fontsize=8)
    fig.savefig(os.path.join(PLOTS, f"tc_speedup_{g}.png")); plt.close(fig)

    fig, ax = plt.subplots(figsize=(6.5, 3.8))
    bars = [("V0 serial", select(dg, version="V0"))] + \
           [(lab.split(" (")[0], select(dg, schedule=sch, reorder=r, threads=tmax)) for lab, sch, r in LINES]
    labels = [b[0] for b in bars]
    kern = [b[1].time_ms.median() for b in bars]
    pre = [b[1].preprocess_ms.median() for b in bars]
    xs = range(len(bars))
    ax.bar(xs, kern, color=[GRAY] + COLORS[:len(LINES)], width=0.6, label="kernel")
    px = [x for x, p in zip(xs, pre) if p > 0]
    if px:
        ax.bar(px, [pre[x] for x in px], bottom=[kern[x] for x in px], color="none", edgecolor=TEXT,
               hatch="///", width=0.6, label="relabelling")
    for x, k, p in zip(xs, kern, pre):
        ax.text(x, k + p, f"{k + p:.0f}", ha="center", va="bottom", fontsize=8, color=TEXT)
    ax.set_ylim(0, max(k + p for k, p in zip(kern, pre)) * 1.15)
    ax.set_xticks(list(xs)); ax.set_xticklabels(labels, rotation=15, ha="right", fontsize=8)
    ax.set_ylabel("median time (ms)")
    ax.set_title(f"TC versions at {tmax} threads - {g}", color=TEXT, loc="left")
    ax.legend(frameon=False, fontsize=8)
    fig.savefig(os.path.join(PLOTS, f"tc_ablation_{g}.png")); plt.close(fig)

# relabelling on/off per graph (dynamic schedule, max threads, total time)
graphs = sorted(df.graph.unique())
fig, ax = plt.subplots(figsize=(1.8 + 1.4 * len(graphs), 3.8))
w = 0.38
for k, g in enumerate(graphs):
    dg = df[df.graph == g]
    tmax = dg[dg.version != "V0"].threads.max()
    off = select(dg, schedule="dynamic", reorder=0, threads=tmax)["total_ms"].median()
    on = select(dg, schedule="dynamic", reorder=1, threads=tmax)
    on_k, on_p = on["time_ms"].median(), on["preprocess_ms"].median()
    ax.bar(k - w / 2, off, width=w, color=COLORS[1], label="no relabelling" if k == 0 else None)
    ax.bar(k + w / 2, on_k, width=w, color=COLORS[4], label="relabelled: kernel" if k == 0 else None)
    ax.bar(k + w / 2, on_p, bottom=on_k, width=w, color="none", edgecolor=TEXT, hatch="///",
           label="relabelled: relabel cost" if k == 0 else None)
    heur = "GAP rule: relabel" if dg.heuristic_says_relabel.iloc[0] == 1 else "GAP rule: don't"
    ax.text(k, max(off, on_k + on_p) * 1.03, heur, ha="center", fontsize=8, color=TEXT)
ax.set_xticks(range(len(graphs))); ax.set_xticklabels(graphs)
ax.set_ylabel("median total time (ms)")
ax.set_title("Effect of degree relabelling (dynamic, max threads)", color=TEXT, loc="left")
ax.legend(frameon=False, fontsize=8, loc="upper left", bbox_to_anchor=(1.0, 1.0))
fig.savefig(os.path.join(PLOTS, "tc_relabel_effect.png")); plt.close(fig)

print("TC tables in results/, plots in plots/")
