// The smallest CUDA program: a kernel launched on 2 blocks x 4 threads.
//   nvcc hello.cu -o hello && ./hello
#include <cstdio>
#include "cuda_check.h"

__global__ void hello() {
    printf("Hello from block %d, thread %d (global id %d)\n",
           blockIdx.x, threadIdx.x, blockIdx.x * blockDim.x + threadIdx.x);
}

int main() {
    hello<<<2, 4>>>();                      // <<<number of blocks, threads per block>>>
    CUDA_CHECK(cudaGetLastError());         // was the launch itself valid?
    CUDA_CHECK(cudaDeviceSynchronize());    // wait for the kernel (and flush its printf)
    return 0;
}
