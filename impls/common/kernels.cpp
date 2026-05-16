#include "kernels.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>

#ifdef ENABLE_OPENMP
#include <omp.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;

double elapsed_seconds(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double>(end - start).count();
}

std::vector<double> make_vector(int count, double scale) {
    std::vector<double> values(count);
    for (int i = 0; i < count; ++i) {
        values[i] = scale * static_cast<double>((i % 97) + 1);
    }
    return values;
}

double checksum(const std::vector<double>& values) {
    double sum = 0.0;
    for (double value : values) {
        sum += value;
    }
    return sum;
}

double matmul(int n, bool use_openmp) {
#ifndef ENABLE_OPENMP
    (void)use_openmp;
#endif
    std::vector<double> a = make_vector(n * n, 0.01);
    std::vector<double> b = make_vector(n * n, 0.02);
    std::vector<double> c(n * n, 0.0);

#ifdef ENABLE_OPENMP
#pragma omp parallel for collapse(2) schedule(static) if(use_openmp)
#endif
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            double sum = 0.0;
            for (int k = 0; k < n; ++k) {
                sum += a[i * n + k] * b[k * n + j];
            }
            c[i * n + j] = sum;
        }
    }

    return checksum(c);
}

double stencil(int n, bool use_openmp) {
#ifndef ENABLE_OPENMP
    (void)use_openmp;
#endif
    const int iterations = 20;
    std::vector<double> current = make_vector(n * n, 0.001);
    std::vector<double> next(n * n, 0.0);

    for (int iter = 0; iter < iterations; ++iter) {
#ifdef ENABLE_OPENMP
#pragma omp parallel for schedule(static) if(use_openmp)
#endif
        for (int i = 1; i < n - 1; ++i) {
            for (int j = 1; j < n - 1; ++j) {
                const int idx = i * n + j;
                next[idx] = 0.2 * (current[idx] + current[idx - 1] + current[idx + 1] +
                                   current[idx - n] + current[idx + n]);
            }
        }

        for (int i = 0; i < n; ++i) {
            next[i] = current[i];
            next[(n - 1) * n + i] = current[(n - 1) * n + i];
            next[i * n] = current[i * n];
            next[i * n + n - 1] = current[i * n + n - 1];
        }
        current.swap(next);
    }

    return checksum(current);
}

int mandelbrot_point(double cr, double ci, int max_iter) {
    double zr = 0.0;
    double zi = 0.0;
    int iter = 0;
    while (zr * zr + zi * zi <= 4.0 && iter < max_iter) {
        const double next_r = zr * zr - zi * zi + cr;
        zi = 2.0 * zr * zi + ci;
        zr = next_r;
        ++iter;
    }
    return iter;
}

double mandelbrot(int n, bool use_openmp) {
#ifndef ENABLE_OPENMP
    (void)use_openmp;
#endif
    const int max_iter = 200;
    double total = 0.0;

#ifdef ENABLE_OPENMP
#pragma omp parallel for reduction(+ : total) schedule(dynamic, 8) if(use_openmp)
#endif
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const double cr = -2.0 + 3.0 * static_cast<double>(x) / static_cast<double>(n);
            const double ci = -1.5 + 3.0 * static_cast<double>(y) / static_cast<double>(n);
            total += static_cast<double>(mandelbrot_point(cr, ci, max_iter));
        }
    }

    return total;
}

double nbody(int n, bool use_openmp) {
#ifndef ENABLE_OPENMP
    (void)use_openmp;
#endif
    const int steps = 5;
    const double dt = 0.01;
    std::vector<double> x = make_vector(n, 0.01);
    std::vector<double> y = make_vector(n, 0.02);
    std::vector<double> vx(n, 0.0);
    std::vector<double> vy(n, 0.0);

    for (int step = 0; step < steps; ++step) {
#ifdef ENABLE_OPENMP
#pragma omp parallel for schedule(static) if(use_openmp)
#endif
        for (int i = 0; i < n; ++i) {
            double ax = 0.0;
            double ay = 0.0;
            for (int j = 0; j < n; ++j) {
                if (i == j) {
                    continue;
                }
                const double dx = x[j] - x[i];
                const double dy = y[j] - y[i];
                const double dist_sqr = dx * dx + dy * dy + 1e-9;
                const double inv_dist = 1.0 / std::sqrt(dist_sqr);
                const double inv_dist3 = inv_dist * inv_dist * inv_dist;
                ax += dx * inv_dist3;
                ay += dy * inv_dist3;
            }
            vx[i] += dt * ax;
            vy[i] += dt * ay;
        }

#ifdef ENABLE_OPENMP
#pragma omp parallel for schedule(static) if(use_openmp)
#endif
        for (int i = 0; i < n; ++i) {
            x[i] += dt * vx[i];
            y[i] += dt * vy[i];
        }
    }

    return checksum(x) + checksum(y) + checksum(vx) + checksum(vy);
}

double reduce_scan(int n, bool use_openmp) {
#ifndef ENABLE_OPENMP
    (void)use_openmp;
#endif
    const int count = n * n * 4;
    std::vector<double> values = make_vector(count, 0.001);
    std::vector<double> prefix(count, 0.0);
    double total = 0.0;

#ifdef ENABLE_OPENMP
#pragma omp parallel for reduction(+ : total) schedule(static) if(use_openmp)
#endif
    for (int i = 0; i < count; ++i) {
        total += values[i];
    }

    // Prefix scan is intentionally serial here; it exposes Amdahl's Law in results.
    std::partial_sum(values.begin(), values.end(), prefix.begin());
    return total + prefix.back();
}

double run_once(const std::string& kernel, int size, bool use_openmp) {
    if (kernel == "matmul") {
        return matmul(size, use_openmp);
    }
    if (kernel == "stencil") {
        return stencil(size, use_openmp);
    }
    if (kernel == "mandelbrot") {
        return mandelbrot(size, use_openmp);
    }
    if (kernel == "nbody") {
        return nbody(size, use_openmp);
    }
    if (kernel == "reduce_scan") {
        return reduce_scan(size, use_openmp);
    }
    throw std::invalid_argument("unknown kernel: " + kernel);
}

}  // namespace

std::vector<std::string> available_kernels() {
    return {"matmul", "stencil", "mandelbrot", "nbody", "reduce_scan"};
}

KernelResult run_kernel(const std::string& kernel, int size, int repeat, bool use_openmp) {
    if (size < 4) {
        throw std::invalid_argument("size must be at least 4");
    }
    if (repeat < 1) {
        throw std::invalid_argument("repeat must be at least 1");
    }

    double final_checksum = 0.0;
    const auto start = Clock::now();
    for (int i = 0; i < repeat; ++i) {
        final_checksum = run_once(kernel, size, use_openmp);
    }
    const auto end = Clock::now();

    return KernelResult{kernel, size, elapsed_seconds(start, end) / repeat, final_checksum};
}
