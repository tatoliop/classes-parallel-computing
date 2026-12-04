/* worker.c – every worker is one temperature sensor.
 *
 *   1. receive the configuration from the master             (MPI_Bcast)
 *   2. produce one value per second, average every 5 minutes
 *   3. find LOCAL outliers and print them
 *   4. send the 5-minute averages to the master              (MPI_Gather)
 *   5. receive the network profile from the master           (MPI_Bcast)
 *   6. find RELATIVE outliers (compared with the network) and print them
 *   7. send the number of relative outliers to the master    (MPI_Gather)
 */
#include <math.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

/* The temperature of sensor `id` at second t.
 * rand_r with a fixed seed gives the SAME "random" numbers on every run. */
double reading(int id, int t, unsigned int *seed) {
    double value = 20.0 + id % 5;                          /* every sensor has its own base: 20–24 °C */
    value += (rand_r(seed) % 100) / 100.0 - 0.5;           /* noise: ±0.5 °C                          */

    if (rand_r(seed) % 900 == 0)                           /* rare one-second spike: +25 °C           */
        value += 25.0;

    int fault_start = 300 * id + 30;                       /* odd sensors: a fault of +6 °C for 4 min */
    if (id % 2 == 1 && t >= fault_start && t < fault_start + 240)
        value += 6.0;

    if (t >= 2400 && t < 2700)                             /* minutes 40–45: ALL sensors +5 °C        */
        value += 5.0;

    return value;
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (rank == MASTER) {
        printf("Start the master first:  mpirun -np 1 ./master : -np 4 ./worker\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* ---- 1. configuration from the master ---- */
    double config[NPARAMS];
    MPI_Bcast(config, NPARAMS, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);
    int duration = (int)config[DURATION];
    int segment  = (int)config[SEGMENT];
    int nseg     = duration / segment;

    /* ---- 2. produce the data and average every `segment` seconds ---- */
    unsigned int seed = 1000 + rank;                       /* every worker has its own seed */
    double avg[MAX_SEG];
    int spikes = 0;
    for (int j = 0; j < nseg; j++) {
        double sum = 0;
        for (int t = j * segment; t < (j + 1) * segment; t++) {
            double x = reading(rank, t, &seed);
            sum += x;
            if (x > 40.0) spikes++;
        }
        avg[j] = sum / segment;
    }

    /* ---- 3. local outliers: segments far from MY OWN mean ---- */
    double my_mean = 0;
    for (int j = 0; j < nseg; j++) my_mean += avg[j];
    my_mean /= nseg;

    printf("[worker %d] mean %.2f C, one-second spikes %d, local outliers:", rank, my_mean, spikes);
    for (int j = 0; j < nseg; j++)
        if (fabs(avg[j] - my_mean) > config[T_LOCAL])
            printf("  minute %d (%+.1f)", j * segment / 60, avg[j] - my_mean);
    printf("\n");
    fflush(stdout);

    MPI_Barrier(MPI_COMM_WORLD);                           /* wait until every worker has printed */

    /* ---- 4. send my averages to the master ---- */
    /* The receive arguments matter only at the master; workers can pass NULL / 0. */
    MPI_Gather(avg, nseg, MPI_DOUBLE, NULL, 0, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);

    /* ---- 5. network profile from the master ---- */
    double profile[MAX_SEG];
    MPI_Bcast(profile, nseg, MPI_DOUBLE, MASTER, MPI_COMM_WORLD);

    /* ---- 6. relative outliers: do I behave differently from the network? ----
     * We remove my own base temperature and the network's, then compare:
     *   difference = (my segment − my mean) − (network segment − network mean)   */
    double net_mean = 0;
    for (int j = 0; j < nseg; j++) net_mean += profile[j];
    net_mean /= nseg;

    int n_rel = 0;
    printf("[worker %d] relative outliers:", rank);
    for (int j = 0; j < nseg; j++) {
        double difference = (avg[j] - my_mean) - (profile[j] - net_mean);
        if (fabs(difference) > config[T_REL]) {
            printf("  minute %d (%+.1f)", j * segment / 60, difference);
            n_rel++;
        }
    }
    if (n_rel == 0) printf("  none");
    printf("\n");
    fflush(stdout);

    MPI_Barrier(MPI_COMM_WORLD);                           /* wait until every worker has printed */

    /* ---- 7. send the number of relative outliers to the master ---- */
    MPI_Gather(&n_rel, 1, MPI_INT, NULL, 0, MPI_INT, MASTER, MPI_COMM_WORLD);

    MPI_Finalize();
    return 0;
}
