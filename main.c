// POSIX standard version to use, necessary for the clock_gettime() function
#define _POSIX_C_SOURCE 199309L

// Initial imports
#include "grid.h"
#include "simulation.h"
#include <stdio.h>
#include <time.h>
#include <omp.h>

int main(int argc, char **argv) {

    // Read input
    World world;
    read_input(&world);
    int debug = 0;  // 1 to print generations (debugging)
    double t_start = get_time_ms();

    // Run simulation -- CHOOSE STRATEGY HERE
    double t_start = omp_get_wtime()*1e3;
    simulate_omp_static(&world, debug);  // <--
    //simulate_omp_dynamic(&world, debug);  // <--
    //simulate_seq(&world, debug);  // <-- 
    double t_end = omp_get_wtime()*1e3;  
    
    // Output the final parameters and running time
    print_output(&world);
    // fprintf(stderr, "Execution time: %.3f ms\n", t_end - t_start);

    // Finish simulation
    world_free(&world);
    return 0;
}

