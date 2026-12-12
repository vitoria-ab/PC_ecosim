// Guarantee that the header file is not included twice
#ifndef SIMULATION_H

    // Imports
    #define SIMULATION_H
    #include "grid.h"

    // Construct of the simulation strategy
    typedef enum {
        SIM_SEQ = 0,  // sequential
        SIM_STATIC_LOCKS = 1,  // parallel (static + locks)
        SIM_DYNAMIC_3COLOR = 2  // parallel (dynamic + 3color schedule)
    } SimStrategy;

    // Function to run the entire simulation
    void world_simulate(World *w, SimStrategy strategy, int trace);

#endif