#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KERNEL="${KERNEL:-matmul}"
SIZE="${SIZE:-512}"

mkdir -p "$ROOT/results/raw"

if command -v perf >/dev/null 2>&1; then
  perf stat -o "$ROOT/results/raw/perf_${KERNEL}_${SIZE}.txt" \
    "$ROOT/build/serial" --kernel "$KERNEL" --size "$SIZE" --repeat 3
else
  echo "perf is unavailable on this machine; recording timing-only profile."
  "$ROOT/build/serial" --kernel "$KERNEL" --size "$SIZE" --repeat 3 \
    > "$ROOT/results/raw/timing_${KERNEL}_${SIZE}.csv"
fi
