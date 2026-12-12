#ifndef GRID_H
#define GRID_H

typedef enum {
    EMPTY  = 0,
    ROCK   = 1,
    RABBIT = 2,
    FOX    = 3
} CellType;

typedef struct {
    int gen_proc_rabbits;
    int gen_proc_foxes;
    int gen_food_foxes;
    int n_gen;
    int R;
    int C;
    int n_init;
} Config;

typedef struct {
    unsigned char type;
    int proc_age;
    int food_age;
} Cell;

typedef struct {
    Config cfg;
    Cell *curr;
    Cell *next;
} World;

int  world_read_stdin(World *w);
void world_free(World *w);
void world_print_stdout(const World *w);
void world_print_allgen(const Cell *grid, const Config *cfg, int gen);

#endif /* GRID_H */