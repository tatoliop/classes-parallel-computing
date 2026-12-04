all: master worker

master: master.c common.h
	mpicc -O2 -Wall master.c -o master -lm

worker: worker.c common.h
	mpicc -O2 -Wall worker.c -o worker -lm

run: all
	mpirun -np 1 ./master : -np 4 ./worker

clean:
	rm -f master worker
