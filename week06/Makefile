include ../common/config.mk
BINS := hello_mpi pingpong ring deadlock_mpi test

all: $(BINS)
%: %.c
	$(MPICC) $(CFLAGS) $< -o $@
clean:
	rm -f $(BINS)
.PHONY: all clean
