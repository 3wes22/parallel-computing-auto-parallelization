#!/usr/bin/env python3
"""Smoke tests for the parallel-computing project executables.

Each implementation prints one CSV line:
implementation,kernel,size,threads_or_ranks,seconds,checksum
"""

import csv
import math
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
KERNELS = ["matmul", "stencil", "mandelbrot", "nbody", "reduce_scan"]


def run_executable(executable: Path, kernel: str, size: int) -> dict:
    output = subprocess.check_output(
        [str(executable), "--kernel", kernel, "--size", str(size), "--repeat", "1"],
        text=True,
    ).strip()
    row = next(csv.DictReader(output.splitlines()))
    return row


def assert_positive_runtime(row: dict) -> None:
    seconds = float(row["seconds"])
    assert seconds >= 0.0, f"runtime must be non-negative: {row}"


def assert_finite_checksum(row: dict) -> None:
    checksum = float(row["checksum"])
    assert math.isfinite(checksum), f"checksum must be finite: {row}"


def main() -> int:
    serial = BUILD / "serial"
    openmp = BUILD / "openmp"
    if not serial.exists() or not openmp.exists():
        print("Expected build/serial and build/openmp. Run `make all` first.", file=sys.stderr)
        return 1

    for kernel in KERNELS:
        serial_row = run_executable(serial, kernel, 32)
        openmp_row = run_executable(openmp, kernel, 32)
        assert serial_row["kernel"] == kernel
        assert openmp_row["kernel"] == kernel
        assert_positive_runtime(serial_row)
        assert_positive_runtime(openmp_row)
        assert_finite_checksum(serial_row)
        assert_finite_checksum(openmp_row)

        serial_checksum = float(serial_row["checksum"])
        openmp_checksum = float(openmp_row["checksum"])
        assert math.isclose(
            serial_checksum,
            openmp_checksum,
            rel_tol=1e-8,
            abs_tol=1e-6,
        ), f"{kernel}: serial checksum {serial_checksum} != OpenMP {openmp_checksum}"

    print("kernel smoke tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
