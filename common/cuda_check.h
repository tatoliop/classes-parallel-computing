/* Error checking for CUDA calls:  CUDA_CHECK(cudaMalloc(&p, bytes)); */
#ifndef CUDA_CHECK_H
#define CUDA_CHECK_H
#include <cstdio>
#include <cstdlib>
#include <cuda_runtime.h>

#define CUDA_CHECK(call)                                                           \
    do {                                                                           \
        cudaError_t err_ = (call);                                                 \
        if (err_ != cudaSuccess) {                                                 \
            std::fprintf(stderr, "CUDA error: %s\n  at %s:%d  in  %s\n",           \
                         cudaGetErrorString(err_), __FILE__, __LINE__, #call);     \
            std::exit(EXIT_FAILURE);                                               \
        }                                                                          \
    } while (0)
#endif
