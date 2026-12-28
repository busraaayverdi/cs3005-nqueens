"""Draws the report charts from results/*.csv.  Needs: pip install matplotlib
Run from the project folder: python3 tools/plot.py"""
import collections, csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

COLOR = {"A": "#257de0", "B": "#f47230", "C": "#00b894", "D": "#f2a600", "RANDOM": "#ee7fac"}
LABEL = {"A": "A", "B": "B", "C": "C", "D": "D", "RANDOM": "Random"}
INK, MUTED, GRID = "#1a1a1a", "#666666", "#e6e6e6"
plt.rcParams.update({"font.size": 10, "text.color": INK, "axes.labelcolor": INK, "xtick.color": MUTED,
                     "ytick.color": MUTED, "axes.edgecolor": "#bbbbbb", "axes.spines.top": False,
                     "axes.spines.right": False, "axes.axisbelow": True, "axes.titlesize": 11})
runs = list(csv.DictReader(open("results/runs.csv")))

def pick(n, config):
    return [r for r in runs if r["n"] == str(n) and r["config"] == config]

# Figure 1: success rate
fig, axes = plt.subplots(1, 4, figsize=(9, 2.9), sharey=True)
for ax, n in zip(axes, (4, 8, 16, 32)):
    rates = [100 * sum(r["success"] == "1" for r in pick(n, c)) / len(pick(n, c)) for c in COLOR]
    ax.bar(range(5), rates, width=0.62, color="#257de0")
    for i, v in enumerate(rates):
        ax.text(i, v + 2, f"{v:.0f}", ha="center", fontsize=9)
    ax.set_xticks(range(5), ["A", "B", "C", "D", "Rand."])
    ax.set_title(f"N = {n}")
    ax.set_ylim(0, 112)
    ax.grid(axis="y", color=GRID)
    ax.tick_params(length=0)
axes[0].set_ylabel("Solved runs (%)")
fig.tight_layout()
fig.savefig("charts/success_rate.png", dpi=200)

# Figure 2: share of runs solved within x evaluations
fig, axes = plt.subplots(1, 2, figsize=(9, 3.6), sharey=True)
for ax, n in zip(axes, (16, 32)):
    for c in COLOR:
        group = pick(n, c)
        budget = int(group[0]["budget"])
        solved = sorted(int(r["evaluations"]) for r in group if r["success"] == "1")
        xs, ys = [100] + solved + [budget], [100 * i / len(group) for i in range(len(solved) + 1)]
        ys.append(ys[-1])
        ax.step(xs, ys, where="post", color=COLOR[c], lw=2, label=LABEL[c])
        ax.annotate(LABEL[c], (budget, ys[-1]), xytext=(5, 0), textcoords="offset points", va="center", fontsize=9)
    ax.set_xscale("log")
    ax.set_title(f"N = {n} (budget {budget:,})")
    ax.set_xlabel("Fitness evaluations (log scale)")
    ax.grid(color=GRID)
axes[0].set_ylabel("Runs solved so far (%)")
axes[0].legend(frameon=False, loc="upper left", fontsize=9)
fig.tight_layout()
fig.savefig("charts/solved_over_time.png", dpi=200)

# Figure 3: convergence at N = 32, using only runs that are still active
logs = collections.defaultdict(list)
for r in csv.DictReader(open("results/generations.csv")):
    name = r["run_id"].split("_")
    if name[1] == "N32":
        logs[(name[0], name[2])].append(int(r["best"]))
fig, (top, low) = plt.subplots(2, 1, figsize=(8, 5.2), sharex=True, height_ratios=[2, 1])
for c in "ABCD":
    group = [v for (name, _), v in logs.items() if name == c]
    xs = [g for g in range(0, 1001)]
    active = [[v[g] for v in group if len(v) > g] for g in xs]
    # x + 1, because a log axis cannot show generation 0
    top.plot([g + 1 for g in xs], [sum(a) / len(a) for a in active], color=COLOR[c], lw=2, label=c)
    low.plot([g + 1 for g in xs], [len(a) for a in active], color=COLOR[c], lw=2)
    low.annotate(c, (1001, len(active[-1])), xytext=(5, {"B": -3, "C": 4}.get(c, 0)), textcoords="offset points", va="center", fontsize=9)
top.set_ylabel("Mean best conflicts\n(active runs)")
low.set_ylabel("Active runs")
low.set_ylim(0, 32)
low.set_xlabel("Generation + 1 (log scale)")
low.set_xscale("log")
for ax in (top, low):
    ax.grid(color=GRID)
top.legend(frameon=False, title="Configuration")
fig.tight_layout()
fig.savefig("charts/convergence_n32.png", dpi=200)
