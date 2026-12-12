#define _POSIX_C_SOURCE 199309L

#include "grid.h"
#include "simulation.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _OPENMP
#include <omp.h>
#endif

static double get_time_ms(void) {
#ifdef _OPENMP
    return omp_get_wtime() * 1000.0;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
}

int main(int argc, char **argv) {
#ifdef _OPENMP
    SimStrategy strategy = SIM_DYNAMIC_3COLOR;
#else
    SimStrategy strategy = SIM_SEQ;
#endif
    int trace = 0;
    int print_time = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--seq") == 0) {
            strategy = SIM_SEQ;
        } else if (strcmp(argv[i], "--static") == 0) {
            strategy = SIM_STATIC_LOCKS;
        } else if (strcmp(argv[i], "--dynamic") == 0) {
            strategy = SIM_DYNAMIC_3COLOR;
        } else if (strcmp(argv[i], "--trace") == 0) {
            trace = 1;
        } else if (strcmp(argv[i], "--time") == 0) {
            print_time = 1;
        } else {
            fprintf(stderr, "Usage: %s [--seq|--static|--dynamic] [--trace] [--time]\n", argv[0]);
            return 1;
        }
    }

    World world;
    if (world_read_stdin(&world) != 0) {
        return 1;
    }

    /* Mede estritamente a simulacao, excluindo leitura e escrita */
    double t_start = get_time_ms();
    world_simulate(&world, strategy, trace);
    double t_end = get_time_ms();

    if (!trace) {
        world_print_stdout(&world);
    }

    if (print_time) {
        fprintf(stderr, "Execution time: %.3f ms\n", t_end - t_start);
    }

    world_free(&world);
    return 0;
}