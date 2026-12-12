// Guarantee that the header file is not included twice
#ifndef GRID_H

    // Imports and definitions
    #define GRID_H

    // Construct of the cell type
    typedef enum {
        EMPTY = 0,
        ROCK = 1,
        RABBIT = 2,
        FOX = 3
    } CellType;

    // Construct of the configuration parameters
    typedef struct {
        int gen_proc_rabbits;
        int gen_proc_foxes;
        int gen_food_foxes;
        int n_gen;
        int R;
        int C;
        int n_init;
    } Config;

    // Construct of the cell parameters at a given moment
    typedef struct {
        unsigned char type;
        int proc_age;
        int food_age;
    } Cell;

    // Construct of the world simulation
    typedef struct {
        Config cfg;
        Cell *curr;
        Cell *next;
    } World;

    // Functions for I/O, print statements, and final memory release
    int world_read_stdin(World *w);
    void world_free(World *w);
    void world_print_stdout(const World *w);
    void world_print_allgen(const Cell *grid, const Config *cfg, int gen);

#endif