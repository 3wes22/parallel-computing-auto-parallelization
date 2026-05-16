# Research Proposal

## Title

A Comparative Case Study of Automatic Parallelization Using OpenMP, MPI, and ISPC

## Objective

This project studies how a sequential C++ compute codebase can be parallelized using three
parallel programming tools: OpenMP for shared-memory threading, MPI for distributed-memory
execution, and ISPC for SIMD vector execution.

## Proposed Work

We will implement five deterministic kernels: dense matrix multiplication, 2D stencil, Mandelbrot
iteration, n-body simulation, and reduction/scan. Each kernel will have a serial baseline and
parallel variants where appropriate. The project will profile the serial implementation, identify
hot loops, apply parallelization techniques, and measure runtime improvements.

## Evaluation

The evaluation will compare execution time, speedup, and efficiency across worker counts and
input sizes. Results will be collected as CSV files and plotted as speedup curves. Correctness
will be checked using deterministic output checksums.

## Expected Outcome

The expected outcome is an IEEE-style paper explaining which kernels benefit most from each
tool, which bottlenecks limit speedup, and how automatic or semi-automatic parallelization
decisions relate to dependence analysis, load balancing, communication overhead, and SIMD
divergence.
