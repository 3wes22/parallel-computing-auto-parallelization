#include "kernels.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#ifdef ENABLE_OPENMP
#include <omp.h>
#endif

#ifndef IMPLEMENTATION_NAME
#define IMPLEMENTATION_NAME "serial"
#endif

namespace {

struct Options {
    std::string kernel = "matmul";
    int size = 256;
    int repeat = 3;
    int workers = 1;
};

void print_usage(const char* argv0) {
    std::cerr << "Usage: " << argv0
              << " --kernel <matmul|stencil|mandelbrot|nbody|reduce_scan>"
              << " [--size N] [--repeat R] [--threads T]\n";
}

Options parse_args(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto require_value = [&](const std::string& name) -> std::string {
            if (i + 1 >= argc) {
                throw std::invalid_argument("missing value for " + name);
            }
            return argv[++i];
        };

        if (arg == "--kernel") {
            options.kernel = require_value(arg);
        } else if (arg == "--size") {
            options.size = std::stoi(require_value(arg));
        } else if (arg == "--repeat") {
            options.repeat = std::stoi(require_value(arg));
        } else if (arg == "--threads" || arg == "--workers") {
            options.workers = std::stoi(require_value(arg));
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            std::exit(0);
        } else {
            throw std::invalid_argument("unknown argument: " + arg);
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse_args(argc, argv);

#ifdef ENABLE_OPENMP
        if (options.workers > 0) {
            omp_set_num_threads(options.workers);
        }
#endif

        const bool use_openmp = std::string(IMPLEMENTATION_NAME) == "openmp";
        const KernelResult result = run_kernel(options.kernel, options.size, options.repeat, use_openmp);
        std::cout << "implementation,kernel,size,threads_or_ranks,seconds,checksum\n";
        std::cout << IMPLEMENTATION_NAME << ',' << result.kernel << ',' << result.size << ','
                  << options.workers << ',' << std::fixed << std::setprecision(8)
                  << result.seconds << ',' << std::setprecision(12) << result.checksum << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << '\n';
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}
