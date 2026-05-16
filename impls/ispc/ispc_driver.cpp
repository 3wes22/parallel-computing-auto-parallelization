#include "kernels_ispc.h"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using Clock = std::chrono::steady_clock;

struct Options {
    std::string kernel = "mandelbrot";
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
        } else if (arg == "--threads" || arg == "--workers") {
            (void)value(arg);
        } else if (arg == "--help" || arg == "-h") {
            std::cerr << "Usage: " << argv[0]
                      << " --kernel matmul|stencil|mandelbrot|reduce_scan [--size N]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("unknown argument: " + arg);
        }
    }
    return options;
}

double run_once(const Options& options) {
    if (options.kernel == "mandelbrot") {
        return ispc::mandelbrot_ispc(options.size, 200);
    }
    if (options.kernel == "matmul") {
        return ispc::matmul_ispc(options.size);
    }
    if (options.kernel == "stencil") {
        return ispc::stencil_ispc(options.size);
    }
    if (options.kernel == "reduce_scan") {
        return ispc::vector_reduce_ispc(options.size * options.size * 4);
    }
    throw std::invalid_argument("ISPC demo supports matmul, stencil, mandelbrot, and reduce_scan");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse_args(argc, argv);
        double checksum = 0.0;
        const auto start = Clock::now();
        for (int i = 0; i < options.repeat; ++i) {
            checksum = run_once(options);
        }
        const auto end = Clock::now();
        const double seconds =
            std::chrono::duration<double>(end - start).count() / static_cast<double>(options.repeat);

        std::cout << "implementation,kernel,size,threads_or_ranks,seconds,checksum\n";
        std::cout << "ispc," << options.kernel << ',' << options.size << ",simd,"
                  << std::fixed << std::setprecision(8) << seconds << ','
                  << std::setprecision(12) << checksum << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
