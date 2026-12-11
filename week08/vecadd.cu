// Vector addition c = a + b on the GPU, with timing of every phase.
//   ./vecadd [n] [threads_per_block]
// Observe: the kernel is fast, but copying over PCIe usually dominates!
// Exercises: try threads_per_block = 32, 64, 128, 256, 512, 1024;
//            compare total GPU time (H2D + kernel + D2H) with the CPU loop.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include "cuda_check.h"
#include "timing.h"

__global__ void vecadd(const float *a, const float *b, float *c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) c[i] = a[i] + b[i];          // guard: the last block may be partly empty
}

int main(int argc, char **argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : (1 << 24);
    int tpb = argc > 2 ? std::atoi(argv[2]) : 256;
    size_t bytes = (size_t)n * sizeof(float);

    std::vector<float> a(n), b(n), c(n), ref(n);
    for (int i = 0; i < n; i++) { a[i] = (float)(i % 100); b[i] = (float)(i % 7); }

    double t0 = wtime();
    for (int i = 0; i < n; i++) ref[i] = a[i] + b[i];
    double cpu_ms = (wtime() - t0) * 1e3;

    float *da, *db, *dc;
    CUDA_CHECK(cudaMalloc(&da, bytes));
    CUDA_CHECK(cudaMalloc(&db, bytes));
    CUDA_CHECK(cudaMalloc(&dc, bytes));

    cudaEvent_t e0, e1, e2, e3;
    CUDA_CHECK(cudaEventCreate(&e0)); CUDA_CHECK(cudaEventCreate(&e1));
    CUDA_CHECK(cudaEventCreate(&e2)); CUDA_CHECK(cudaEventCreate(&e3));

    int blocks = (n + tpb - 1) / tpb;       // round up
    vecadd<<<blocks, tpb>>>(da, db, dc, n); // warm-up launch (first launch includes init cost)
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaDeviceSynchronize());

    CUDA_CHECK(cudaEventRecord(e0));
    CUDA_CHECK(cudaMemcpy(da, a.data(), bytes, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(db, b.data(), bytes, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaEventRecord(e1));
    vecadd<<<blocks, tpb>>>(da, db, dc, n);
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaEventRecord(e2));
    CUDA_CHECK(cudaMemcpy(c.data(), dc, bytes, cudaMemcpyDeviceToHost));
    CUDA_CHECK(cudaEventRecord(e3));
    CUDA_CHECK(cudaEventSynchronize(e3));

    float h2d, kern, d2h;
    CUDA_CHECK(cudaEventElapsedTime(&h2d, e0, e1));
    CUDA_CHECK(cudaEventElapsedTime(&kern, e1, e2));
    CUDA_CHECK(cudaEventElapsedTime(&d2h, e2, e3));

    int bad = 0;
    for (int i = 0; i < n; i++) if (std::fabs(c[i] - ref[i]) > 1e-5f) bad++;
    std::printf("n=%d blocks=%d threads/block=%d  verify=%s\n", n, blocks, tpb, bad ? "FAILED" : "OK");
    std::printf("cpu_ms=%.3f  h2d_ms=%.3f  kernel_ms=%.3f  d2h_ms=%.3f  gpu_total_ms=%.3f\n",
                cpu_ms, h2d, kern, d2h, h2d + kern + d2h);
    std::printf("time_s=%.6f\n", (h2d + kern + d2h) / 1e3);

    cudaFree(da); cudaFree(db); cudaFree(dc);
    return bad ? 1 : 0;
}
