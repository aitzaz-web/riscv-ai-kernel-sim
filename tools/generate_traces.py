#!/usr/bin/env python3
"""Generate simplified RISC-V-like instruction traces for AI-style workloads."""

from __future__ import annotations

import argparse
from pathlib import Path

BYTES_PER_ELEMENT = 4

REGISTER_CONVENTIONS = """\
# Register conventions:
#   x10 = base pointer for array A / input
#   x11 = base pointer for array B / weights
#   x12 = base pointer for array C / output
#   x1-x4 = temporaries (x4 = accumulator)
"""


def emit_header(lines: list[str], workload: str, **params: object) -> None:
    lines.append(f"# workload: {workload}")
    for key, value in params.items():
        lines.append(f"# {key}: {value}")
    lines.append(REGISTER_CONVENTIONS.rstrip())


def dot_product_trace(n: int) -> list[str]:
    lines: list[str] = []
    emit_header(lines, "dot_product", n=n)
    for i in range(n):
        offset = i * BYTES_PER_ELEMENT
        lines.append(f"LOAD x1 x10 {offset}")
        lines.append(f"LOAD x2 x11 {offset}")
        lines.append("MUL x3 x1 x2")
        lines.append("ADD x4 x4 x3")
    return lines


def memory_stream_trace(n: int) -> list[str]:
    lines: list[str] = []
    emit_header(lines, "memory_stream", n=n)
    for i in range(n):
        offset = i * BYTES_PER_ELEMENT
        lines.append(f"LOAD x1 x10 {offset}")
        lines.append(f"STORE x1 x12 {offset}")
    return lines


def matmul_trace(n: int) -> list[str]:
    lines: list[str] = []
    emit_header(lines, "matmul", n=n, layout="row-major", element_size=BYTES_PER_ELEMENT)
    for i in range(n):
        for j in range(n):
            for k in range(n):
                a_offset = (i * n + k) * BYTES_PER_ELEMENT
                b_offset = (k * n + j) * BYTES_PER_ELEMENT
                lines.append(f"LOAD x1 x10 {a_offset}")
                lines.append(f"LOAD x2 x11 {b_offset}")
                lines.append("MUL x3 x1 x2")
                lines.append("ADD x4 x4 x3")
            c_offset = (i * n + j) * BYTES_PER_ELEMENT
            lines.append(f"STORE x4 x12 {c_offset}")
    return lines


def convolution_trace(n: int, kernel: int) -> list[str]:
    if kernel < 1 or kernel > n:
        raise ValueError(f"kernel size must be in [1, n], got kernel={kernel}, n={n}")

    out_n = n - kernel + 1
    lines: list[str] = []
    emit_header(
        lines,
        "convolution",
        n=n,
        kernel=kernel,
        output_size=out_n,
        stride=1,
        element_size=BYTES_PER_ELEMENT,
    )

    for i in range(out_n):
        for j in range(out_n):
            for ki in range(kernel):
                for kj in range(kernel):
                    input_offset = ((i + ki) * n + (j + kj)) * BYTES_PER_ELEMENT
                    weight_offset = (ki * kernel + kj) * BYTES_PER_ELEMENT
                    lines.append(f"LOAD x1 x10 {input_offset}")
                    lines.append(f"LOAD x2 x11 {weight_offset}")
                    lines.append("MUL x3 x1 x2")
                    lines.append("ADD x4 x4 x3")
            output_offset = (i * out_n + j) * BYTES_PER_ELEMENT
            lines.append(f"STORE x4 x12 {output_offset}")
    return lines


def instruction_count(lines: list[str]) -> int:
    return sum(1 for line in lines if line and not line.startswith("#"))


def write_trace(lines: list[str], output_path: Path) -> int:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return instruction_count(lines)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Generate simplified AI-kernel instruction traces."
    )
    parser.add_argument(
        "--workload",
        required=True,
        choices=["dot_product", "matmul", "convolution", "memory_stream"],
        help="Workload to generate",
    )
    parser.add_argument("--n", type=int, required=True, help="Primary size parameter")
    parser.add_argument(
        "--kernel",
        type=int,
        default=3,
        help="Convolution kernel size (default: 3)",
    )
    parser.add_argument(
        "--output",
        type=Path,
        required=True,
        help="Output trace file path",
    )
    return parser


def main() -> None:
    parser = build_parser()
    args = parser.parse_args()

    if args.n < 1:
        parser.error("--n must be >= 1")

    if args.workload == "dot_product":
        lines = dot_product_trace(args.n)
    elif args.workload == "memory_stream":
        lines = memory_stream_trace(args.n)
    elif args.workload == "matmul":
        lines = matmul_trace(args.n)
    elif args.workload == "convolution":
        lines = convolution_trace(args.n, args.kernel)
    else:
        parser.error(f"unsupported workload: {args.workload}")

    count = write_trace(lines, args.output)
    print(f"Wrote {args.output} ({count} instructions)")


if __name__ == "__main__":
    main()
