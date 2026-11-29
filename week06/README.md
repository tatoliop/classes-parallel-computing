# Εβδομάδα 6 – MPI Ι: βασικά και επικοινωνία σημείου προς σημείο

```bash
mpicc --version; mpirun --version
make
mpirun -np 4 ./hello_mpi
mpirun --oversubscribe -np 16 ./hello_mpi       # περισσότερες διεργασίες από πυρήνες
mpirun -np 5 ./ring                              # token στο δακτύλιο, άθροισμα ranks
mpirun -np 2 ./pingpong                          # latency και bandwidth

# Deadlock
timeout 5 mpirun -np 2 ./deadlock_mpi bad        # κολλάει (μήνυμα 40 MB δεν «χωράει» στο buffer)
mpirun -np 2 ./deadlock_mpi sendrecv             # λύση 1
mpirun -np 2 ./deadlock_mpi nonblocking          # λύση 2
```
## Προσοχή
* *«not enough slots»* → `--oversubscribe`. MPICH (macOS/brew παλαιότερο): `mpiexec -n 4 ./hello_mpi`.
* Το `deadlock_mpi bad` με μικρό μήνυμα μπορεί να **δουλέψει** (eager protocol) – γι' αυτό είναι επικίνδυνο bug.
* Ως root (Docker): `export OMPI_ALLOW_RUN_AS_ROOT=1 OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1`.
