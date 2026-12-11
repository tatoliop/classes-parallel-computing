// Matrix multiplication on the GPU: naive kernel vs shared-memory tiling.
//   ./matmul_cuda [n]            (default 1024)
// Same input pattern as the CPU versions of the course (small integers),
// so the float results are exact and can be checked against a CPU dot product.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include "cuda_check.h"

#define TILE 16

// One thread computes one element of C; every operand is read from global memory.
__global__ void matmul_naive(const float *A, const float *B, float *C, int n) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (row < n && col < n) {
        float acc = 0.f;
        for (int k = 0; k < n; k++) acc += A[row * n + k] * B[k * n + col];
        C[row * n + col] = acc;
    }
}

// A block cooperatively loads one TILE x TILE tile of A and B into shared memory,
// every thread then reuses those values TILE times -> TILE x fewer global reads.
__global__ void matmul_tiled(const float *A, const float *B, float *C, int n) {
    __shared__ float As[TILE][TILE];
    __shared__ float Bs[TILE][TILE];
    int row = blockIdx.y * TILE + threadIdx.y;
    int col = blockIdx.x * TILE + threadIdx.x;
    float acc = 0.f;
    for (int t = 0; t < (n + TILE - 1) / TILE; t++) {
        int a_col = t * TILE + threadIdx.x;
        int b_row = t * TILE + threadIdx.y;
        As[threadIdx.y][threadIdx.x] = (row < n && a_col < n) ? A[row * n + a_col] : 0.f;
        Bs[threadIdx.y][threadIdx.x] = (b_row < n && col < n) ? B[b_row * n + col] : 0.f;
        __syncthreads();                                   // tile fully loaded
        for (int k = 0; k < TILE; k++) acc += As[threadIdx.y][k] * Bs[k][threadIdx.x];
        __syncthreads();                                   // done with the tile
    }
    if (row < n && col < n) C[row * n + col] = acc;
}

static float time_kernel(void (*kernel)(const float *, const float *, float *, int),
                         const float *dA, const float *dB, float *dC, int n, int reps) {
    dim3 block(TILE, TILE), grid((n + TILE - 1) / TILE, (n + TILE - 1) / TILE);
    kernel<<<grid, block>>>(dA, dB, dC, n);                // warm-up
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaDeviceSynchronize());
    cudaEvent_t s, e;
    CUDA_CHECK(cudaEventCreate(&s)); CUDA_CHECK(cudaEventCreate(&e));
    CUDA_CHECK(cudaEventRecord(s));
    for (int r = 0; r < reps; r++) kernel<<<grid, block>>>(dA, dB, dC, n);
    CUDA_CHECK(cudaEventRecord(e));
    CUDA_CHECK(cudaEventSynchronize(e));
    float ms;
    CUDA_CHECK(cudaEventElapsedTime(&ms, s, e));
    return ms / reps;
}

static int verify(const std::vector<float> &A, const std::vector<float> &B,
                  const std::vector<float> &C, int n) {
    int bad = 0;
    for (int s = 0; s < 200; s++) {                        // spot-check 200 elements
        int i = (int)(((long long)s * 7919) % n), j = (int)(((long long)s * 104729) % n);
        double ref = 0;
        for (int k = 0; k < n; k++) ref += (double)A[(size_t)i * n + k] * B[(size_t)k * n + j];
        if (std::fabs(ref - C[(size_t)i * n + j]) > 1e-3 * (1.0 + std::fabs(ref))) bad++;
    }
    return bad;
}

int main(int argc, char **argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : 1024;
    size_t N2 = (size_t)n * n, bytes = N2 * sizeof(float);
    std::vector<float> A(N2), B(N2), C(N2);
    for (size_t i = 0; i < N2; i++) { A[i] = (float)(i % 7 + 1); B[i] = (float)(i % 5 + 1); }

    float *dA, *dB, *dC;
    CUDA_CHECK(cudaMalloc(&dA, bytes)); CUDA_CHECK(cudaMalloc(&dB, bytes)); CUDA_CHECK(cudaMalloc(&dC, bytes));
    CUDA_CHECK(cudaMemcpy(dA, A.data(), bytes, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(dB, B.data(), bytes, cudaMemcpyHostToDevice));

    double flop = 2.0 * n * (double)n * n;
    float ms_naive = time_kernel(matmul_naive, dA, dB, dC, n, 5);
    CUDA_CHECK(cudaMemcpy(C.data(), dC, bytes, cudaMemcpyDeviceToHost));
    int bad_naive = verify(A, B, C, n);

    float ms_tiled = time_kernel(matmul_tiled, dA, dB, dC, n, 5);
    CUDA_CHECK(cudaMemcpy(C.data(), dC, bytes, cudaMemcpyDeviceToHost));
    int bad_tiled = verify(A, B, C, n);

    std::printf("n=%d\n", n);
    std::printf("naive: %8.3f ms  %8.1f GFLOP/s  verify=%s\n", ms_naive, flop / ms_naive / 1e6, bad_naive ? "FAILED" : "OK");
    std::printf("tiled: %8.3f ms  %8.1f GFLOP/s  verify=%s\n", ms_tiled, flop / ms_tiled / 1e6, bad_tiled ? "FAILED" : "OK");
    std::printf("speedup tiled/naive: %.2fx\n", ms_naive / ms_tiled);
    std::printf("time_s=%.6f\n", ms_tiled / 1e3);
    cudaFree(dA); cudaFree(dB); cudaFree(dC);
    return (bad_naive || bad_tiled) ? 1 : 0;
}
