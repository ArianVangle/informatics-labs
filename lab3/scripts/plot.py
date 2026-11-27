import csv
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_PATH = os.path.join(ROOT, "results", "results.csv")
PNG_PATH = os.path.join(ROOT, "results", "time.png")

ORDERS = [("ascending", "по возрастанию веса"), ("descending", "по убыванию веса"), ("random", "случайный")]
COLORS = ["#eb6834", "#2a78d6", "#3a9d5d", "#8e5cc4"]
MARKERS = ["s", "o", "^", "D"]

try:
    with open(CSV_PATH, encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
except FileNotFoundError:
    print("results/results.csv не найден, сначала запустите замеры")
    sys.exit(1)

algorithms = []
for row in rows:
    if row["algorithm"] not in algorithms:
        algorithms.append(row["algorithm"])

figure, axes = plt.subplots(1, len(ORDERS), figsize=(15, 5))
for ax, (order, order_name) in zip(axes, ORDERS):
    for index, algorithm in enumerate(algorithms):
        points = sorted((int(r["edges"]), float(r["ms"])) for r in rows
                        if r["algorithm"] == algorithm and r["order"] == order)
        ax.plot([p[0] for p in points], [p[1] for p in points], label=algorithm,
                color=COLORS[index % len(COLORS)], marker=MARKERS[index % len(MARKERS)], markersize=4)
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_title(f"порядок ребер: {order_name}")
    ax.set_xlabel("число ребер E (вершин E/4)")
    ax.set_ylabel("время, мс")
    ax.grid(True, which="major", color="#e4e3df")
    ax.legend(frameon=False)
figure.tight_layout()
figure.savefig(PNG_PATH, dpi=120)
print("график:", PNG_PATH)
