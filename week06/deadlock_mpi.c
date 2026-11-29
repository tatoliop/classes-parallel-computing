/* Classic MPI deadlock: both ranks Send first, then Receive.
 *   timeout 5 mpirun -np 2 ./deadlock_mpi bad        # hangs (large message => no buffering)
 *   mpirun -np 2 ./deadlock_mpi sendrecv             # fix 1: MPI_Sendrecv
 *   mpirun -np 2 ./deadlock_mpi nonblocking          # fix 2: MPI_Isend/Irecv + Waitall
 * With tiny messages "bad" may seem to work because MPI buffers them (eager
 * protocol) - that is exactly why this bug is dangerous. */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N (10 * 1000 * 1000)       /* 40 MB of ints: far above any eager limit */

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (size != 2) {
        if (rank == 0) fprintf(stderr, "run with exactly 2 processes\n");
        MPI_Finalize();
        return 1;
    }
    const char *mode = argc > 1 ? argv[1] : "bad";
    int other = 1 - rank;
    int *sbuf = malloc(N * sizeof(int)), *rbuf = malloc(N * sizeof(int));
    for (int i = 0; i < N; i++) sbuf[i] = rank;

    printf("rank %d: mode=%s, about to exchange\n", rank, mode);
    fflush(stdout);
    if (!strcmp(mode, "bad")) {
        MPI_Send(sbuf, N, MPI_INT, other, 0, MPI_COMM_WORLD);                 /* both block here */
        MPI_Recv(rbuf, N, MPI_INT, other, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    } else if (!strcmp(mode, "sendrecv")) {
        MPI_Sendrecv(sbuf, N, MPI_INT, other, 0, rbuf, N, MPI_INT, other, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    } else {
        MPI_Request rq[2];
        MPI_Isend(sbuf, N, MPI_INT, other, 0, MPI_COMM_WORLD, &rq[0]);
        MPI_Irecv(rbuf, N, MPI_INT, other, 0, MPI_COMM_WORLD, &rq[1]);
        MPI_Waitall(2, rq, MPI_STATUSES_IGNORE);
    }
    printf("rank %d: exchange finished, received value %d\n", rank, rbuf[N - 1]);
    free(sbuf); free(rbuf);
    MPI_Finalize();
    return 0;
}
