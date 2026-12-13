// Guarantee that the header file is not included twice
#ifndef SIMULATION_H

    // Imports
    #define SIMULATION_H
    #include "grid.h"

    // Functions to run the entire simulation
    void simulate_omp_static(World *w, int debug);
    void simulate_omp_dynamic(World *w, int debug);
    void simulate_seq(World *w, int debug);

#endif