# Εβδομάδα 8 – CUDA

## Δύο τρόποι να τρέξετε
**A. Μηχάνημα με NVIDIA GPU + CUDA Toolkit**
```bash
nvidia-smi; nvcc --version
make                              # ή  make NVCCFLAGS="-O2 -arch=native -I../common"
```
**B. Χωρίς NVIDIA κάρτα → Google Colab**
Ανεβάστε το `cuda_colab.ipynb`, *Runtime → Change runtime type → T4 GPU*, και τρέξτε τα κελιά
με τη σειρά. Οι οδηγίες είναι στο [`../docs/SETUP.md`](../docs/SETUP.md).

## Σενάριο επίδειξης
```bash
./hello                            # 2 blocks × 4 threads: δείτε τη σειρά εκτύπωσης (δεν είναι ντετερμινιστική)
./device_query                     # SMs, warp size, shared memory ανά block, max threads/block
./vecadd                           # n = 16M, 256 threads/block: φάσεις h2d / kernel / d2h / cpu
for t in 32 64 128 256 512 1024; do ./vecadd 16777216 $t | tail -2 | head -1; done
```

**Έλεγχος σφαλμάτων:** δείτε το `CUDA_CHECK` και γιατί χρειάζεται και `cudaGetLastError()` μετά το launch
(τα launches είναι ασύγχρονα).

## Προσοχή
* Το `vecadd` κάνει ένα *warm-up* launch πριν τις μετρήσεις: το πρώτο kernel πληρώνει αρχικοποίηση του driver.
* Αν `nvcc` δεν βρίσκει `cuda_check.h`/`timing.h`: χρειάζεται `-I../common` (είναι στο `NVCCFLAGS`).
