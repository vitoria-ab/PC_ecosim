# Configure compilation
CC = gcc
CFLAGS = -O3 -Wall -Wextra -std=c99
OMPFLAG = -fopenmp

# Source and header files
SRCS = main.c grid.c simulation.c
HDRS = grid.h simulation.h

# Targets that are not actual files
.PHONY: all seq clean

# Compile the parallel version with OpenMP ("make")
all: ecosystem
ecosystem: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(OMPFLAG) -o $@ $(SRCS)

# Compile the sequential version without OpenMP ("make seq")
seq: ecosystem_seq
ecosystem_seq: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(OMPFLAG) -o $@ $(SRCS)

# Remove generated executables and object files ("make clean")
clean:
	rm -f ecosystem ecosystem_seq *.o
