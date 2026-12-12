#include "grid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int world_read_stdin(World *w) {
    Config *cfg = &w->cfg;
    if (scanf("%d %d %d %d %d %d %d",
              &cfg->gen_proc_rabbits,
              &cfg->gen_proc_foxes,
              &cfg->gen_food_foxes,
              &cfg->n_gen,
              &cfg->R,
              &cfg->C,
              &cfg->n_init) != 7) {
        fprintf(stderr, "Error: failed to read configuration header.\n");
        return -1;
    }

    size_t total = (size_t)cfg->R * (size_t)cfg->C;
    w->curr = (Cell *)calloc(total, sizeof(Cell));
    w->next = (Cell *)calloc(total, sizeof(Cell));
    if (!w->curr || !w->next) {
        fprintf(stderr, "Error: memory allocation failed.\n");
        world_free(w);
        return -1;
    }

    char obj[16];
    int x, y;
    for (int i = 0; i < cfg->n_init; i++) {
        if (scanf("%15s %d %d", obj, &x, &y) != 3) {
            fprintf(stderr, "Error: failed to read object %d.\n", i);
            world_free(w);
            return -1;
        }
        if (x < 0 || x >= cfg->R || y < 0 || y >= cfg->C) {
            fprintf(stderr, "Error: coordinates (%d, %d) out of bounds.\n", x, y);
            world_free(w);
            return -1;
        }

        Cell *cell = &w->curr[x * cfg->C + y];
        cell->proc_age = 0;
        cell->food_age = 0;

        if (strcmp(obj, "ROCK") == 0) {
            cell->type = ROCK;
        } else if (strcmp(obj, "RABBIT") == 0) {
            cell->type = RABBIT;
        } else if (strcmp(obj, "FOX") == 0) {
            cell->type = FOX;
        } else {
            fprintf(stderr, "Error: unknown object '%s'.\n", obj);
            world_free(w);
            return -1;
        }
    }

    return 0;
}

void world_free(World *w) {
    free(w->curr);
    free(w->next);
    w->curr = NULL;
    w->next = NULL;
}

void world_print_stdout(const World *w) {
    const Config *cfg = &w->cfg;
    int total = cfg->R * cfg->C;
    int count = 0;

    for (int i = 0; i < total; i++) {
        if (w->curr[i].type != EMPTY) {
            count++;
        }
    }

    printf("%d %d %d 0 %d %d %d\n",
           cfg->gen_proc_rabbits,
           cfg->gen_proc_foxes,
           cfg->gen_food_foxes,
           cfg->R,
           cfg->C,
           count);

    for (int r = 0; r < cfg->R; r++) {
        int row_off = r * cfg->C;
        for (int c = 0; c < cfg->C; c++) {
            unsigned char t = w->curr[row_off + c].type;
            if (t == ROCK) {
                printf("ROCK %d %d\n", r, c);
            } else if (t == RABBIT) {
                printf("RABBIT %d %d\n", r, c);
            } else if (t == FOX) {
                printf("FOX %d %d\n", r, c);
            }
        }
    }
}

static void print_border(int C) {
    for (int k = 0; k < C + 2; k++) putchar('-');
    printf("   ");
    for (int k = 0; k < C + 2; k++) putchar('-');
    putchar(' ');
    for (int k = 0; k < C + 2; k++) putchar('-');
    putchar('\n');
}

/* Imprime no formato exato dos ficheiros allgen5x5 / allgen10x10 / allgen20x20 */
void world_print_allgen(const Cell *grid, const Config *cfg, int gen) {
    if (gen > 0) {
        putchar('\n');
    }
    printf("Generation %d\n", gen);
    print_border(cfg->C);

    for (int r = 0; r < cfg->R; r++) {
        int row_off = r * cfg->C;

        /* Painel 1: Ecossistema */
        putchar('|');
        for (int c = 0; c < cfg->C; c++) {
            unsigned char t = grid[row_off + c].type;
            putchar(t == ROCK ? '*' : t == RABBIT ? 'R' : t == FOX ? 'F' : ' ');
        }
        printf("|   |");

        /* Painel 2: Idade de procriacao */
        for (int c = 0; c < cfg->C; c++) {
            Cell cell = grid[row_off + c];
            if (cell.type == ROCK) {
                putchar('*');
            } else if (cell.type == RABBIT || cell.type == FOX) {
                putchar('0' + (cell.proc_age % 10));
            } else {
                putchar(' ');
            }
        }
        printf("| |");

        /* Painel 3: Idade de fome das raposas */
        for (int c = 0; c < cfg->C; c++) {
            Cell cell = grid[row_off + c];
            if (cell.type == ROCK) {
                putchar('*');
            } else if (cell.type == RABBIT) {
                putchar('R');
            } else if (cell.type == FOX) {
                putchar('0' + (cell.food_age % 10));
            } else {
                putchar(' ');
            }
        }
        printf("|\n");
    }

    print_border(cfg->C);
}