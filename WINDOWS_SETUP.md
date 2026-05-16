# Windows Setup Walkthrough

This guide is for running the project on a Windows 10 or Windows 11 laptop.
The easiest native Windows path is **MSYS2 UCRT64**, because the project uses a
GNU-style `Makefile`, Bash benchmark scripts, and GCC/OpenMP flags.

## 1. Install Required Tools

Open **PowerShell as Administrator** and install Git and MSYS2:

```powershell
winget install --id Git.Git -e
winget install --id MSYS2.MSYS2 -e
```

After installation, open **MSYS2 UCRT64** from the Start Menu. Do not use the
plain `MSYS` shell for this project.

Update MSYS2 packages:

```bash
pacman -Syu
```

If the shell asks you to close and reopen it, close **MSYS2 UCRT64**, open it
again, then run:

```bash
pacman -Syu
```

Install the required compiler, build, Python, and plotting packages:

```bash
pacman -S --needed \
  git \
  make \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-python \
  mingw-w64-ucrt-x86_64-python-pip \
  mingw-w64-ucrt-x86_64-python-matplotlib
```

## 2. Optional Tools for Full Comparison

The basic tests require only Git, Make, GCC/G++, Python, and matplotlib. For the
full project comparison, install MPI and ISPC too.

### MPI

Install **Microsoft MPI Runtime** and **Microsoft MPI SDK** from Microsoft.

After installation, check whether MPI tools are visible in **MSYS2 UCRT64**:

```bash
mpiexec -help
mpicxx --version
```

If `mpicxx` is not available, the project will still build and test serial and
OpenMP binaries. You can still discuss MPI using the included source code in
`impls/mpi/mpi_main.cpp`, then run MPI later on a lab Linux machine or WSL2.

### ISPC

Download the Windows ISPC release from:

https://github.com/ispc/ispc/releases

Extract it, then add the folder containing `ispc.exe` to your Windows `PATH`.
Restart **MSYS2 UCRT64** and verify:

```bash
ispc --version
```

If `ispc` is missing, the Makefile skips the ISPC binary and still builds the
available targets.

### LaTeX

To compile `paper/main.tex` locally, install MiKTeX or TeX Live. You can also
upload the `paper/` folder to Overleaf instead.

## 3. Verify the Environment

In **MSYS2 UCRT64**, run:

```bash
git --version
g++ --version
make --version
python3 --version
```

Optional:

```bash
ispc --version
mpicxx --version
mpiexec -help
```

## 4. Clone the Repository

Use **MSYS2 UCRT64**:

```bash
cd ~
git clone https://github.com/3wes22/parallel-computing-auto-parallelization.git
cd parallel-computing-auto-parallelization
```

## 5. Build and Run Tests

Clean any old build artifacts:

```bash
make clean
```

Build and run the smoke tests:

```bash
make test
```

Expected success message:

```text
kernel smoke tests passed
```

What this verifies:

- `build/serial` runs all five kernels.
- `build/openmp` runs all five kernels.
- Checksums from serial and OpenMP match.
- Runtime output uses the expected CSV format.

## 6. Run Benchmarks

Run the default benchmark sweep:

```bash
make bench
```

This creates a file like:

```text
results/raw/benchmark_YYYYMMDD_HHMMSS.csv
```

Generate the summary CSV and plots:

```bash
latest=$(ls -t results/raw/benchmark_*.csv | head -n 1)
python3 bench/parse_results.py "$latest" --out results/raw/summary.csv --figures results/figures
```

Outputs:

- `results/raw/summary.csv`
- `results/figures/*_speedup.pdf`

## 7. Run a Smaller Quick Benchmark

If your laptop is slow, reduce repetitions:

```bash
REPEAT=1 make bench
```

For the final report, use the default five repetitions:

```bash
make bench
```

## 8. Run Individual Kernels

Serial:

```bash
./build/serial --kernel matmul --size 256 --repeat 5
```

OpenMP:

```bash
./build/openmp --kernel matmul --size 256 --repeat 5 --threads 4
```

MPI, if available:

```bash
mpirun -np 4 ./build/mpi --kernel matmul --size 256 --repeat 5
```

ISPC, if available:

```bash
./build/ispc --kernel mandelbrot --size 256 --repeat 5
```

## 9. Common Problems

### `make: command not found`

You are probably using PowerShell or CMD instead of **MSYS2 UCRT64**, or `make`
was not installed. Open **MSYS2 UCRT64** and run:

```bash
pacman -S --needed make
```

### `g++: command not found`

Install the UCRT64 GCC package:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

### OpenMP does not speed up

Confirm you are using the MSYS2 UCRT64 `g++`, not Apple clang, Visual Studio
`cl`, or another compiler:

```bash
which g++
g++ --version
```

For real OpenMP speedup, the compiler must support `-fopenmp`.

### `mpicxx not found; skipping MPI binary`

MPI is optional. Install Microsoft MPI Runtime and SDK, or run the MPI
experiments on WSL2/Linux. The rest of the project still builds.

### `ispc not found; skipping ISPC binary`

ISPC is optional. Install ISPC and add `ispc.exe` to `PATH`, then rerun:

```bash
make clean
make all
```

## 10. Recommended Final Run for the Report

Use this sequence before collecting numbers for the paper:

```bash
make clean
make test
make bench
latest=$(ls -t results/raw/benchmark_*.csv | head -n 1)
python3 bench/parse_results.py "$latest" --out results/raw/summary.csv --figures results/figures
```

Then use:

- `results/raw/summary.csv` for tables.
- `results/figures/*.pdf` for paper and slides.
- `paper/main.tex` for the IEEE-style report.
