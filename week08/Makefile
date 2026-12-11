include ../common/config.mk
BINS := hello device_query vecadd matmul_cuda

all: $(BINS)
%: %.cu
	$(NVCC) -arch=sm_50 $(NVCCFLAGS) $< -o $@
clean:
	rm -f $(BINS)
.PHONY: all clean
