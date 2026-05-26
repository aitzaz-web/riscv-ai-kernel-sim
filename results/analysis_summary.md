# Experiment Analysis Summary

## Experiment Setup

Results were generated from `results/raw/experiment_results.csv` produced by `tools/run_experiments.py`.

Workloads:
- dot_product (n=256)
- memory_stream (n=512)
- matmul (n=8)
- convolution (n=10, kernel=3)

Modes: inorder, pipeline, ooo

Swept parameters: ROB size, issue width, L1 size.

Baseline configuration used for mode comparisons:
- rob_size = 64
- issue_width = 2
- l1_size = 32768

## Key Observations

### Highest IPC by Workload (baseline config)

- **convolution**: ooo (IPC = 0.381014, cycles = 6215)
- **dot_product**: ooo (IPC = 0.181592, cycles = 5639)
- **matmul**: ooo (IPC = 0.370331, cycles = 5703)
- **memory_stream**: inorder (IPC = 0.090909, cycles = 11264)

### Speedup vs In-order (baseline config)

- **convolution**: pipeline speedup = 1.158 ooo speedup = 1.370
- **dot_product**: pipeline speedup = 1.088 ooo speedup = 1.180
- **matmul**: pipeline speedup = 1.153 ooo speedup = 1.358
- **memory_stream**: pipeline speedup = 1.000 ooo speedup = 1.000

OOO helped the most on **convolution** with speedup 1.370 (8512 in-order cycles vs 6215 OOO cycles).

### Memory Stall Characteristics (baseline config)

- **convolution**: highest memory_cycles in inorder (6208 memory cycles, 72.9% of total cycles)
- **dot_product**: highest memory_cycles in inorder (5632 memory cycles, 84.6% of total cycles)
- **matmul**: highest memory_cycles in inorder (5696 memory cycles, 73.6% of total cycles)
- **memory_stream**: highest memory_cycles in inorder (11264 memory cycles, 100.0% of total cycles)

Memory stalls dominated most on **memory_stream** in **inorder** mode (100.0% of cycles spent in memory).

### OOO Sensitivity

- **convolution** ROB sweep: IPC ranges from 0.381014 (rob=16) to 0.381014 (rob=16)
- **dot_product** ROB sweep: IPC ranges from 0.181592 (rob=16) to 0.181592 (rob=16)
- **matmul** ROB sweep: IPC ranges from 0.370331 (rob=16) to 0.370331 (rob=16)
- **memory_stream** ROB sweep: IPC ranges from 0.090885 (rob=16) to 0.090885 (rob=16)

## Generated Plots

- `results/plots/ipc_by_mode_workload.png`
- `results/plots/speedup_over_inorder.png`
- `results/plots/ipc_vs_rob_size_ooo.png`
- `results/plots/ipc_vs_issue_width_ooo.png`
- `results/plots/l1_hit_rate_vs_l1_size.png`
- `results/plots/memory_cycles_by_workload.png`
- `results/plots/cycles_by_mode_workload.png`
