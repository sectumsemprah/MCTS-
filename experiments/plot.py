import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def read(source, name):
    with (source / f"{name}.csv").open(newline="") as stream:
        return list(csv.DictReader(stream))


def values(rows, algo, budget, field):
    return [int(r[field]) for r in rows if r["algorithm"] == algo and int(r["budget"]) == budget]


def structure(output):
    fig, axes = plt.subplots(1, 2, figsize=(9, 3.4))
    paths = ["X1 O2 X5", "X5 O3 X1"]
    for ax, shared in zip(axes, [False, True]):
        ax.set(xlim=(0, 1), ylim=(0, 1), title="DAG-UCT" if shared else "Tree-UCT")
        ax.axis("off")
        for j, path in enumerate(paths):
            x = .25 + j * .5
            target = .5 if shared else x
            ax.text(x, .82, path, ha="center", bbox={"boxstyle": "round", "fc": "#dceaf5"})
            ax.annotate("", (target, .31), (x, .73), arrowprops={"arrowstyle": "->", "color": "#314b62"})
            ax.text((target + x) / 2 + (-.06 if j == 0 else .06), .51,
                    "O3" if j == 0 else "O2", ha="center")
        for x in ([.5] if shared else [.25, .75]):
            ax.text(x, .24, "1220100001", ha="center", bbox={"boxstyle": "round", "fc": "#dcefe7"})
    fig.tight_layout()
    fig.savefig(output / "transposition.svg")
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    source = args.source
    search, time, memory, matches = [read(source, name) for name in ("search", "time", "memory", "matches")]
    budgets = sorted({int(r["budget"]) for r in search})
    structure(args.output)
    panels = [
        (search, "optimal", "Minimax-optimal move (%)", 0, 100),
        (matches, "outcome", "Win vs random (%)", 0, 100),
        (search, "nodes", "Stored nodes (mean)", 0, 1),
        (search, "hits", "Transposition hits / lookups (%)", 0, 100),
        (time, "elapsed_ns", "Elapsed time (µs, median and IQR)", 1, .001),
        (memory, "peak_bytes", "Peak allocation (KiB, median and IQR)", 1, 1 / 1024),
    ]
    fig, axes = plt.subplots(3, 2, figsize=(9, 9))
    for ax, (rows, field, title, spread, scale) in zip(axes.flat, panels):
        for algorithm, color, marker in (("tree", "#255d86", "o"), ("dag", "#a64d2d", "s")):
            if field == "hits" and algorithm == "tree":
                continue
            times, lower, upper = [], [], []
            for budget in budgets:
                data = values(rows, algorithm, budget, field)
                if field == "hits":
                    center = sum(data) / sum(values(rows, algorithm, budget, "lookups"))
                elif field == "outcome":
                    center = data.count(1) / len(data)
                elif spread:
                    q1, center, q3 = np.percentile(data, [25, 50, 75])
                    lower.append(q1 * scale)
                    upper.append(q3 * scale)
                else:
                    center = np.mean(data)
                times.append(center * scale)
            ax.plot(budgets, times, marker=marker, color=color, label=algorithm.upper())
            if spread:
                ax.fill_between(budgets, lower, upper, color=color, alpha=.16)
        ax.set(xscale="log", xticks=budgets, xticklabels=budgets, title=title)
        ax.set_xlabel("Simulations per move")
        ax.grid(axis="y", alpha=.25)
        ax.spines[["top", "right"]].set_visible(False)
        ax.legend(frameon=False)
    fig.tight_layout()
    fig.savefig(args.output / "comparison.svg")
    plt.close(fig)


if __name__ == "__main__":
    main()
