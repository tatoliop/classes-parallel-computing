/* master.c – collects and combines the results of the workers (it produces no data).
 *
 *   1. decide the configuration and send it to everybody         (MPI_Bcast)
 *   2. collect the 5-minute averages of every worker              (MPI_Gather)
 *   3. total average per segment = the NETWORK PROFILE, and GLOBAL outliers
 *   4. send the profile to everybody                              (MPI_Bcast)
 *   5. collect how many relative outliers every worker found      (MPI_Gather)
 *
 * Run:  mpirun -np 1 ./master : -np 4 ./worker
 */
#include <math.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (rank != MASTER || size < 2) {
        printf("Start the master first, with workers:  mpirun -np 1 ./master : -np 4 ./worker\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    int workers = size - 1;

    /* ---- 1. the configuration: decided here, sent to everybody ---- */
    double config[NPARAMS];
    config[DURATION] = 3600;      /* 1 hour of data              */
    config[SEGMENT]  = 300;       /* 5-minute segments           */
    config[T_LOCAL]  = 3.0;       /* thresholds in °C            */
    config[T_GLOBAL] = 2.0;
    config[T_REL]    = 2.0;
    MPI_Bcast(config, NPARAMS, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);
    int segment = (int)config[SEGMENT];
    int nseg    = (int)config[DURATION] / segment;

    printf("=== 1 master + %d workers · %d segments of %d minutes ===\n",
           workers, nseg, segment / 60);
    fflush(stdout);

    MPI_Barrier(MPI_COMM_WORLD);                    /* the workers print their local outliers */

    /* ---- 2. collect the averages of everybody ----
     * In MPI_Gather EVERY process sends, the master too. The master has no data,
     * so it sends a row of zeros that we simply ignore.
     * Result: all[r * nseg + j] = segment j of rank r  (row 0 = the master's zeros). */
    double zeros[MAX_SEG] = { 0 };
    double *all = malloc(size * nseg * sizeof(double));
    MPI_Gather(zeros, nseg, MPI_DOUBLE, all, nseg, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);

    /* ---- 3. network profile: the average of all workers, per segment ---- */
    double profile[MAX_SEG];
    for (int j = 0; j < nseg; j++) {
        double sum = 0;
        for (int r = 1; r <= workers; r++)          /* rows 1..workers, row 0 is ignored */
            sum += all[r * nseg + j];
        profile[j] = sum / workers;
    }
    double net_mean = 0;
    for (int j = 0; j < nseg; j++) net_mean += profile[j];
    net_mean /= nseg;

    printf("\n[master] 5-minute averages (C):\n");
    printf("  minute  ");
    for (int j = 0; j < nseg; j++) printf("%6d", j * segment / 60);
    printf("\n");
    for (int r = 1; r <= workers; r++) {
        printf("  worker %d", r);
        for (int j = 0; j < nseg; j++) printf("%6.1f", all[r * nseg + j]);
        printf("\n");
    }
    printf("  NETWORK ");
    for (int j = 0; j < nseg; j++) printf("%6.1f", profile[j]);
    printf("\n[master] network mean %.2f C, global outliers:", net_mean);
    int n_glob = 0;
    for (int j = 0; j < nseg; j++)
        if (fabs(profile[j] - net_mean) > config[T_GLOBAL]) {
            printf("  minute %d (%+.1f)", j * segment / 60, profile[j] - net_mean);
            n_glob++;
        }
    if (n_glob == 0) printf("  none");
    printf("\n\n");
    fflush(stdout);

    /* ---- 4. send the profile to everybody ---- */
    MPI_Bcast(profile, nseg, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);                    /* the workers print their relative outliers */

    /* ---- 5. how many relative outliers did every worker find? ---- */
    int zero = 0;
    int *n_rel = malloc(size * sizeof(int));
    MPI_Gather(&zero, 1, MPI_INT, n_rel, 1, MPI_INT, MASTER, MPI_COMM_WORLD);

    printf("\n[master] relative outliers per worker:");
    for (int r = 1; r <= workers; r++) printf("  worker %d: %d", r, n_rel[r]);
    printf("\n");

    free(all);
    free(n_rel);
    MPI_Finalize();
    return 0;
}
