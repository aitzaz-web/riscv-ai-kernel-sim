#!/usr/bin/env python3
"""Run simulator experiments across workloads and configurations."""

from __future__ import annotations

import csv
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = ROOT / "build"
SIMULATOR = BUILD_DIR / "riscv_ai_sim"
GENERATE_TRACES = ROOT / "tools" / "generate_traces.py"
TRACE_DIR = ROOT / "traces" / "experiments"
RESULTS_PATH = ROOT / "results" / "raw" / "experiment_results.csv"

WORKLOADS = {
    "dot_product": ["--workload", "dot_product", "--n", "256"],
    "memory_stream": ["--workload", "memory_stream", "--n", "512"],
    "matmul": ["--workload", "matmul", "--n", "8"],
    "convolution": ["--workload", "convolution", "--n", "10", "--kernel", "3"],
}

MODES = ["inorder", "pipeline", "ooo"]
ROB_SIZES = [16, 32, 64, 128]
ISSUE_WIDTHS = [1, 2, 4]
L1_SIZES = [16384, 32768, 65536]

CSV_HEADER = [
    "mode",
    "trace",
    "instructions",
    "cycles",
    "ipc",
    "l1_accesses",
    "l1_hits",
    "l1_misses",
    "l1_hit_rate",
    "l2_accesses",
    "l2_hits",
    "l2_misses",
    "l2_hit_rate",
    "dram_accesses",
    "memory_instructions",
    "memory_cycles",
    "rob_full_stalls",
    "iq_full_stalls",
    "phys_reg_stalls",
    "dispatch_stalls",
    "issued_instructions",
    "completed_instructions",
    "commit_stalls",
    "rob_size",
    "issue_queue_size",
    "physical_registers",
    "dispatch_width",
    "issue_width",
    "commit_width",
    "l1_size",
    "l2_size",
    "dram_latency",
]


def build_simulator() -> None:
  print("Building simulator...")
  BUILD_DIR.mkdir(parents=True, exist_ok=True)
  subprocess.run(["cmake", ".."], cwd=BUILD_DIR, check=True)
  subprocess.run(["cmake", "--build", "build"], cwd=ROOT, check=True)


def generate_traces() -> dict[str, Path]:
  print("Generating traces...")
  TRACE_DIR.mkdir(parents=True, exist_ok=True)
  trace_paths: dict[str, Path] = {}
  for workload, args in WORKLOADS.items():
    trace_path = TRACE_DIR / f"{workload}.trace"
    cmd = [sys.executable, str(GENERATE_TRACES), *args, "--output", str(trace_path)]
    subprocess.run(cmd, cwd=ROOT, check=True)
    trace_paths[workload] = trace_path
    print(f"  generated {trace_path}")
  return trace_paths


def run_simulator(trace_path: Path, mode: str, rob_size: int, issue_width: int,
                  l1_size: int) -> list[str]:
  cmd = [
      str(SIMULATOR),
      "--mode",
      mode,
      "--trace",
      str(trace_path),
      "--rob-size",
      str(rob_size),
      "--issue-width",
      str(issue_width),
      "--l1-size",
      str(l1_size),
      "--csv",
  ]
  result = subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True)
  lines = [line.strip() for line in result.stdout.splitlines() if line.strip()]
  if len(lines) < 2:
    raise RuntimeError(f"unexpected simulator output for command: {' '.join(cmd)}")
  return lines[-1].split(",")


def main() -> None:
  if not SIMULATOR.exists():
    build_simulator()
  elif not (BUILD_DIR / "CMakeCache.txt").exists():
    build_simulator()

  trace_paths = generate_traces()
  RESULTS_PATH.parent.mkdir(parents=True, exist_ok=True)

  total_runs = (
      len(WORKLOADS) * len(MODES) * len(ROB_SIZES) * len(ISSUE_WIDTHS) * len(L1_SIZES)
  )
  run_index = 0
  rows: list[list[str]] = []

  print(f"Running {total_runs} experiments...")
  for workload, trace_path in trace_paths.items():
    for mode in MODES:
      for rob_size in ROB_SIZES:
        for issue_width in ISSUE_WIDTHS:
          for l1_size in L1_SIZES:
            run_index += 1
            print(
                f"[{run_index}/{total_runs}] workload={workload} mode={mode} "
                f"rob={rob_size} issue_width={issue_width} l1={l1_size}"
            )
            row = run_simulator(trace_path, mode, rob_size, issue_width, l1_size)
            rows.append(row)

  with RESULTS_PATH.open("w", encoding="utf-8", newline="") as output_file:
    writer = csv.writer(output_file)
    writer.writerow(CSV_HEADER)
    writer.writerows(rows)

  print(f"Wrote {RESULTS_PATH} ({len(rows)} rows)")


if __name__ == "__main__":
  main()
