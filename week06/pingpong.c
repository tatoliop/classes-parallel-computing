/* Ping-pong between rank 0 and rank 1: measures latency and bandwidth.
 *   mpirun -np 2 ./pingpong
 * Small messages -> latency; large messages -> bandwidth.
 * Run it on one node (shared memory) and, if you have a cluster, across two nodes. */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (size < 2) {
        if (rank == 0) fprintf(stderr, "need at least 2 processes\n");
        MPI_Finalize();
        return 1;
    }
    const int max_bytes = 1 << 22;                       /* 4 MiB */
    char *buf = calloc(max_bytes, 1);

    if (rank == 0) printf("%10s %14s %16s\n", "bytes", "latency_us", "bandwidth_MB/s");
    for (int bytes = 1; bytes <= max_bytes; bytes *= 4) {
        int reps = bytes <= 65536 ? 1000 : 100;
        MPI_Barrier(MPI_COMM_WORLD);
        double t0 = MPI_Wtime();
        for (int r = 0; r < reps; r++) {
            if (rank == 0) {
                MPI_Send(buf, bytes, MPI_CHAR, 1, 0, MPI_COMM_WORLD);
                MPI_Recv(buf, bytes, MPI_CHAR, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            } else if (rank == 1) {
                MPI_Recv(buf, bytes, MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                MPI_Send(buf, bytes, MPI_CHAR, 0, 0, MPI_COMM_WORLD);
            }
        }
        double one_way = (MPI_Wtime() - t0) / (2.0 * reps);
        if (rank == 0) printf("%10d %14.2f %16.1f\n", bytes, one_way * 1e6, bytes / one_way / 1e6);
    }
    free(buf);
    MPI_Finalize();
    return 0;
}
