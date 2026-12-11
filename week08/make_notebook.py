#!/usr/bin/env python3
"""Builds cuda_colab.ipynb from the .cu files of weeks 10-11 (+ shared headers).
Run once after editing the sources:   python3 make_notebook.py
Open the notebook in Google Colab:  Runtime > Change runtime type > T4 GPU."""
import json
import pathlib

here = pathlib.Path(__file__).resolve().parent
root = here.parent
files = [("cuda_check.h", root / "common/cuda_check.h"), ("timing.h", root / "common/timing.h"),
         ("hello.cu", here / "hello.cu"), ("device_query.cu", here / "device_query.cu"),
         ("vecadd.cu", here / "vecadd.cu"),
         ("matmul_cuda.cu", root / "week11/matmul_cuda.cu"), ("aos_soa.cu", root / "week11/aos_soa.cu")]


def md(t): return {"cell_type": "markdown", "metadata": {}, "source": t.splitlines(True)}
def code(t): return {"cell_type": "code", "metadata": {}, "execution_count": None, "outputs": [], "source": t.splitlines(True)}


cells = [md("# CUDA στο Google Colab\nΒεβαιωθείτε ότι το runtime έχει GPU: *Runtime → Change runtime type → T4 GPU*."),
         code("!nvidia-smi\n!nvcc --version")]
for name, path in files:
    cells.append(code(f"%%writefile {name}\n" + path.read_text()))
cells += [
    md("## Εβδομάδα 10"),
    code("!nvcc -O2 -I. hello.cu -o hello && ./hello"),
    code("!nvcc -O2 -I. device_query.cu -o device_query && ./device_query"),
    code("!nvcc -O2 -I. vecadd.cu -o vecadd && ./vecadd 16777216 256"),
    md("Δοκιμάστε διαφορετικά threads/block: `./vecadd 16777216 32`, `64`, `128`, `512`, `1024`."),
    md("## Εβδομάδα 11"),
    code("!nvcc -O2 -I. matmul_cuda.cu -o matmul_cuda && ./matmul_cuda 1024"),
    code("!nvcc -O2 -I. aos_soa.cu -o aos_soa && ./aos_soa"),
    md("Profiling (αν είναι διαθέσιμο το Nsight Systems): `!nsys profile --stats=true ./matmul_cuda 1024`"),
]
nb = {"cells": cells, "metadata": {"accelerator": "GPU", "kernelspec": {"name": "python3", "display_name": "Python 3"}},
      "nbformat": 4, "nbformat_minor": 5}
(here / "cuda_colab.ipynb").write_text(json.dumps(nb, indent=1))
print("wrote", here / "cuda_colab.ipynb")
