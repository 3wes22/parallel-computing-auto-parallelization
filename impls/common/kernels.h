#ifndef PARALLEL_PROJECT_KERNELS_H
#define PARALLEL_PROJECT_KERNELS_H

#include <string>
#include <vector>

struct KernelResult {
    std::string kernel;
    int size;
    double seconds;
    double checksum;
};

std::vector<std::string> available_kernels();
KernelResult run_kernel(const std::string& kernel, int size, int repeat, bool use_openmp);

#endif
