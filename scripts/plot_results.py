"""Построение графиков по CSV из search_benchmark."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read_results(csv_path):
    results = {}
    with csv_path.open(encoding="utf-8", newline="") as source:
        for row in csv.DictReader(source):
            size = int(row["text_size"])
            results.setdefault(size, []).append(row)

    for rows in results.values():
        rows.sort(key=lambda row: int(row["threads"]))
    return results


def save_plot(results, metric, title, y_label, output_path):
    figure, axes = plt.subplots(figsize=(8, 4.5), constrained_layout=True)
    thread_counts = set()

    for size, rows in sorted(results.items()):
        threads = [int(row["threads"]) for row in rows]
        values = [float(row[metric]) for row in rows]
        thread_counts.update(threads)
        label = f"{size:,} байт".replace(",", " ")
        axes.plot(threads, values, marker="o", label=label)

    axes.set_title(title)
    axes.set_xlabel("Число потоков")
    axes.set_ylabel(y_label)
    axes.set_xticks(sorted(thread_counts))
    if metric == "mean_time_ms":
        axes.set_yscale("log")
    axes.grid(alpha=0.3)
    axes.legend()
    figure.savefig(output_path, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv_path", type=Path, help="Путь к CSV с результатами")
    parser.add_argument("output_dir", type=Path, nargs="?", default=Path("results/plots"))
    args = parser.parse_args()

    results = read_results(args.csv_path)
    if not results:
        parser.error("CSV не содержит замеров")
    args.output_dir.mkdir(parents=True, exist_ok=True)

    save_plot(results, "mean_time_ms", "Время выполнения", "Среднее время, мс",
              args.output_dir / "time.png")
    save_plot(results, "speedup", "Ускорение", "Ускорение, раз",
              args.output_dir / "speedup.png")
    save_plot(results, "efficiency", "Эффективность распараллеливания", "Эффективность, доля",
              args.output_dir / "efficiency.png")
    print(f"Графики сохранены в {args.output_dir}")


if __name__ == "__main__":
    main()
