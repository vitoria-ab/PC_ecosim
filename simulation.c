#include "ecosystem.h"
#include <stdlib.h>

#ifdef _OPENMP
#include <omp.h>
#endif

static const int DR[4] = {-1, 0, 1, 0}; /* North, East, South, West */
static const int DC[4] = { 0, 1, 0, -1};

static inline void place_rabbit(Cell *dst, int proc_age) {
    if (dst->type != RABBIT || proc_age > dst->proc_age) {
        dst->type     = RABBIT;
        dst->proc_age = proc_age;
        dst->food_age = 0;
    }
}

static inline void place_fox(Cell *dst, int proc_age, int food_age) {
    if (dst->type != FOX ||
        proc_age > dst->proc_age ||
        (proc_age == dst->proc_age && food_age < dst->food_age)) {
        dst->type     = FOX;
        dst->proc_age = proc_age;
        dst->food_age = food_age;
    }
}

static inline void step_rabbit(const Cell *curr, Cell *next, const Config *cfg,
                               int g, int r, int c
#ifdef _OPENMP
                               , omp_lock_t *row_locks, const unsigned char *is_boundary
#endif
                               ) {
    const int R = cfg->R;
    const int C = cfg->C;
    const Cell me = curr[r * C + c];

    int cand_r[4], cand_c[4];
    int p = 0;

    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if (nr >= 0 && nr < R && nc >= 0 && nc < C &&
            curr[nr * C + nc].type == EMPTY) {
            cand_r[p] = nr;
            cand_c[p] = nc;
            p++;
        }
    }

    if (p == 0) {
        Cell *dst = &next[r * C + c];
        dst->type     = RABBIT;
        dst->proc_age = me.proc_age + 1;
        dst->food_age = 0;
        return;
    }

    int idx = (g + r + c) % p;
    int nr  = cand_r[idx];
    int nc  = cand_c[idx];
    int new_proc;

    if (me.proc_age >= cfg->gen_proc_rabbits) {
        Cell *baby = &next[r * C + c];
        baby->type     = RABBIT;
        baby->proc_age = 0;
        baby->food_age = 0;
        new_proc = 0;
    } else {
        new_proc = me.proc_age + 1;
    }

#ifdef _OPENMP
    if (row_locks && is_boundary[nr]) {
        omp_set_lock(&row_locks[nr]);
        place_rabbit(&next[nr * C + nc], new_proc);
        omp_unset_lock(&row_locks[nr]);
        return;
    }
#endif
    place_rabbit(&next[nr * C + nc], new_proc);
}

static inline void step_fox(const Cell *curr, Cell *next, const Config *cfg,
                            int g, int r, int c
#ifdef _OPENMP
                            , omp_lock_t *row_locks, const unsigned char *is_boundary
#endif
                            ) {
    const int R = cfg->R;
    const int C = cfg->C;
    const Cell me = curr[r * C + c];

    int cand_r[4], cand_c[4];
    int p = 0;

    /* 1. Try to eat an adjacent rabbit */
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if (nr >= 0 && nr < R && nc >= 0 && nc < C &&
            curr[nr * C + nc].type == RABBIT) {
            cand_r[p] = nr;
            cand_c[p] = nc;
            p++;
        }
    }

    if (p > 0) {
        int idx = (g + r + c) % p;
        int nr  = cand_r[idx];
        int nc  = cand_c[idx];
        int new_proc;

        if (me.proc_age >= cfg->gen_proc_foxes) {
            Cell *baby = &next[r * C + c];
            baby->type     = FOX;
            baby->proc_age = 0;
            baby->food_age = 0;
            new_proc = 0;
        } else {
            new_proc = me.proc_age + 1;
        }

#ifdef _OPENMP
        if (row_locks && is_boundary[nr]) {
            omp_set_lock(&row_locks[nr]);
            place_fox(&next[nr * C + nc], new_proc, 0);
            omp_unset_lock(&row_locks[nr]);
            return;
        }
#endif
        place_fox(&next[nr * C + nc], new_proc, 0);
        return;
    }

    /* 2. No adjacent rabbit: check starvation before moving to empty cell */
    int new_food = me.food_age + 1;
    if (new_food >= cfg->gen_food_foxes) {
        return;
    }

    /* 3. Try to move to an empty adjacent cell */
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if (nr >= 0 && nr < R && nc >= 0 && nc < C &&
            curr[nr * C + nc].type == EMPTY) {
            cand_r[p] = nr;
            cand_c[p] = nc;
            p++;
        }
    }

    if (p == 0) {
        Cell *dst = &next[r * C + c];
        dst->type     = FOX;
        dst->proc_age = me.proc_age + 1;
        dst->food_age = new_food;
        return;
    }

    int idx = (g + r + c) % p;
    int nr  = cand_r[idx];
    int nc  = cand_c[idx];
    int new_proc;

    if (me.proc_age >= cfg->gen_proc_foxes) {
        Cell *baby = &next[r * C + c];
        baby->type     = FOX;
        baby->proc_age = 0;
        baby->food_age = 0;
        new_proc = 0;
    } else {
        new_proc = me.proc_age + 1;
    }

#ifdef _OPENMP
    if (row_locks && is_boundary[nr]) {
        omp_set_lock(&row_locks[nr]);
        place_fox(&next[nr * C + nc], new_proc, new_food);
        omp_unset_lock(&row_locks[nr]);
        return;
    }
#endif
    place_fox(&next[nr * C + nc], new_proc, new_food);
}

static void swap_buffers(World *w) {
    Cell *tmp = w->curr;
    w->curr   = w->next;
    w->next   = tmp;
}

/* V0: Pure sequential baseline */
static void simulate_seq(World *w, int trace) {
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;
    const int total = R * C;

    if (trace) {
        world_print_allgen(w->curr, cfg, 0);
    }

    for (int g = 0; g < cfg->n_gen; g++) {
        /* Phase 1: Rabbits */
        Cell *curr = w->curr;
        Cell *next = w->next;
        for (int i = 0; i < total; i++) {
            if (curr[i].type == ROCK || curr[i].type == FOX) {
                next[i] = curr[i];
            } else {
                next[i].type = EMPTY;
                next[i].proc_age = 0;
                next[i].food_age = 0;
            }
        }
        for (int r = 0; r < R; r++) {
            int row_off = r * C;
            for (int c = 0; c < C; c++) {
                if (curr[row_off + c].type == RABBIT) {
#ifdef _OPENMP
                    step_rabbit(curr, next, cfg, g, r, c, NULL, NULL);
#else
                    step_rabbit(curr, next, cfg, g, r, c);
#endif
                }
            }
        }
        swap_buffers(w);

        /* Phase 2: Foxes */
        curr = w->curr;
        next = w->next;
        for (int i = 0; i < total; i++) {
            if (curr[i].type == ROCK || curr[i].type == RABBIT) {
                next[i] = curr[i];
            } else {
                next[i].type = EMPTY;
                next[i].proc_age = 0;
                next[i].food_age = 0;
            }
        }
        for (int r = 0; r < R; r++) {
            int row_off = r * C;
            for (int c = 0; c < C; c++) {
                if (curr[row_off + c].type == FOX) {
#ifdef _OPENMP
                    step_fox(curr, next, cfg, g, r, c, NULL, NULL);
#else
                    step_fox(curr, next, cfg, g, r, c);
#endif
                }
            }
        }
        swap_buffers(w);

        if (trace) {
            world_print_allgen(w->curr, cfg, g + 1);
        }
    }
}

#ifdef _OPENMP
/* V1: Static row blocks with per-row boundary locks only */
static void simulate_omp_static_locks(World *w, int trace) {
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;

    omp_lock_t *row_locks = (omp_lock_t *)malloc((size_t)R * sizeof(omp_lock_t));
    unsigned char *is_boundary = (unsigned char *)calloc((size_t)R, sizeof(unsigned char));
    for (int r = 0; r < R; r++) {
        omp_init_lock(&row_locks[r]);
    }

    if (trace) {
        world_print_allgen(w->curr, cfg, 0);
    }

    #pragma omp parallel
    {
        int tid      = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        int base     = R / nthreads;
        int rem      = R % nthreads;
        int r_start  = tid * base + (tid < rem ? tid : rem);
        int r_end    = r_start + base + (tid < rem ? 1 : 0);

        if (r_start < r_end) {
            if (r_start > 0) is_boundary[r_start]     = 1;
            if (r_end < R)   is_boundary[r_end - 1]   = 1;
        }
        #pragma omp barrier

        for (int g = 0; g < cfg->n_gen; g++) {
            /* Phase 1: Rabbits */
            Cell *curr = w->curr;
            Cell *next = w->next;

            for (int r = r_start; r < r_end; r++) {
                int row_off = r * C;
                for (int c = 0; c < C; c++) {
                    Cell cell = curr[row_off + c];
                    if (cell.type == ROCK || cell.type == FOX) {
                        next[row_off + c] = cell;
                    } else {
                        next[row_off + c].type     = EMPTY;
                        next[row_off + c].proc_age = 0;
                        next[row_off + c].food_age = 0;
                    }
                }
            }
            #pragma omp barrier

            for (int r = r_start; r < r_end; r++) {
                int row_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[row_off + c].type == RABBIT) {
                        step_rabbit(curr, next, cfg, g, r, c, row_locks, is_boundary);
                    }
                }
            }
            #pragma omp barrier

            #pragma omp single
            {
                swap_buffers(w);
            }

            /* Phase 2: Foxes */
            curr = w->curr;
            next = w->next;

            for (int r = r_start; r < r_end; r++) {
                int row_off = r * C;
                for (int c = 0; c < C; c++) {
                    Cell cell = curr[row_off + c];
                    if (cell.type == ROCK || cell.type == RABBIT) {
                        next[row_off + c] = cell;
                    } else {
                        next[row_off + c].type     = EMPTY;
                        next[row_off + c].proc_age = 0;
                        next[row_off + c].food_age = 0;
                    }
                }
            }
            #pragma omp barrier

            for (int r = r_start; r < r_end; r++) {
                int row_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[row_off + c].type == FOX) {
                        step_fox(curr, next, cfg, g, r, c, row_locks, is_boundary);
                    }
                }
            }
            #pragma omp barrier

            #pragma omp single
            {
                swap_buffers(w);
                if (trace) {
                    world_print_allgen(w->curr, cfg, g + 1);
                }
            }
        }
    }

    for (int r = 0; r < R; r++) {
        omp_destroy_lock(&row_locks[r]);
    }
    free(row_locks);
    free(is_boundary);
}

/* V2: Lock-free 3-color row striping with dynamic load balancing */
static void simulate_omp_dynamic_3color(World *w, int trace) {
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;
    const int total = R * C;

    if (trace) {
        world_print_allgen(w->curr, cfg, 0);
    }

    #pragma omp parallel
    {
        for (int g = 0; g < cfg->n_gen; g++) {
            /* Phase 1: Rabbits */
            Cell *curr = w->curr;
            Cell *next = w->next;

            #pragma omp for schedule(static)
            for (int i = 0; i < total; i++) {
                if (curr[i].type == ROCK || curr[i].type == FOX) {
                    next[i] = curr[i];
                } else {
                    next[i].type     = EMPTY;
                    next[i].proc_age = 0;
                    next[i].food_age = 0;
                }
            }

            for (int color = 0; color < 3; color++) {
                #pragma omp for schedule(dynamic, 1)
                for (int r = color; r < R; r += 3) {
                    int row_off = r * C;
                    for (int c = 0; c < C; c++) {
                        if (curr[row_off + c].type == RABBIT) {
                            step_rabbit(curr, next, cfg, g, r, c, NULL, NULL);
                        }
                    }
                }
            }

            #pragma omp single
            {
                swap_buffers(w);
            }

            /* Phase 2: Foxes */
            curr = w->curr;
            next = w->next;

            #pragma omp for schedule(static)
            for (int i = 0; i < total; i++) {
                if (curr[i].type == ROCK || curr[i].type == RABBIT) {
                    next[i] = curr[i];
                } else {
                    next[i].type     = EMPTY;
                    next[i].proc_age = 0;
                    next[i].food_age = 0;
                }
            }

            for (int color = 0; color < 3; color++) {
                #pragma omp for schedule(dynamic, 1)
                for (int r = color; r < R; r += 3) {
                    int row_off = r * C;
                    for (int c = 0; c < C; c++) {
                        if (curr[row_off + c].type == FOX) {
                            step_fox(curr, next, cfg, g, r, c, NULL, NULL);
                        }
                    }
                }
            }

            #pragma omp single
            {
                swap_buffers(w);
                if (trace) {
                    world_print_allgen(w->curr, cfg, g + 1);
                }
            }
        }
    }
}
#endif

void world_simulate(World *w, SimStrategy strategy, int trace) {
#ifdef _OPENMP
    if (strategy == SIM_STATIC_LOCKS) {
        simulate_omp_static_locks(w, trace);
    } else if (strategy == SIM_DYNAMIC_3COLOR) {
        simulate_omp_dynamic_3color(w, trace);
    } else {
        simulate_seq(w, trace);
    }
#else
    (void)strategy;
    simulate_seq(w, trace);
#endif
}