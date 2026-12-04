# Εβδομάδα 7 – MPI ΙΙ: συλλογικές επικοινωνίες

# MPMD example: one master, many workers

Two different programs run together in **one** MPI job:

- **`worker.c`**: every worker is a temperature sensor. It produces one value per second for an
  hour, averages them per 5 minutes and reports its **local** outliers.
- **`master.c`**: it produces no data. It collects the averages of all workers, computes the
  **network profile** (the average of all workers for every 5 minutes), finds **global** outliers
  and sends the profile back. With it, every worker finds its **relative** outliers.

## Run

```bash
make
mpirun -np 1 ./master : -np 4 ./worker                              # one machine
mpirun -np 1 --host node1 ./master : -np 4 --host node2:4 ./worker  # two machines
```

The `:` separates the two programs. **The master must come first**, so that it gets rank 0;
the workers get ranks 1, 2, 3, 4. Both programs check this.

To change the duration, the segment length or the thresholds, edit the values at step 1 of
`master.c`. The workers receive them from the master.

## What happens, step by step

Both programs must call the **same MPI functions in the same order**, otherwise the job hangs.

| Step | master (rank 0) | workers (rank 1..N) | MPI call |
|---|---|---|---|
| 1 | decides the configuration and **sends** it | **receive** it | `MPI_Bcast` |
| 2 | waits | produce data, average per 5 minutes, print local outliers | `MPI_Barrier` |
| 3 | **receives** the averages of all workers | **send** their 12 averages | `MPI_Gather` |
| 4 | computes the network profile, prints the table and the global outliers | wait | – |
| 5 | **sends** the profile | **receive** it | `MPI_Bcast` |
| 6 | waits | find and print their relative outliers | `MPI_Barrier` |
| 7 | **receives** how many relative outliers each worker found | **send** that number | `MPI_Gather` |

## Example output

```
=== 1 master + 4 workers · 12 segments of 5 minutes ===
[worker 2] mean 22.45 C, one-second spikes 5, local outliers:  minute 40 (+4.5)
[worker 1] mean 21.83 C, one-second spikes 3, local outliers:  minute 5 (+4.0)  minute 40 (+4.1)
...
[master] 5-minute averages (C):
  minute       0     5    10    15    20    25    30    35    40    45    50    55
  worker 1  21.0  25.8  21.1  21.0  21.0  21.0  21.0  21.0  26.0  21.2  21.0  21.0
  ...
  NETWORK   22.5  23.7  22.5  23.7  22.5  22.5  22.5  22.5  27.5  22.5  22.6  22.5
[master] network mean 23.13 C, global outliers:  minute 40 (+4.4)

[worker 1] relative outliers:  minute 5 (+3.4)
[worker 2] relative outliers:  none
...
[master] relative outliers per worker:  worker 1: 1  worker 2: 0  worker 3: 1  worker 4: 0
```