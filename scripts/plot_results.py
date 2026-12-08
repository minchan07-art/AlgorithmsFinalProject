#!/usr/bin/env python3
"""Generate benchmark result charts from the CSV outputs."""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd


ROOT_DIR = Path(__file__).resolve().parent.parent
RESULTS_DIR = ROOT_DIR / "results"
PLOTS_DIR = RESULTS_DIR / "plots"
ALGORITHMS = ("linear_scan", "sorted_array", "trie")
CATEGORIES = ("SHORT", "MEDIUM", "LONG", "NONE")
SIZES = (10_000, 25_000, 50_000, 100_000)
DISPLAY_NAMES = {
    "linear_scan": "Linear Scan",
    "sorted_array": "Sorted Array",
    "trie": "Trie",
}
COLORS = {
    "linear_scan": "#4C78A8",
    "sorted_array": "#F58518",
    "trie": "#54A24B",
}


def require_columns(frame, columns, filename):
    missing = set(columns) - set(frame.columns)
    if missing:
        raise ValueError(f"{filename} is missing required columns: {sorted(missing)}")


def load_data():
    summary_path = RESULTS_DIR / "scaling_summary.csv"
    raw_path = RESULTS_DIR / "benchmark_raw.csv"
    summary = pd.read_csv(summary_path)
    raw = pd.read_csv(raw_path)
    require_columns(
        summary,
        (
            "N",
            "algorithm",
            "build_ms",
            "memory_bytes",
            "avg_ns_medium",
        ),
        summary_path.name,
    )
    require_columns(
        raw,
        ("algorithm", "category", "avg_ns"),
        raw_path.name,
    )

    summary = summary[summary["N"].isin(SIZES)]
    raw = raw[raw["algorithm"].isin(ALGORITHMS) & raw["category"].isin(CATEGORIES)]
    means = raw.groupby(["algorithm", "category"])["avg_ns"].mean().unstack()
    means = means.reindex(index=ALGORITHMS, columns=CATEGORIES)

    scaling_pairs = set(zip(summary["N"], summary["algorithm"]))
    expected_pairs = {(size, algorithm) for size in SIZES for algorithm in ALGORITHMS}
    if scaling_pairs != expected_pairs or summary.duplicated(["N", "algorithm"]).any():
        raise ValueError(
            "scaling_summary.csv must contain exactly one row for each expected "
            "size and algorithm"
        )
    if means.isna().any().any():
        raise ValueError(
            "benchmark_raw.csv must contain latency observations for every "
            "algorithm/category pair"
        )
    if not np.isfinite(means.to_numpy()).all() or (means <= 0).any().any():
        raise ValueError("benchmark_raw.csv contains invalid latency values")
    if not np.isfinite(summary[["build_ms", "memory_bytes"]].to_numpy()).all():
        raise ValueError("scaling_summary.csv contains invalid scaling values")
    if (summary[["build_ms", "memory_bytes"]] <= 0).any().any():
        raise ValueError("Build time and memory values must be positive")

    return summary, means


def plot_latency_by_category(means):
    fig, ax = plt.subplots(figsize=(11, 6.5))
    x = np.arange(len(CATEGORIES))
    width = 0.23
    baseline = 1.0

    for index, algorithm in enumerate(ALGORITHMS):
        values = means.loc[algorithm, list(CATEGORIES)].to_numpy(dtype=float)
        positions = x + (index - (len(ALGORITHMS) - 1) / 2) * width
        bars = ax.bar(
            positions,
            values - baseline,
            width,
            bottom=baseline,
            color=COLORS[algorithm],
            label=DISPLAY_NAMES[algorithm],
            zorder=3,
        )
        for bar, value in zip(bars, values):
            ax.annotate(
                f"{value:,.2f}",
                (bar.get_x() + bar.get_width() / 2, value),
                xytext=(0, 4),
                textcoords="offset points",
                ha="center",
                va="bottom",
                fontsize=8,
                rotation=45,
            )

    ax.set_yscale("log")
    ax.set_ylim(bottom=baseline, top=means.to_numpy().max() * 3)
    ax.set_xticks(x, CATEGORIES)
    ax.set_xlabel("Query Category")
    ax.set_ylabel("Mean Query Latency (ns, log scale)")
    ax.set_title("Mean Query Latency by Category (N = 100,000)")
    ax.grid(axis="y", which="both", linestyle=":", alpha=0.45, zorder=0)
    ax.legend(title="Algorithm")
    fig.tight_layout()
    fig.savefig(PLOTS_DIR / "fig1_latency_by_category.png", dpi=300)
    plt.close(fig)


def plot_scaling_trends(summary):
    fig, (memory_ax, build_ax) = plt.subplots(1, 2, figsize=(12, 5.5))

    for algorithm in ALGORITHMS:
        rows = summary[summary["algorithm"] == algorithm].sort_values("N")
        memory_mb = rows["memory_bytes"].to_numpy(dtype=float) / 1_000_000
        memory_ax.plot(
            rows["N"],
            memory_mb,
            marker="o",
            linewidth=2,
            color=COLORS[algorithm],
            label=DISPLAY_NAMES[algorithm],
        )
        build_ax.plot(
            rows["N"],
            rows["build_ms"],
            marker="o",
            linewidth=2,
            color=COLORS[algorithm],
            label=DISPLAY_NAMES[algorithm],
        )

    tick_labels = ["10k", "25k", "50k", "100k"]
    for ax in (memory_ax, build_ax):
        ax.set_xticks(SIZES, tick_labels)
        ax.set_xlabel("Number of Entries (N)")
        ax.grid(True, which="both", linestyle=":", alpha=0.45)
        ax.legend()

    memory_ax.set_yscale("log")
    memory_ax.set_ylabel("Dictionary Memory Footprint (MB, log scale)")
    memory_ax.set_title("Memory Footprint")
    build_ax.set_ylabel("Build Time (ms)")
    build_ax.set_title("Build Time")
    fig.suptitle("Dictionary Scaling Trends")
    fig.tight_layout()
    fig.savefig(PLOTS_DIR / "fig2_scaling_trends.png", dpi=300)
    plt.close(fig)


def plot_tradeoff(summary, means):
    at_max_size = summary[summary["N"] == 100_000].set_index("algorithm")
    fig, ax = plt.subplots(figsize=(8, 6.5))

    for algorithm in ALGORITHMS:
        memory_mb = at_max_size.loc[algorithm, "memory_bytes"] / 1_000_000
        latency_ns = means.loc[algorithm, "MEDIUM"]
        ax.scatter(
            memory_mb,
            latency_ns,
            s=95,
            color=COLORS[algorithm],
            label=DISPLAY_NAMES[algorithm],
            zorder=3,
        )
        ax.annotate(
            DISPLAY_NAMES[algorithm],
            (memory_mb, latency_ns),
            xytext=(8, 7),
            textcoords="offset points",
            fontsize=9,
        )

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Dictionary Memory Footprint (MB, log scale)")
    ax.set_ylabel("MEDIUM Query Latency (ns, log scale)")
    ax.set_title("Memory vs. MEDIUM Query Latency (N = 100,000)")
    ax.grid(True, which="both", linestyle=":", alpha=0.45)
    fig.tight_layout()
    fig.savefig(PLOTS_DIR / "fig3_tradeoff_pareto.png", dpi=300)
    plt.close(fig)


def main():
    PLOTS_DIR.mkdir(parents=True, exist_ok=True)
    summary, means = load_data()
    plot_latency_by_category(means)
    plot_scaling_trends(summary)
    plot_tradeoff(summary, means)
    print(f"Saved three benchmark charts to {PLOTS_DIR}")


if __name__ == "__main__":
    main()
