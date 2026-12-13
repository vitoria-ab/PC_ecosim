// Imports
#include "grid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Read input into the World object w
int read_input(World *w) {

    // Read configuration parameters
    Config *cfg = &w->cfg;
    scanf("%d %d %d %d %d %d %d",
        &cfg->gen_proc_rabbits,
        &cfg->gen_proc_foxes,
        &cfg->gen_food_foxes,
        &cfg->n_gen,
        &cfg->R,
        &cfg->C,
        &cfg->n_init);

    // Allocate memory for the current and next worlds
    size_t total = (size_t)cfg->R * (size_t)cfg->C;
    w->curr = (Cell *)calloc(total, sizeof(Cell));
    w->next = (Cell *)calloc(total, sizeof(Cell));
    if (!w->curr || !w->next) {
        fprintf(stderr, "Error: memory allocation failed.\n");
        world_free(w);  return -1;
    }

    // Read initial state of the simulation
    char obj[16];  // object
    int x, y;  // coordinates
    for (int i = 0; i < cfg->n_init; i++) {

        // Create cell in the specific coordinates
        scanf("%15s %d %d", obj, &x, &y);
        Cell *cell = &w->curr[x*cfg->C + y];

        // Initialize ages to zero
        cell->proc_age = 0;
        cell->food_age = 0;

        // Select cell type
        if (strcmp(obj, "ROCK") == 0) {cell->type = ROCK;}
        else if (strcmp(obj, "RABBIT") == 0) {cell->type = RABBIT;}
        else if (strcmp(obj, "FOX") == 0) {cell->type = FOX;} 
    }
    return 0;
}

// Free memory allocation
void world_free(World *w) {
    free(w->curr);  free(w->next);
    w->curr = NULL;  w->next = NULL; 
}

// Print output
void print_output(const World *w) {

    // Count number of objects present in the current generation
    const Config *cfg = &w->cfg;
    int total = cfg->R * cfg->C;
    int count = 0;
    for (int i = 0; i < total; i++) 
        if (w->curr[i].type != EMPTY) count++;
    
    // Print configuration parameters
    printf("%d %d %d 0 %d %d %d\n", 
        cfg->gen_proc_rabbits, cfg->gen_proc_foxes, cfg->gen_food_foxes, 
        cfg->R, cfg->C, count);
    
    // Print properties of each object
    for (int r = 0; r < cfg->R; r++) {
        int r_off = r * cfg->C; 
        for (int c = 0; c < cfg->C; c++) {
            unsigned char t = w->curr[r_off + c].type;
            if (t == ROCK) printf("ROCK %d %d\n", r, c);
            else if (t == RABBIT) printf("RABBIT %d %d\n", r, c);
            else if (t == FOX) printf("FOX %d %d\n", r, c);
        }
    }
}

// Debug function, prints the three matrices of objects, procreation age, and hunger
void print_world(const Cell *grid, const Config *cfg, int gen) {

    // Print generation
    if (gen > 0) putchar('\n');
    printf("Generation %d\n", gen);

    // Print one row at a time (all matrices at once)
    for (int r = 0; r < cfg->R; r++) {
        int r_off = r * cfg->C;

        // Matrix of objects
        putchar('|');
        for (int c = 0; c < cfg->C; c++) {
            unsigned char t = grid[r_off + c].type;
            putchar(t==ROCK?'*' : t==RABBIT?'R' : t==FOX?'F' : ' ');
        }
        printf("|   |");

        // Matrix of procreation age
        for (int c = 0; c < cfg->C; c++) {
            Cell cell = grid[r_off + c];
            if (cell.type == ROCK) putchar('*');
            else if (cell.type==RABBIT || cell.type==FOX) 
                putchar('0' + (cell.proc_age%10));
            else putchar(' ');
        }
        printf("| |");

        // Matrix of hunger age
        for (int c = 0; c < cfg->C; c++) {
            Cell cell = grid[r_off + c];
            if (cell.type == ROCK) putchar('*');
            else if (cell.type == RABBIT) putchar('R');
            else if (cell.type == FOX) putchar('0' + (cell.food_age % 10));
            else putchar(' ');
        }
        printf("|\n");
    }
}
