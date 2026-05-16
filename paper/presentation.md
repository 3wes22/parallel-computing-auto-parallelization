# Automatic Parallelization Case Study

## Slide 1: Title

- A Comparative Case Study of Automatic Parallelization
- Tools: OpenMP, MPI, ISPC
- Kernels: matmul, stencil, mandelbrot, nbody, reduce_scan

## Slide 2: Problem

- Sequential code underuses modern CPUs.
- Automatic parallelization tries to discover safe parallel work.
- Challenge: correctness, data dependencies, load balance, memory traffic, communication overhead.

## Slide 3: Codebase

- One C++ benchmark interface for all tools.
- Deterministic checksums verify correctness.
- CSV output enables automated comparison.

## Slide 4: Implementations

- Serial: baseline for all speedups.
- OpenMP: loop pragmas, reductions, schedules.
- MPI: rank-based partitioning and `MPI_Allreduce`.
- ISPC: SIMD `foreach` for vector-friendly kernels.

## Slide 5: Methodology

- Profile serial baseline first.
- Run worker sweeps: 1, 2, 4, 8, optionally 16.
- Use median runtime over repeated trials.
- Report speedup and efficiency.

## Slide 6: Results Pipeline

- `make bench` generates raw CSV data.
- `bench/parse_results.py` generates summary CSV and PDF plots.
- Local machine validates harness; full OpenMP/MPI/ISPC results require installed toolchains.

## Slide 7: Key Findings

- Regular loop nests are easiest to parallelize.
- Mandelbrot needs dynamic scheduling due to irregular iteration counts.
- MPI helps only when compute dominates communication.
- ISPC is strongest when SIMD divergence is low.
- Serial portions limit speedup according to Amdahl's Law.

## Slide 8: Limitations

- Local macOS clang did not support `-fopenmp`.
- MPI and ISPC compilers were not installed locally.
- Final performance claims should be run on a Linux workstation or lab machine.

## Slide 9: Future Work

- Run full experiment with true OpenMP, MPI, and ISPC.
- Add hardware counters using `perf` or VTune.
- Compare hybrid MPI+OpenMP and GPU/CUDA variants.

## Slide 10: Q&A Preparation

- Why these kernels? They represent common parallel patterns.
- Why checksums? They catch incorrect parallel transformations.
- Why compare tools? Each tool targets a different hardware model.
- Why no speedup locally? Runtime/toolchain support is required, not just source pragmas.
