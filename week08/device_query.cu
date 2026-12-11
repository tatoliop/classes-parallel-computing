// What GPU do I have?   nvcc device_query.cu -o device_query && ./device_query
#include <cstdio>
#include "cuda_check.h"

int main() {
    int n = 0;
    CUDA_CHECK(cudaGetDeviceCount(&n));
    std::printf("%d CUDA device(s)\n", n);
    for (int d = 0; d < n; d++) {
        cudaDeviceProp p;
        CUDA_CHECK(cudaGetDeviceProperties(&p, d));
        std::printf("\nDevice %d: %s\n", d, p.name);
        std::printf("  compute capability        : %d.%d\n", p.major, p.minor);
        std::printf("  multiprocessors (SMs)     : %d\n", p.multiProcessorCount);
        std::printf("  global memory             : %.2f GiB\n", p.totalGlobalMem / 1073741824.0);
        std::printf("  shared memory per block   : %zu KiB\n", p.sharedMemPerBlock / 1024);
        std::printf("  registers per block       : %d\n", p.regsPerBlock);
        std::printf("  warp size                 : %d\n", p.warpSize);
        std::printf("  max threads per block     : %d\n", p.maxThreadsPerBlock);
        std::printf("  max block dims            : %d x %d x %d\n", p.maxThreadsDim[0], p.maxThreadsDim[1], p.maxThreadsDim[2]);
        std::printf("  max grid dims             : %d x %d x %d\n", p.maxGridSize[0], p.maxGridSize[1], p.maxGridSize[2]);
    }
    return 0;
}
