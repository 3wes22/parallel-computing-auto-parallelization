#!/usr/bin/env python3
"""Convert benchmark CSV files into summary CSVs and speedup plots."""

import argparse
import csv
from collections import defaultdict
from pathlib import Path


def read_rows(path: Path):
    with path.open(newline="") as handle:
        yield from csv.DictReader(handle)


def write_summary(rows, output: Path) -> None:
    baseline = {}
    grouped = defaultdict(list)
    for row in rows:
        key = (row["kernel"], row["size"])
        grouped[(row["implementation"], row["kernel"], row["size"], row["threads_or_ranks"])].append(
            float(row["seconds"])
        )
        if row["implementation"] == "serial":
            baseline[key] = float(row["seconds"])

    with output.open("w", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["implementation", "kernel", "size", "workers", "median_seconds", "speedup"])
        for (implementation, kernel, size, workers), values in sorted(grouped.items()):
            values = sorted(values)
            median = values[len(values) // 2]
            base = baseline.get((kernel, size), median)
            speedup = base / median if median > 0 else 0.0
            writer.writerow([implementation, kernel, size, workers, f"{median:.8f}", f"{speedup:.4f}"])


def maybe_plot(summary: Path, figures_dir: Path) -> None:
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib not installed; summary CSV was generated without plots")
        return

    data = defaultdict(list)
    with summary.open(newline="") as handle:
        for row in csv.DictReader(handle):
            if row["workers"].isdigit():
                data[(row["implementation"], row["kernel"])].append(
                    (int(row["workers"]), float(row["speedup"]))
                )

    figures_dir.mkdir(parents=True, exist_ok=True)
    for (implementation, kernel), points in data.items():
        if implementation == "serial":
            continue
        points.sort()
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        plt.figure()
        plt.plot(xs, ys, marker="o")
        plt.xlabel("Workers")
        plt.ylabel("Speedup vs serial")
        plt.title(f"{implementation} {kernel}")
        plt.grid(True)
        plt.savefig(figures_dir / f"{implementation}_{kernel}_speedup.pdf")
        plt.close()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("csv", type=Path)
    parser.add_argument("--out", type=Path, default=Path("results/raw/summary.csv"))
    parser.add_argument("--figures", type=Path, default=Path("results/figures"))
    args = parser.parse_args()

    rows = list(read_rows(args.csv))
    write_summary(rows, args.out)
    maybe_plot(args.out, args.figures)
    print(f"Wrote {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
