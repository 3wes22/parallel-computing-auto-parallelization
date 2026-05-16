# Parallel Computing Auto-Parallelization Case Study

This repository contains a CSCI465/ECEN433 Introduction to Parallel Computing
research project on automatic and semi-automatic parallelization. It compares a
serial C++ compute codebase against OpenMP, MPI, and ISPC implementations, then
collects benchmark data for speedup and efficiency analysis.

The project is designed to support the accompanying IEEE-style paper and class
presentation. It includes source code, benchmark scripts, generated result
summaries, plotting tools, a proposal, and a paper draft.

## Kernels

- `matmul`: dense matrix multiplication
- `stencil`: 2D five-point stencil
- `mandelbrot`: embarrassingly parallel fractal iteration
- `nbody`: all-pairs force simulation
- `reduce_scan`: reduction plus a serial prefix-scan tail

## Repository Layout

```text
.
├── impls/
│   ├── common/      # Shared C++ kernel implementations and CLI
│   ├── mpi/         # MPI rank-based implementation
│   └── ispc/        # ISPC SIMD kernels and driver
├── bench/           # Benchmark, profiling, and result parsing scripts
├── tests/           # Smoke tests for executable correctness
├── results/         # Raw CSV output, summary CSVs, and generated figures
├── paper/           # Proposal, IEEE paper draft, references, and slides outline
├── Makefile
└── README.md
```

## Build

For Windows, follow the full dependency walkthrough in
[`WINDOWS_SETUP.md`](WINDOWS_SETUP.md). A machine-readable dependency summary is
also provided in [`windows-dependencies.spec.yml`](windows-dependencies.spec.yml).

```bash
make all
```

The build always attempts the serial and OpenMP targets. On macOS, the default
Apple clang may not include OpenMP runtime support; in that case the Makefile
builds an OpenMP compatibility binary so tests can still validate checksums. For
real OpenMP speedup measurements, use an OpenMP-capable compiler such as GCC or
LLVM with `libomp`.

Optional targets are built automatically when the tools are installed:

- `mpicxx` for MPI
- `mpirun` for MPI benchmark execution
- `ispc` for SIMD kernels

## Smoke Test

```bash
make test
```

## Benchmark

```bash
make bench
python3 bench/parse_results.py results/raw/<benchmark-file>.csv
```

The CSV format is:

```text
implementation,kernel,size,threads_or_ranks,seconds,checksum
```

The benchmark script runs five repetitions per configuration by default and
stores raw CSV files in `results/raw`. The parser writes `results/raw/summary.csv`
and speedup plots in `results/figures`.

## Profiling

```bash
make profile KERNEL=matmul SIZE=512
```

On Linux this uses `perf` when available. On macOS it records a timing-only CSV.

## Research Methodology

Use the serial binary to establish the baseline, then compare:

- OpenMP thread scaling for shared-memory multicore execution.
- MPI rank scaling and communication overhead.
- ISPC SIMD scaling for vector-friendly kernels.

Metrics:

- Wall-clock runtime
- Speedup, `S(p) = T1 / Tp`
- Parallel efficiency, `E(p) = S(p) / p`
- Output checksums for correctness validation
- Optional hardware counters through `perf` or Intel VTune

## Paper and Presentation

The paper draft lives in `paper/main.tex`; references are in `paper/refs.bib`.
The proposal is in `paper/proposal.md`, and the presentation outline is in
`paper/presentation.md`.

## Notes

The repository can be used on a laptop for serial/OpenMP experiments and on a
Linux workstation or cluster for full OpenMP, MPI, ISPC, and profiling runs.
