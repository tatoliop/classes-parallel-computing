/* common.h – the few things master.c and worker.c must agree on. */
#ifndef COMMON_H
#define COMMON_H

#define MASTER   0        /* the master is always rank 0 (start it first in mpirun) */
#define MAX_SEG  100      /* maximum number of segments                             */

/* The configuration is sent as one array of 5 doubles.
 * These names say which position holds what. */
#define DURATION 0        /* seconds of data per worker (3600 = 1 hour)             */
#define SEGMENT  1        /* seconds per segment (300 = 5 minutes)                  */
#define T_LOCAL  2        /* worker: local outlier threshold (°C)                   */
#define T_GLOBAL 3        /* master: global outlier threshold (°C)                  */
#define T_REL    4        /* worker: relative outlier threshold (°C)                */
#define NPARAMS  5

#endif
