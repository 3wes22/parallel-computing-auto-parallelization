#include <mpi.h>

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

struct Options {
    std::string kernel = "matmul";
    int size = 256;
    int repeat = 3;
};

Options parse_args(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&](const std::string& name) -> std::string {
            if (i + 1 >= argc) {
                throw std::invalid_argument("missing value for " + name);
            }
            return argv[++i];
        };
        if (arg == "--kernel") {
            options.kernel = value(arg);
        } else if (arg == "--size") {
            options.size = std::stoi(value(arg));
        } else if (arg == "--repeat") {
            options.repeat = std::stoi(value(arg));
        } else if (arg == "--help" || arg == "-h") {
            if (argv[0]) {
                std::cerr << "Usage: " << argv[0] << " --kernel K [--size N] [--repeat R]\n";
            }
            std::exit(0);
        } else {
            throw std::invalid_argument("unknown argument: " + arg);
        }
    }
    return options;
}

double seed_value(int i, double scale) {
    return scale * static_cast<double>((i % 97) + 1);
}

double local_matmul(int n, int rank, int ranks) {
    double partial = 0.0;
    for (int i = rank; i < n; i += ranks) {
        for (int j = 0; j < n; ++j) {
            double sum = 0.0;
            for (int k = 0; k < n; ++k) {
                sum += seed_value(i * n + k, 0.01) * seed_value(k * n + j, 0.02);
            }
            partial += sum;
        }
    }
    return partial;
}

double local_mandelbrot(int n, int rank, int ranks) {
    const int max_iter = 200;
    double partial = 0.0;
    for (int y = rank; y < n; y += ranks) {
        for (int x = 0; x < n; ++x) {
            const double cr = -2.0 + 3.0 * static_cast<double>(x) / static_cast<double>(n);
            const double ci = -1.5 + 3.0 * static_cast<double>(y) / static_cast<double>(n);
            double zr = 0.0;
            double zi = 0.0;
            int iter = 0;
            while (zr * zr + zi * zi <= 4.0 && iter < max_iter) {
                const double next_r = zr * zr - zi * zi + cr;
                zi = 2.0 * zr * zi + ci;
                zr = next_r;
                ++iter;
            }
            partial += static_cast<double>(iter);
        }
    }
    return partial;
}

double local_reduce_scan(int n, int rank, int ranks) {
    const int count = n * n * 4;
    double partial_sum = 0.0;
    for (int i = rank; i < count; i += ranks) {
        partial_sum += seed_value(i, 0.001);
    }
    return partial_sum;
}

double local_stencil_proxy(int n, int rank, int ranks) {
    double partial = 0.0;
    for (int i = 1 + rank; i < n - 1; i += ranks) {
        for (int j = 1; j < n - 1; ++j) {
            const int idx = i * n + j;
            partial += 0.2 * (seed_value(idx, 0.001) + seed_value(idx - 1, 0.001) +
                              seed_value(idx + 1, 0.001) + seed_value(idx - n, 0.001) +
                              seed_value(idx + n, 0.001));
        }
    }
    return partial;
}

double local_nbody_proxy(int n, int rank, int ranks) {
    double partial = 0.0;
    for (int i = rank; i < n; i += ranks) {
        const double xi = seed_value(i, 0.01);
        const double yi = seed_value(i, 0.02);
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            const double dx = seed_value(j, 0.01) - xi;
            const double dy = seed_value(j, 0.02) - yi;
            const double dist_sqr = dx * dx + dy * dy + 1e-9;
            partial += (dx + dy) / std::sqrt(dist_sqr);
        }
    }
    return partial;
}

double local_kernel(const std::string& kernel, int n, int rank, int ranks) {
    if (kernel == "matmul") {
        return local_matmul(n, rank, ranks);
    }
    if (kernel == "mandelbrot") {
        return local_mandelbrot(n, rank, ranks);
    }
    if (kernel == "reduce_scan") {
        return local_reduce_scan(n, rank, ranks);
    }
    if (kernel == "stencil") {
        return local_stencil_proxy(n, rank, ranks);
    }
    if (kernel == "nbody") {
        return local_nbody_proxy(n, rank, ranks);
    }
    throw std::invalid_argument("unknown kernel: " + kernel);
}

}  // namespace

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank = 0;
    int ranks = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    try {
        const Options options = parse_args(argc, argv);
        double checksum = 0.0;
        const double start = MPI_Wtime();
        for (int r = 0; r < options.repeat; ++r) {
            const double local = local_kernel(options.kernel, options.size, rank, ranks);
            MPI_Allreduce(&local, &checksum, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        }
        const double seconds = (MPI_Wtime() - start) / static_cast<double>(options.repeat);

        if (rank == 0) {
            std::cout << "implementation,kernel,size,threads_or_ranks,seconds,checksum\n";
            std::cout << "mpi," << options.kernel << ',' << options.size << ',' << ranks << ','
                      << std::fixed << std::setprecision(8) << seconds << ','
                      << std::setprecision(12) << checksum << '\n';
        }
    } catch (const std::exception& ex) {
        if (rank == 0) {
            std::cerr << "error: " << ex.what() << '\n';
        }
        MPI_Finalize();
        return 1;
    }

    MPI_Finalize();
    return 0;
}
