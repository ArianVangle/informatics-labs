import csv
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_PATH = os.path.join(ROOT, "results", "results.csv")
PNG_PATH = os.path.join(ROOT, "results", "time.png")

ORDERS = [("sorted", "по алфавиту"), ("reverse", "обратный"), ("random", "случайный")]
COLUMNS = [("build_ms", "построение"), ("search_ms", "поиск всех слов"), ("sort_ms", "вывод по алфавиту")]
STYLE = {"AVL": ("AVL-дерево", "#eb6834", "s"), "hash": ("хеш-таблица", "#2a78d6", "o")}

try:
    with open(CSV_PATH, encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
except FileNotFoundError:
    print("results/results.csv не найден, сначала запустите замеры")
    sys.exit(1)

figure, axes = plt.subplots(len(COLUMNS), len(ORDERS), figsize=(14, 11))
for row_index, (column, column_name) in enumerate(COLUMNS):
    for col_index, (order, order_name) in enumerate(ORDERS):
        ax = axes[row_index][col_index]
        for structure, (label, color, marker) in STYLE.items():
            points = [(int(r["n"]), float(r[column])) for r in rows
                      if r["structure"] == structure and r["order"] == order]
            points.sort()
            ax.plot([p[0] for p in points], [p[1] for p in points],
                    label=label, color=color, marker=marker, markersize=4)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(f"{column_name}, порядок: {order_name}")
        ax.set_xlabel("число слов N")
        ax.set_ylabel("время, мс")
        ax.grid(True, which="major", color="#e4e3df")
        ax.legend(frameon=False)
figure.tight_layout()
figure.savefig(PNG_PATH, dpi=120)
print("график:", PNG_PATH)
