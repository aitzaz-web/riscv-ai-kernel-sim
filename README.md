# Out-of-Order RISC-V Simulator for AI Kernel and Memory Hierarchy Analysis

A C++17 cycle-level simulator for simplified RISC-V-like instruction traces. It compares microarchitectures and memory behavior on AI-kernel-inspired workloads, from a single-issue in-order baseline through a five-stage pipeline to an out-of-order core with register renaming, a reorder buffer, and a configurable L1/L2 cache hierarchy.

## Project Overview

This project simulates **simplified RISC-V-like traces** (not full binary decoding) and measures how CPU design choices affect AI-style kernels. Three execution modes are supported:

| Mode | Description |
|------|-------------|
| **inorder** | Latency-based single-issue baseline (no overlap) |
| **pipeline** | Five-stage in-order pipeline (Fetch → Decode → Execute → Memory → Commit) |
| **ooo** | Out-of-order dispatch with ROB, register renaming, issue queue, and functional units |

**Workloads** (generated synthetically):

- Dot product
- Matrix multiplication
- Convolution
- Memory streaming

**Metrics** reported per run:

- Total cycles and IPC
- L1/L2 cache accesses, hits, misses, and hit rates
- DRAM accesses and memory stall cycles
- Speedup over in-order (from experiment sweeps)
- OOO-specific stalls (ROB full, IQ full, phys-reg, dispatch, commit)

## Motivation

AI workloads are often limited by both **compute** and **memory movement**. A kernel may be compute-bound (dot product, matmul) or memory-bound (streaming copies). This project studies how microarchitecture parameters—ROB size, issue width, cache capacity—and execution style (in-order vs pipelined vs out-of-order) interact with those access patterns, without the complexity of a full-system simulator.

## Architecture

```
Trace file  →  TraceParser  →  Simulator (inorder | pipeline | ooo)
                                      ↓
                              MemorySystem (L1 → L2 → DRAM)
                                      ↓
                                   SimStats  →  CSV / console
```

| Component | Role |
|-----------|------|
| **Trace parser** | Loads text traces; builds `Instruction` structs |
| **In-order simulator** | Adds per-instruction latency sequentially |
| **Pipeline simulator** | Five-stage pipeline with memory-stage stalls |
| **Out-of-order simulator** | Dispatch/rename → issue → execute → writeback → commit |
| **Reorder buffer (ROB)** | Tracks in-flight ops; in-order commit |
| **Register renamer** | Maps 32 arch regs → physical register file |
| **Issue queue** | Holds renamed ops until operands are ready |
| **Functional unit pool** | ALU, MUL, and MEM units with multi-cycle latency |
| **L1/L2 cache model** | Set-associative caches with LRU replacement |
| **Synthetic trace generator** | `tools/generate_traces.py` |
| **Experiment runner** | `tools/run_experiments.py` — sweeps configs, writes CSV |
| **Plotting tool** | `tools/plot_results.py` — figures and analysis summary |

**OOO cycle order (each simulated cycle):** Commit → Execute/Writeback → Issue → Dispatch/Rename.

## Simplified Trace Format

Traces are plain text, one instruction per line. Comments start with `#`.

```
LOAD x1 x10 0
LOAD x2 x11 0
MUL x3 x1 x2
ADD x4 x4 x3
STORE x4 x12 0
```

Supported opcodes: `ADD`, `SUB`, `MUL`, `LOAD`, `STORE`, `BEQ`, `NOP`.

**Register conventions** (used by the trace generator):

| Register | Role |
|----------|------|
| x10 | Base pointer for array A / input |
| x11 | Base pointer for array B / weights |
| x12 | Base pointer for array C / output |
| x1–x4 | Temporaries (x4 often used as accumulator) |

This is **not** full RISC-V binary decoding. The format keeps the focus on architecture behavior (latency, scheduling, caches) rather than ISA decode complexity.

## Build Instructions

**Requirements:** C++17 compiler, CMake 3.14+

```bash
cmake -S . -B build
cmake --build build
```

Unit tests (optional):

```bash
./build/test_rob
./build/test_register_renamer
./build/test_issue_queue
./build/test_functional_unit
```

## Running the Simulator

Positional trace path defaults to **inorder** mode:

```bash
./build/riscv_ai_sim traces/simple_trace.txt
```

Explicit mode and configuration:

```bash
./build/riscv_ai_sim --mode inorder --trace traces/simple_trace.txt
./build/riscv_ai_sim --mode pipeline --trace traces/simple_trace.txt
./build/riscv_ai_sim --mode ooo --trace traces/simple_trace.txt
```

**Common flags:** `--rob-size`, `--issue-queue-size`, `--physical-registers`, `--dispatch-width`, `--issue-width`, `--commit-width`, `--l1-size`, `--l2-size`, `--l1-assoc`, `--l2-assoc`, `--dram-latency`, `--csv`.

Example with CSV output (header + one data row):

```bash
./build/riscv_ai_sim --mode ooo --trace traces/dot_product.trace \
  --rob-size 64 --issue-width 2 --l1-size 32768 --csv
```

## Generating Traces

```bash
python tools/generate_traces.py --workload dot_product --n 256 --output traces/dot_product.trace
python tools/generate_traces.py --workload matmul --n 8 --output traces/matmul.trace
python tools/generate_traces.py --workload convolution --n 10 --kernel 3 --output traces/convolution.trace
python tools/generate_traces.py --workload memory_stream --n 512 --output traces/memory_stream.trace
```

## Running Experiments

Runs a sweep over workloads, modes, ROB sizes, issue widths, and L1 sizes; writes combined results to CSV:

```bash
python tools/run_experiments.py
```

Output: `results/raw/experiment_results.csv` (432 runs with default grid).

## Plotting Results

**Requirements:** Python 3, `pandas`, `matplotlib`

```bash
python3 -m venv .venv && source .venv/bin/activate
pip install pandas matplotlib
python tools/plot_results.py
```

**Generated outputs:**

- `results/raw/experiment_results.csv` — raw experiment data
- `results/plots/` — PNG figures
- `results/analysis_summary.md` — auto-generated factual summary

## Example Results

Baseline comparison plots (from `tools/plot_results.py`, config: `rob_size=64`, `issue_width=2`, `l1_size=32768`):

### IPC by mode and workload

![IPC by mode and workload](results/plots/ipc_by_mode_workload.png)

### Speedup over in-order

![Speedup over in-order](results/plots/speedup_over_inorder.png)

### OOO IPC vs ROB size

![OOO IPC vs ROB size](results/plots/ipc_vs_rob_size_ooo.png)

### OOO IPC vs issue width

![OOO IPC vs issue width](results/plots/ipc_vs_issue_width_ooo.png)

### L1 hit rate vs L1 size (OOO)

![L1 hit rate vs L1 size](results/plots/l1_hit_rate_vs_l1_size.png)

### Memory cycles by workload

![Memory cycles by workload](results/plots/memory_cycles_by_workload.png)

### Total cycles by mode and workload

![Total cycles by mode and workload](results/plots/cycles_by_mode_workload.png)

## Key Findings

The following observations come from `results/analysis_summary.md` (baseline: `rob_size=64`, `issue_width=2`, `l1_size=32768`).

**Highest IPC by workload**

| Workload | Best mode | IPC | Cycles |
|----------|-----------|-----|--------|
| convolution | ooo | 0.381 | 6215 |
| matmul | ooo | 0.370 | 5703 |
| dot_product | ooo | 0.182 | 5639 |
| memory_stream | inorder | 0.091 | 11264 |

**Speedup vs in-order (pipeline / ooo)**

| Workload | Pipeline | OOO |
|----------|----------|-----|
| convolution | 1.16× | **1.37×** |
| matmul | 1.15× | 1.36× |
| dot_product | 1.09× | 1.18× |
| memory_stream | 1.00× | 1.00× |

- **OOO helped most on convolution** (8512 in-order cycles → 6215 OOO cycles).
- **memory_stream** showed no speedup: all modes took 11264 cycles; the workload is pure load/store and memory-latency bound.
- Compute-heavy kernels (dot product, matmul, convolution) benefit from pipeline overlap and further from OOO parallelism.

**Memory dominance**

| Workload | Memory cycles (% of total, in-order) |
|----------|--------------------------------------|
| memory_stream | 11264 (100%) |
| dot_product | 5632 (85%) |
| matmul | 5696 (74%) |
| convolution | 6208 (73%) |

**General patterns** (consistent with the data above):

- Out-of-order execution improves IPC when there are enough independent instructions to overlap with memory latency.
- Memory-heavy workloads show limited speedup when execution is dominated by cache/DRAM latency.
- In this sweep, varying ROB size at fixed issue width and L1 had little effect on IPC—suggesting other bottlenecks (memory, commit) limited gains for these trace sizes.
- Cache locality affects kernels differently: dot product reuses lines within arrays; streaming stress is closer to capacity/bandwidth bound.

## Limitations

- Uses **simplified RISC-V-like traces**, not real RISC-V binaries or assembly.
- **No branch prediction**; `BEQ` is treated as a fixed-latency ALU op.
- **No precise load/store ordering** or memory disambiguation.
- **No vector/SIMD** instructions.
- Functional correctness of program results is not verified—only timing and cache statistics.
- Not intended to replace gem5, Spike, or other full architectural simulators.

## Future Work

- Real RISC-V assembly or binary trace support
- Branch prediction and recovery
- Load/store queue and memory ordering
- Vector instruction modeling
- More accurate cache coherence and prefetch modeling
- Value prediction
- Rust-based trace tooling

## Resume Bullets

- Built a C++17 cycle-level out-of-order RISC-V simulator with register renaming, ROB-based commit, issue queue scheduling, functional unit modeling, and configurable L1/L2 cache hierarchy.
- Generated AI-kernel-inspired traces for dot product, matrix multiplication, convolution, and memory streaming to evaluate compute-bound versus memory-bound execution behavior.
- Automated architecture sweeps over ROB size, issue width, and cache size, measuring IPC, cache hit rate, memory cycles, and speedup over in-order and pipelined baselines.

## Project Layout

| Path | Purpose |
|------|---------|
| `include/` | Public headers |
| `src/` | Simulator implementation |
| `traces/` | Instruction trace files |
| `tools/` | Trace generator, experiment runner, plotting |
| `tests/` | Component unit tests |
| `results/raw/` | CSV experiment output |
| `results/plots/` | Generated figures |
| `results/analysis_summary.md` | Factual experiment summary |
