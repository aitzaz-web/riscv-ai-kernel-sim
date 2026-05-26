# riscv-ai-kernel-sim

A simplified RISC-V CPU simulator for AI-kernel-inspired instruction traces. The goal is to compare execution models and memory behavior on workloads typical of neural-network kernels.

## Planned phases

1. **Project setup** — CMake build, trace format, directory layout (current phase).
2. **In-order core** — Single-cycle or simple multi-cycle fetch/decode/execute model.
3. **Pipelined core** — Five-stage pipeline with hazard detection and forwarding.
4. **Out-of-order core** — Reservation stations, reorder buffer, and basic scheduling.
5. **Memory hierarchy** — L1/L2 cache model with configurable size, associativity, and line size.
6. **Metrics & workloads** — IPC, total cycles, cache hit rates, memory stall cycles for dot product, matrix multiply, convolution, and streaming traces.

## Build

```bash
mkdir -p build && cd build
cmake ..
cmake --build .
./riscv_ai_sim
```

## Layout

| Path | Purpose |
|------|---------|
| `include/` | Public headers |
| `src/` | Simulator implementation |
| `traces/` | Instruction trace files |
| `tools/` | Trace generators and utilities |
| `tests/` | Unit and integration tests |
| `results/raw/` | Simulation output data |
| `results/plots/` | Generated charts |

## Requirements

- C++17 compiler
- CMake 3.14+
