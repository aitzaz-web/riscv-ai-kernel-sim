#!/usr/bin/env python3
"""Generate plots and analysis summary from experiment CSV results."""

from __future__ import annotations

from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

ROOT = Path(__file__).resolve().parent.parent
CSV_PATH = ROOT / "results" / "raw" / "experiment_results.csv"
PLOTS_DIR = ROOT / "results" / "plots"
SUMMARY_PATH = ROOT / "results" / "analysis_summary.md"

BASELINE_ROB = 64
BASELINE_ISSUE_WIDTH = 2
BASELINE_L1_SIZE = 32768

MODES = ["inorder", "pipeline", "ooo"]
MODE_LABELS = {"inorder": "In-order", "pipeline": "Pipeline", "ooo": "Out-of-order"}


def extract_workload(trace_path: str) -> str:
    name = Path(trace_path).name
    if name.endswith(".trace"):
        return name[:-6]
    return Path(trace_path).stem


def load_data() -> pd.DataFrame:
    if not CSV_PATH.exists():
        raise FileNotFoundError(f"missing experiment CSV: {CSV_PATH}")

    df = pd.read_csv(CSV_PATH)
    df["workload"] = df["trace"].astype(str).map(extract_workload)
    return df


def filter_baseline(df: pd.DataFrame) -> pd.DataFrame:
    mask = (
        (df["rob_size"] == BASELINE_ROB)
        & (df["issue_width"] == BASELINE_ISSUE_WIDTH)
        & (df["l1_size"] == BASELINE_L1_SIZE)
    )
    filtered = df[mask].copy()
    if filtered.empty:
        return df.drop_duplicates(subset=["workload", "mode"]).copy()
    return filtered


def save_figure(fig: plt.Figure, filename: str) -> Path:
    PLOTS_DIR.mkdir(parents=True, exist_ok=True)
    path = PLOTS_DIR / filename
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)
    return path


def plot_ipc_by_mode_workload(df: pd.DataFrame) -> Path:
    baseline = filter_baseline(df)
    workloads = sorted(baseline["workload"].unique())
    x = range(len(workloads))
    width = 0.25

    fig, ax = plt.subplots(figsize=(10, 6))
    for index, mode in enumerate(MODES):
        subset = baseline[baseline["mode"] == mode].set_index("workload").reindex(workloads)
        offsets = [pos + (index - 1) * width for pos in x]
        ax.bar(offsets, subset["ipc"], width=width, label=MODE_LABELS[mode])

    ax.set_xticks(list(x))
    ax.set_xticklabels(workloads)
    ax.set_xlabel("Workload")
    ax.set_ylabel("IPC")
    ax.set_title("IPC by Mode and Workload")
    ax.legend()
    ax.grid(axis="y", alpha=0.3)
    return save_figure(fig, "ipc_by_mode_workload.png")


def plot_speedup_over_inorder(df: pd.DataFrame) -> Path:
    baseline = filter_baseline(df)
    rows = []

    for workload in sorted(baseline["workload"].unique()):
        workload_df = baseline[baseline["workload"] == workload]
        inorder_rows = workload_df[workload_df["mode"] == "inorder"]
        if inorder_rows.empty:
            continue
        inorder_cycles = float(inorder_rows["cycles"].iloc[0])

        for mode in ["pipeline", "ooo"]:
            mode_rows = workload_df[workload_df["mode"] == mode]
            if mode_rows.empty:
                continue
            mode_cycles = float(mode_rows["cycles"].iloc[0])
            speedup = inorder_cycles / mode_cycles if mode_cycles else 0.0
            rows.append({"workload": workload, "mode": mode, "speedup": speedup})

    speedup_df = pd.DataFrame(rows)
    workloads = sorted(speedup_df["workload"].unique())
    x = range(len(workloads))
    width = 0.35

    fig, ax = plt.subplots(figsize=(10, 6))
    for index, mode in enumerate(["pipeline", "ooo"]):
        subset = speedup_df[speedup_df["mode"] == mode].set_index("workload").reindex(workloads)
        offsets = [pos + (index - 0.5) * width for pos in x]
        ax.bar(offsets, subset["speedup"], width=width, label=MODE_LABELS[mode])

    ax.axhline(1.0, color="black", linestyle="--", linewidth=1, label="In-order baseline")
    ax.set_xticks(list(x))
    ax.set_xticklabels(workloads)
    ax.set_xlabel("Workload")
    ax.set_ylabel("Speedup vs In-order")
    ax.set_title("Speedup Over In-order")
    ax.legend()
    ax.grid(axis="y", alpha=0.3)
    return save_figure(fig, "speedup_over_inorder.png")


def plot_ipc_vs_rob_size_ooo(df: pd.DataFrame) -> Path:
    subset = df[
        (df["mode"] == "ooo")
        & (df["issue_width"] == BASELINE_ISSUE_WIDTH)
        & (df["l1_size"] == BASELINE_L1_SIZE)
    ]
    if subset.empty:
        subset = df[df["mode"] == "ooo"]

    fig, ax = plt.subplots(figsize=(10, 6))
    for workload in sorted(subset["workload"].unique()):
        workload_df = subset[subset["workload"] == workload].sort_values("rob_size")
        ax.plot(workload_df["rob_size"], workload_df["ipc"], marker="o", label=workload)

    ax.set_xlabel("ROB Size")
    ax.set_ylabel("IPC")
    ax.set_title("OOO IPC vs ROB Size")
    ax.legend()
    ax.grid(alpha=0.3)
    return save_figure(fig, "ipc_vs_rob_size_ooo.png")


def plot_ipc_vs_issue_width_ooo(df: pd.DataFrame) -> Path:
    subset = df[
        (df["mode"] == "ooo")
        & (df["rob_size"] == BASELINE_ROB)
        & (df["l1_size"] == BASELINE_L1_SIZE)
    ]
    if subset.empty:
        subset = df[df["mode"] == "ooo"]

    fig, ax = plt.subplots(figsize=(10, 6))
    for workload in sorted(subset["workload"].unique()):
        workload_df = subset[subset["workload"] == workload].sort_values("issue_width")
        ax.plot(workload_df["issue_width"], workload_df["ipc"], marker="o", label=workload)

    ax.set_xlabel("Issue Width")
    ax.set_ylabel("IPC")
    ax.set_title("OOO IPC vs Issue Width")
    ax.legend()
    ax.grid(alpha=0.3)
    return save_figure(fig, "ipc_vs_issue_width_ooo.png")


def plot_l1_hit_rate_vs_l1_size(df: pd.DataFrame) -> Path:
    subset = df[
        (df["mode"] == "ooo")
        & (df["rob_size"] == BASELINE_ROB)
        & (df["issue_width"] == BASELINE_ISSUE_WIDTH)
    ]
    if subset.empty:
        subset = df[df["mode"] == "ooo"]

    fig, ax = plt.subplots(figsize=(10, 6))
    for workload in sorted(subset["workload"].unique()):
        workload_df = subset[subset["workload"] == workload].sort_values("l1_size")
        ax.plot(workload_df["l1_size"], workload_df["l1_hit_rate"], marker="o", label=workload)

    ax.set_xlabel("L1 Size (bytes)")
    ax.set_ylabel("L1 Hit Rate")
    ax.set_title("L1 Hit Rate vs L1 Size (OOO)")
    ax.legend()
    ax.grid(alpha=0.3)
    return save_figure(fig, "l1_hit_rate_vs_l1_size.png")


def plot_memory_cycles_by_workload(df: pd.DataFrame) -> Path:
    baseline = filter_baseline(df)
    workloads = sorted(baseline["workload"].unique())
    x = range(len(workloads))
    width = 0.25

    fig, ax = plt.subplots(figsize=(10, 6))
    for index, mode in enumerate(MODES):
        subset = baseline[baseline["mode"] == mode].set_index("workload").reindex(workloads)
        offsets = [pos + (index - 1) * width for pos in x]
        ax.bar(offsets, subset["memory_cycles"], width=width, label=MODE_LABELS[mode])

    ax.set_xticks(list(x))
    ax.set_xticklabels(workloads)
    ax.set_xlabel("Workload")
    ax.set_ylabel("Memory Cycles")
    ax.set_title("Memory Cycles by Workload and Mode")
    ax.legend()
    ax.grid(axis="y", alpha=0.3)
    return save_figure(fig, "memory_cycles_by_workload.png")


def plot_cycles_by_mode_workload(df: pd.DataFrame) -> Path:
    baseline = filter_baseline(df)
    workloads = sorted(baseline["workload"].unique())
    x = range(len(workloads))
    width = 0.25

    fig, ax = plt.subplots(figsize=(10, 6))
    for index, mode in enumerate(MODES):
        subset = baseline[baseline["mode"] == mode].set_index("workload").reindex(workloads)
        offsets = [pos + (index - 1) * width for pos in x]
        ax.bar(offsets, subset["cycles"], width=width, label=MODE_LABELS[mode])

    ax.set_xticks(list(x))
    ax.set_xticklabels(workloads)
    ax.set_xlabel("Workload")
    ax.set_ylabel("Total Cycles")
    ax.set_title("Total Cycles by Mode and Workload")
    ax.legend()
    ax.grid(axis="y", alpha=0.3)
    return save_figure(fig, "cycles_by_mode_workload.png")


def compute_analysis(df: pd.DataFrame) -> str:
    baseline = filter_baseline(df)
    workloads = sorted(baseline["workload"].unique())

    lines = [
        "# Experiment Analysis Summary",
        "",
        "## Experiment Setup",
        "",
        "Results were generated from `results/raw/experiment_results.csv` produced by "
        "`tools/run_experiments.py`.",
        "",
        "Workloads:",
        "- dot_product (n=256)",
        "- memory_stream (n=512)",
        "- matmul (n=8)",
        "- convolution (n=10, kernel=3)",
        "",
        "Modes: inorder, pipeline, ooo",
        "",
        "Swept parameters: ROB size, issue width, L1 size.",
        "",
        "Baseline configuration used for mode comparisons:",
        f"- rob_size = {BASELINE_ROB}",
        f"- issue_width = {BASELINE_ISSUE_WIDTH}",
        f"- l1_size = {BASELINE_L1_SIZE}",
        "",
        "## Key Observations",
        "",
    ]

    lines.append("### Highest IPC by Workload (baseline config)")
    lines.append("")
    for workload in workloads:
        workload_df = baseline[baseline["workload"] == workload]
        if workload_df.empty:
            continue
        best = workload_df.loc[workload_df["ipc"].idxmax()]
        lines.append(
            f"- **{workload}**: {best['mode']} (IPC = {best['ipc']:.6f}, "
            f"cycles = {int(best['cycles'])})"
        )
    lines.append("")

    lines.append("### Speedup vs In-order (baseline config)")
    lines.append("")
    best_ooo_speedup = None
    for workload in workloads:
        workload_df = baseline[baseline["workload"] == workload]
        inorder = workload_df[workload_df["mode"] == "inorder"]
        if inorder.empty:
            continue
        inorder_cycles = float(inorder["cycles"].iloc[0])
        parts = [f"- **{workload}**:"]
        for mode in ["pipeline", "ooo"]:
            mode_row = workload_df[workload_df["mode"] == mode]
            if mode_row.empty:
                continue
            mode_cycles = float(mode_row["cycles"].iloc[0])
            speedup = inorder_cycles / mode_cycles if mode_cycles else 0.0
            parts.append(f" {mode} speedup = {speedup:.3f}")
            if mode == "ooo":
                entry = (workload, speedup, inorder_cycles, mode_cycles)
                if best_ooo_speedup is None or speedup > best_ooo_speedup[1]:
                    best_ooo_speedup = entry
        lines.append("".join(parts))
    lines.append("")

    if best_ooo_speedup is not None:
        workload, speedup, inorder_cycles, ooo_cycles = best_ooo_speedup
        lines.append(
            f"OOO helped the most on **{workload}** with speedup {speedup:.3f} "
            f"({int(inorder_cycles)} in-order cycles vs {int(ooo_cycles)} OOO cycles)."
        )
        lines.append("")

    lines.append("### Memory Stall Characteristics (baseline config)")
    lines.append("")
    for workload in workloads:
        workload_df = baseline[baseline["workload"] == workload]
        if workload_df.empty:
            continue
        dominant = workload_df.loc[workload_df["memory_cycles"].idxmax()]
        total_cycles = float(dominant["cycles"])
        memory_cycles = float(dominant["memory_cycles"])
        fraction = memory_cycles / total_cycles if total_cycles else 0.0
        lines.append(
            f"- **{workload}**: highest memory_cycles in {dominant['mode']} "
            f"({int(memory_cycles)} memory cycles, {fraction:.1%} of total cycles)"
        )
    lines.append("")

    memory_bound = baseline.copy()
    memory_bound["memory_fraction"] = memory_bound["memory_cycles"] / memory_bound["cycles"]
    if not memory_bound.empty:
        top = memory_bound.loc[memory_bound["memory_fraction"].idxmax()]
        lines.append(
            f"Memory stalls dominated most on **{top['workload']}** in **{top['mode']}** mode "
            f"({top['memory_fraction']:.1%} of cycles spent in memory)."
        )
        lines.append("")

    lines.append("### OOO Sensitivity")
    lines.append("")
    ooo_rob = df[
        (df["mode"] == "ooo")
        & (df["issue_width"] == BASELINE_ISSUE_WIDTH)
        & (df["l1_size"] == BASELINE_L1_SIZE)
    ]
    if not ooo_rob.empty:
        for workload in workloads:
            subset = ooo_rob[ooo_rob["workload"] == workload]
            if subset.empty:
                continue
            best = subset.loc[subset["ipc"].idxmax()]
            worst = subset.loc[subset["ipc"].idxmin()]
            lines.append(
                f"- **{workload}** ROB sweep: IPC ranges from {worst['ipc']:.6f} "
                f"(rob={int(worst['rob_size'])}) to {best['ipc']:.6f} (rob={int(best['rob_size'])})"
            )
        lines.append("")

    lines.append("## Generated Plots")
    lines.append("")
    plot_names = [
        "ipc_by_mode_workload.png",
        "speedup_over_inorder.png",
        "ipc_vs_rob_size_ooo.png",
        "ipc_vs_issue_width_ooo.png",
        "l1_hit_rate_vs_l1_size.png",
        "memory_cycles_by_workload.png",
        "cycles_by_mode_workload.png",
    ]
    for name in plot_names:
        lines.append(f"- `results/plots/{name}`")
    lines.append("")
    return "\n".join(lines)


def main() -> None:
    df = load_data()
    plot_paths = [
        plot_ipc_by_mode_workload(df),
        plot_speedup_over_inorder(df),
        plot_ipc_vs_rob_size_ooo(df),
        plot_ipc_vs_issue_width_ooo(df),
        plot_l1_hit_rate_vs_l1_size(df),
        plot_memory_cycles_by_workload(df),
        plot_cycles_by_mode_workload(df),
    ]

    summary = compute_analysis(df)
    SUMMARY_PATH.parent.mkdir(parents=True, exist_ok=True)
    SUMMARY_PATH.write_text(summary, encoding="utf-8")

    print("Saved plots:")
    for path in plot_paths:
        print(f"  {path}")
    print(f"Saved analysis summary: {SUMMARY_PATH}")


if __name__ == "__main__":
    main()
