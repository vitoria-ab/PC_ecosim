CC      = gcc
CFLAGS  = -O3 -Wall -Wextra -std=c99
OMPFLAG = -fopenmp

SRCS    = main.c grid.c simulation.c
HDRS    = grid.h simulation.h

.PHONY: all seq tsan clean

all: ecosystem

ecosystem: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(OMPFLAG) -o $@ $(SRCS)

seq: ecosystem_seq

ecosystem_seq: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

tsan: ecosystem_tsan

ecosystem_tsan: $(SRCS) $(HDRS)
	$(CC) -O1 -g -Wall -Wextra -std=c99 $(OMPFLAG) -fsanitize=thread -o $@ $(SRCS)

clean:
	rm -f ecosystem ecosystem_seq ecosystem_tsan *.o