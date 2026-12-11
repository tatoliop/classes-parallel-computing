/* Tiny wall-clock timer shared by all C/C++/CUDA examples.
 * Every program prints a line "time_s=<seconds>" so the scripts in
 * ../scripts can parse it automatically. */
#ifndef TIMING_H
#define TIMING_H
#include <time.h>

static inline double wtime(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
}
#endif
