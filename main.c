// POSIX standard version to use, necessary for the clock_gettime() function
#define _POSIX_C_SOURCE 199309L

// Initial imports
#include "grid.h"
#include "simulation.h"
#include <stdio.h>
#include <time.h>
#ifdef _OPENMP
    #include <omp.h>
#endif

// Function to get the current time in milliseconds
static double get_time_ms(void) {
    #ifdef _OPENMP
        return omp_get_wtime()*1e3;
    #else
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (double)ts.tv_sec*1e3 + (double)ts.tv_nsec/1e6;
    #endif
}

int main(int argc, char **argv) {
    // Define strategy (seq vs. parallel); if parallel, uncomment the preferred option
    #ifdef _OPENMP 
        SimStrategy strategy = SIM_DYNAMIC_3COLOR;  // dynamic + 3color scheduling
        //SimStrategy strategy = SIM_STATIC_LOCKS;  // static + locks
    #else
        SimStrategy strategy = SIM_SEQ;
    #endif


    World world;
    if (world_read_stdin(&world) != 0) {
        return 1;
    }

    // Run simulation
    int trace = 0;  // select 1 to print all generations (for debugging)
    double t_start = get_time_ms();
    world_simulate(&world, strategy, trace);
    double t_end = get_time_ms();

    // If trace==1, prints all generations and running time (for debugging)
    if (trace) {
        world_print_stdout(&world);
        fprintf(stderr, "Execution time: %.3f ms\n", t_end - t_start);
    }

    // Finish simulation
    world_free(&world);
    return 0;
}