#ifndef SIMULATION_H
#define SIMULATION_H

#include "grid.h"

typedef enum {
    SIM_SEQ            = 0,
    SIM_STATIC_LOCKS   = 1,
    SIM_DYNAMIC_3COLOR = 2
} SimStrategy;

void world_simulate(World *w, SimStrategy strategy, int trace);

#endif /* SIMULATION_H */