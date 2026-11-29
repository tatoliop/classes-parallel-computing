/* Ring: a token travels 0 -> 1 -> ... -> size-1 -> 0, each rank adds its rank.
 * After the trip rank 0 prints the sum (expected: size*(size-1)/2).
 *   mpirun -np 5 ./ring
 * Exercise: make EVERY rank print the sum of all ranks using only point-to-point
 * messages (hint: go around the ring a second time, or compare with MPI_Allreduce). */
#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size, val = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    int next = (rank + 1) % size, prev = (rank + size - 1) % size;

    if (size == 1) {
        printf("single process: sum=0 (run with mpirun -np 4 ./ring)\n");
    } else if (rank == 0) {
        val = 0;                                          /* rank 0 adds 0 */
        MPI_Send(&val, 1, MPI_INT, next, 0, MPI_COMM_WORLD);
        MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("final ring sum=%d expected=%d\n", val, size * (size - 1) / 2);
    } else {
        MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        val += rank;
        printf("rank=%d current rink sum=%d\n", rank, val);
        MPI_Send(&val, 1, MPI_INT, next, 0, MPI_COMM_WORLD);
    }
    MPI_Finalize();
    return 0;
}
