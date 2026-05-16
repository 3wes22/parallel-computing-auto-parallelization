#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/results/raw/benchmark_$(date +%Y%m%d_%H%M%S).csv"
KERNELS=(matmul stencil mandelbrot nbody reduce_scan)
SIZES=(64 128 256)
WORKERS=(1 2 4 8)
REPEAT="${REPEAT:-5}"

mkdir -p "$ROOT/results/raw"
echo "implementation,kernel,size,threads_or_ranks,seconds,checksum" > "$OUT"

append_run() {
  local cmd=("$@")
  "${cmd[@]}" | awk 'NR > 1' >> "$OUT"
}

for kernel in "${KERNELS[@]}"; do
  for size in "${SIZES[@]}"; do
    append_run "$ROOT/build/serial" --kernel "$kernel" --size "$size" --repeat "$REPEAT" --threads 1
    for workers in "${WORKERS[@]}"; do
      append_run "$ROOT/build/openmp" --kernel "$kernel" --size "$size" --repeat "$REPEAT" --threads "$workers"
    done

    if [[ -x "$ROOT/build/mpi" ]]; then
      for workers in "${WORKERS[@]}"; do
        if command -v mpirun >/dev/null 2>&1; then
          append_run mpirun -np "$workers" "$ROOT/build/mpi" --kernel "$kernel" --size "$size" --repeat "$REPEAT"
        fi
      done
    fi

    if [[ -x "$ROOT/build/ispc" && ( "$kernel" == "mandelbrot" || "$kernel" == "reduce_scan" ) ]]; then
      append_run "$ROOT/build/ispc" --kernel "$kernel" --size "$size" --repeat "$REPEAT"
    fi
  done
done

echo "Wrote $OUT"
