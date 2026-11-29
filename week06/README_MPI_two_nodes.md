# Running MPI on two Ubuntu nodes: step by step

This guide sets up two Ubuntu machines so that one MPI job runs processes on both.
We call them **node1** (where you type `mpirun`) and **node2**, and use **Open MPI**.

The checklist in one line: **same MPI version · passwordless SSH · open firewall · program at
the same path on both nodes**. Almost every problem comes from one of these four.

---

## 1. Network and hostnames (both nodes)

Find the IP address of each machine:

```bash
hostname -I        # e.g. node1: 192.168.1.10   node2: 192.168.1.11
```

Add both machines to `/etc/hosts` on **both** nodes:

```bash
sudo nano /etc/hosts
```

```
192.168.1.10  node1
192.168.1.11  node2
```

Make sure the node names don't also appear on a `127.0.1.1` line. If they do, MPI may try to
connect to localhost. Test from each machine:

```bash
ping -c 2 node2      # from node1
ping -c 2 node1      # from node2
```

## 2. The same user on both nodes

Use a user with the **same username** on both machines, so home directories and paths match:

```bash
sudo adduser mpiuser      # on both nodes, if it doesn't exist yet
```

Do everything below as that user.

## 3. Install the SAME Open MPI version on both nodes

### 3a. Same Ubuntu release on both nodes (easy case)

```bash
sudo apt update
sudo apt install openmpi-bin libopenmpi-dev
mpirun --version          # must print the SAME version on both nodes
```

### 3b. Different Ubuntu releases (different MPI versions)

Each Ubuntu release ships one Open MPI version, and different versions **cannot work together**:

| Ubuntu | Open MPI from `apt` |
|---|---|
| 20.04 | 4.0.3 |
| 22.04 | 4.1.2 |
| 24.04 | 4.1.6 |

A mismatch typically shows up as:
`ORTE_ERROR_LOG: Data unpack had inadequate space in file base/plm_base_launch_support.c`

Choose **one** of the following and do it on **both** nodes.

**Option A: conda-forge (prebuilt, no compiling)**

```bash
wget https://github.com/conda-forge/miniforge/releases/latest/download/Miniforge3-Linux-x86_64.sh
bash Miniforge3-Linux-x86_64.sh -b -p $HOME/miniforge3
$HOME/miniforge3/bin/conda create -y -n mpi -c conda-forge openmpi=4.1.6 gcc
```

MPI directory: `$HOME/miniforge3/envs/mpi`. If that exact version isn't available, run
`conda search -c conda-forge openmpi` and pick one that exists, the same on both nodes.

**Option B: build from source (same version, same directory)**

```bash
sudo apt install build-essential wget
wget https://download.open-mpi.org/release/open-mpi/v4.1/openmpi-4.1.6.tar.gz
tar xf openmpi-4.1.6.tar.gz && cd openmpi-4.1.6
./configure --prefix=/opt/openmpi-4.1.6
make -j$(nproc) && sudo make install          # about 10–20 minutes
```

MPI directory: `/opt/openmpi-4.1.6`.

**Option C: upgrade the older machine** (`sudo do-release-upgrade`, one release at a time)
until both run the same Ubuntu, then use 3a.

For options A and B, put the new MPI first in the `PATH` **at the very top of `~/.bashrc`** on
both nodes. Lines placed lower down are skipped in non-interactive SSH sessions, which is
exactly how `mpirun` reaches the other node.

```bash
# FIRST lines of ~/.bashrc  (use your MPI directory)
export PATH=/opt/openmpi-4.1.6/bin:$PATH
export LD_LIBRARY_PATH=/opt/openmpi-4.1.6/lib:$LD_LIBRARY_PATH
```

To avoid picking up the old version by mistake, remove the apt version:
`sudo apt remove openmpi-bin libopenmpi-dev`.

## 4. Passwordless SSH (both directions)

`mpirun` starts the remote processes over SSH, so it must log in **without a password**.

On **node1**:

```bash
ssh-keygen -t ed25519            # press Enter for every question (no passphrase)
ssh-copy-id mpiuser@node2
ssh-copy-id mpiuser@node1        # also to itself
ssh node2 hostname               # must print "node2" without asking anything
```

Repeat on **node2** towards node1. The first connection asks you to confirm the host key: answer
`yes` once.

## 5. Check that both nodes see the same MPI (from node1)

```bash
which mpirun; mpirun --version
ssh node2 'which mpirun; mpirun --version'
```

Both lines must show the **same path and the same version**. If node2 shows a different one,
go back to step 3 and check the top of node2's `~/.bashrc`.

## 6. Firewall

Open MPI uses random TCP ports between the nodes. On a trusted lab network, allow all traffic
from the other node:

```bash
sudo ufw allow from 192.168.1.11     # on node1
sudo ufw allow from 192.168.1.10     # on node2
```

To open only a fixed port range instead, see step 11.

## 7. The test programs

Create a folder on node1, `mkdir -p ~/mpi && cd ~/mpi`, with these files.

**`hello_mpi.c`**: one program; every process prints where it runs and sends a message to rank 0.

```c
#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size, len;
    char name[MPI_MAX_PROCESSOR_NAME];
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Get_processor_name(name, &len);
    printf("Hello from rank %d of %d on %s\n", rank, size, name);
    MPI_Finalize();
    return 0;
}

```

**`master.c`** and **`worker.c`**: two **different** programs in the same job (MPMD/MIMD).

```c
/* master.c */
#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size, len;
    char host[MPI_MAX_PROCESSOR_NAME];
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Get_processor_name(host, &len);

    printf("MASTER: I am rank %d on %s. Waiting for %d workers...\n", rank, host, size - 1);
    for (int i = 1; i < size; i++) {
        char msg[512];
        MPI_Status st;
        MPI_Recv(msg, sizeof msg, MPI_CHAR, MPI_ANY_SOURCE, 0, MPI_COMM_WORLD, &st);
        printf("MASTER: got from rank %d -> \"%s\"\n", st.MPI_SOURCE, msg);
    }
    MPI_Finalize();
    return 0;
}
```

```c
/* worker.c */
#include <mpi.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, len;
    char host[MPI_MAX_PROCESSOR_NAME], msg[512];
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Get_processor_name(host, &len);

    long sum = 0;                                   /* different work per worker */
    for (long i = 1; i <= 1000L * rank; i++) sum += i;
    snprintf(msg, sizeof msg, "Hello from worker %d on %s, my sum 1..%d = %ld",
             rank, host, 1000 * rank, sum);
    MPI_Send(msg, (int)strlen(msg) + 1, MPI_CHAR, 0, 0, MPI_COMM_WORLD);
    MPI_Finalize();
    return 0;
}
```

## 8. Put the executables at the SAME path on both nodes

Every node runs its own copy of the executable, from the **same path**. Compile **on each node**:
a program compiled on a newer Ubuntu often won't start on an older one (it needs a newer glibc).

```bash
# on node1
cd ~/mpi
mpicc -O2 hello_mpi.c -o hello_mpi
mpicc -O2 master.c -o master
mpicc -O2 worker.c -o worker

# copy the sources to node2 and compile there as well
ssh node2 mkdir -p ~/mpi
scp hello_mpi.c master.c worker.c node2:~/mpi/
ssh node2 'cd ~/mpi && mpicc -O2 hello_mpi.c -o hello_mpi && mpicc -O2 master.c -o master && mpicc -O2 worker.c -o worker'
```

Alternative: a shared NFS folder mounted at the same path on both nodes. Then compile once,
**on the node with the older Ubuntu**.

## 9. The hostfile

On node1, create `~/mpi/hosts`. `slots` = how many processes each node takes, usually the
number of cores (`nproc`):

```
node1 slots=4
node2 slots=4
```

## 10. Run

If you installed MPI with option A or B of step 3b, add `--prefix <MPI directory>` to every
`mpirun` below, e.g. `--prefix /opt/openmpi-4.1.6`. It makes node2 use the same installation.

**a) Check that processes start on both nodes** (no MPI code involved):

```bash
cd ~/mpi
mpirun --hostfile hosts -np 8 hostname
```

You should see `node1` and `node2` (4 times each).

**b) SPMD: one program, processes on both nodes:**

```bash
mpirun --hostfile hosts -np 8 ./hello_mpi
```


**c) MPMD/MIMD: different programs on different nodes.** The colon separates the programs:

```bash
mpirun -np 1 --host node1 ./master : -np 2 --host node2:2 ./worker
mpirun --hostfile hosts -np 1 --host node1 ./master : -np 2 --host node2:2 ./worker
```

```
MASTER: I am rank 0 on node1. Waiting for 2 workers...
MASTER: got from rank 2 -> "Hello from worker 2 on node2, my sum 1..2000 = 2001000"
MASTER: got from rank 1 -> "Hello from worker 1 on node2, my sum 1..1000 = 500500"
```

Other useful placements:

```bash
mpirun --hostfile hosts -np 2 --map-by node ./hello_mpi     # one process per node
mpirun -np 4 --host node1:2,node2:2 ./hello_mpi             # without a hostfile
mpirun --hostfile hosts -np 8 --display-map ./hello_mpi     # show where each rank runs
```

## 11. Several network interfaces (Wi-Fi + Ethernet, Docker, VPN)

MPI may pick the wrong interface and hang. Tell it which network to use:

```bash
ip -br addr          # find the interface name or subnet
mpirun --hostfile hosts -np 8 \
  --mca btl_tcp_if_include 192.168.1.0/24 \
  --mca oob_tcp_if_include 192.168.1.0/24 ./hello_mpi
```

To use a fixed port range (and open only that range in the firewall), add
`--mca btl_tcp_port_min_v4 10000 --mca btl_tcp_port_range_v4 100`.

## 12. About the output

- **Forwarded output:** the screen output (`printf`) of **all** processes, including those on
  node2, is forwarded to the `mpirun` console on node1.
- **Interleaving:** lines from different processes arrive in no particular order. Use
  `fflush(stdout)` after important prints, or let rank 0 collect and print the results.
- **Input:** keyboard input (stdin) goes **only to rank 0**.
- **Files:** a process on node2 that writes a file with `fopen` creates it **on node2's disk**.
  Only screen output is forwarded.
- **Output options:**

```bash
mpirun --tag-output ...            # prefix each line with the rank that printed it
mpirun --output-filename out ...   # one output file per rank, under out/
```

## 13. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| `Data unpack had inadequate space` | different Open MPI versions on the nodes | step 3b, then check with step 5 |
| Asks for a password / `Permission denied` | SSH keys missing | step 4; test `ssh node2 hostname` |
| `orted` / `prted` / `mpirun: command not found` on node2 | MPI not in `PATH` for non-interactive SSH | `PATH` lines at the **top** of `~/.bashrc` (step 3), or use `--prefix` |
| `ORTE/PRTE was unable to reliably start` | firewall, wrong interface, version mismatch | steps 3, 6, 11 |
| Starts, then hangs with no output | firewall blocks the MPI ports, or wrong interface | steps 6 and 11 |
| `No such file or directory` for the program | executable missing or at a different path on node2 | step 8 |
| Program fails on node2 with a `GLIBC_...` error | compiled on a newer Ubuntu | compile on each node, or on the older one (step 8) |
| `There are not enough slots available` | `-np` larger than the total slots | fix `slots`, or add `--oversubscribe` |
| Everything runs on node1 only | `-np` fits in node1's slots | `--map-by node`, check with `--display-map` |

## If you use MPICH instead of Open MPI

Same requirements: same version everywhere, SSH keys, same paths. Only the hostfile format and
the launch command differ:

```
# hosts
node1:4
node2:4
```

```bash
mpiexec -f hosts -n 8 ./hello_mpi
```
