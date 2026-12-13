// Imports
#include "simulation.h"
#include <stdlib.h>
#include <omp.h>

// Row and column increments to get N,E,S,W (in this order)
static const int DR[4] = {-1, 0, 1, 0};
static const int DC[4] = { 0, 1, 0, -1};

// Parameters necessary only for the parallel static + locks strategy
static omp_lock_t *row_locks = NULL;
static unsigned char *is_boundary = NULL;

// Check conditions and, if good, place a rabbit at its new cell
static inline void place_rabbit(Cell *dst, int proc_age) {
    if (dst->type!=RABBIT || proc_age>dst->proc_age) {
        dst->type = RABBIT;
        dst->proc_age = proc_age;
        dst->food_age = 0;
    }
}

// Check conditions and, if good, place a fox at its new cell
static inline void place_fox(Cell *dst, int proc_age, int food_age) {
    if (dst->type!=FOX || proc_age>dst->proc_age || 
        (proc_age==dst->proc_age && food_age<dst->food_age)) {
        dst->type = FOX;
        dst->proc_age = proc_age;
        dst->food_age = food_age;
    }
}

// Compute how the rabbit moves
static inline void step_rabbit(const Cell *curr, Cell *next, const Config *cfg,
                               int g, int r, int c, int use_locks) {
    
    // Get initial quantities
    const int R = cfg->R;
    const int C = cfg->C;
    const Cell me = curr[r*C + c];

    // Check adjacent cells for empty spots
    int cand_r[4], cand_c[4];
    int p = 0;
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if ((nr>=0 && nr<R) && (nc>=0 && nc<C) &&
            (curr[nr*C + nc].type == EMPTY)) {
            cand_r[p] = nr;  cand_c[p] = nc;
            p++;
        }
    }

    // Stop if there are no candidates
    if (p == 0) {
        Cell *dst = &next[r*C + c];
        dst->type = RABBIT;
        dst->proc_age = me.proc_age + 1;
        dst->food_age = 0;
        return;
    }

    // Choose the candidate based on the rule
    int idx = (g+r+c) % p;
    int nr = cand_r[idx];
    int nc = cand_c[idx];
    int new_proc = 0;

    // Procreate (place new rabbit at the old place)
    if (me.proc_age >= cfg->gen_proc_rabbits) {
        Cell *baby = &next[r*C + c];
        baby->type = RABBIT;
        baby->proc_age = 0;
        baby->food_age = 0;
    } 
    else new_proc = me.proc_age + 1;

    // Place old rabbit at the new place
    if (use_locks && is_boundary[nr]) {
        omp_set_lock(&row_locks[nr]);
        place_rabbit(&next[nr*C + nc], new_proc);
        omp_unset_lock(&row_locks[nr]);
    }
    else place_rabbit(&next[nr*C + nc], new_proc);
}


// Compute how the fox moves 
static inline void step_fox(const Cell *curr, Cell *next, const Config *cfg,
                            int g, int r, int c, int use_locks) {
    
    // Get initial quantities
    const int R = cfg->R;
    const int C = cfg->C;
    const Cell me = curr[r*C + c];

    // Check adjacent cells for rabbits
    int cand_r[4], cand_c[4];
    int p = 0;
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if ((nr>=0 && nr<R) && (nc>=0 && nc<C) &&
            (curr[nr*C + nc].type == RABBIT)) {
            cand_r[p] = nr;  cand_c[p] = nc;
            p++;
        }
    }

    // SITUATION A - EAT ONE RABBIT
    if (p > 0) {

        // Choose the candidate based on the rule
        int idx = (g+r+c) % p;
        int nr = cand_r[idx];
        int nc = cand_c[idx];
        int new_proc = 0;

        // Procreate (place new fox at the old place)
        if (me.proc_age >= cfg->gen_proc_foxes) {
            Cell *baby = &next[r*C + c];
            baby->type = FOX;
            baby->proc_age = 0;
            baby->food_age = 0;
        } else {
            new_proc = me.proc_age + 1;
        }

        // Place old fox at the new place (with food_age = 0)
        if (use_locks && is_boundary[nr]) {
            omp_set_lock(&row_locks[nr]);
            place_fox(&next[nr*C + nc], new_proc, 0);
            omp_unset_lock(&row_locks[nr]);
        }
        else place_fox(&next[nr*C + nc], new_proc, 0);
        return;
    }

    // SITUATION B - NO RABBITS AROUND
    // If fox dies from hunger, return without placing it
    int new_food = me.food_age + 1;
    if (new_food >= cfg->gen_food_foxes)  return;

    // Check adjacent cells for empty spots (same as rabbit!)
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d];
        int nc = c + DC[d];
        if ((nr>=0 && nr<R) && (nc>=0 && nc<C) &&
            (curr[nr*C + nc].type == EMPTY)) {
            cand_r[p] = nr;  cand_c[p] = nc;
            p++;
        }
    }

    // Stop if there are no candidates
    if (p == 0) {
        Cell *dst = &next[r*C + c];
        dst->type = FOX;
        dst->proc_age = me.proc_age + 1;
        dst->food_age = new_food;
        return;
    }

    // Choose the candidate based on the rule
    int idx = (g+r+c) % p;
    int nr = cand_r[idx];
    int nc = cand_c[idx];
    int new_proc = 0;

    // Procreate (place new fox at the old place)
    if (me.proc_age >= cfg->gen_proc_foxes) {
        Cell *baby = &next[r*C + c];
        baby->type = FOX;
        baby->proc_age = 0;
        baby->food_age = 0;
    } else new_proc = me.proc_age + 1;

    // Place old fox at the new place
    if (use_locks && is_boundary[nr]) {
        omp_set_lock(&row_locks[nr]);
        place_fox(&next[nr*C + nc], new_proc, new_food);
        omp_unset_lock(&row_locks[nr]);
    }
    else place_fox(&next[nr*C + nc], new_proc, new_food);
}

// Function to swap world buffers
static void swap_buffers(World *w) {
    Cell *tmp = w->curr;
    w->curr = w->next;
    w->next = tmp;
}


/* --------------------------------------------- */
/* ---------- V1 : SEQUENTIAL VERSION ---------- */
/* --------------------------------------------- */

void simulate_seq(World *w, int debug) {

    // Get initial quantities
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;
    if (debug) print_world(w->curr, cfg, 0);

    // Simulate n_gen generations
    for (int g = 0; g < cfg->n_gen; g++) {

        // STEP 1 - RABBITS
        // Copy cells except for rabbits
        Cell *curr = w->curr;
        Cell *next = w->next;
        for (int i = 0; i < R*C; i++) {
            if (curr[i].type==ROCK || curr[i].type==FOX)  next[i]=curr[i];
            else {
                next[i].type = EMPTY;
                next[i].proc_age = 0;
                next[i].food_age = 0;
            }
        }

        // Move rabbits according to the rules
        for (int r = 0; r<R; r++) {
            int r_off = r * C;
            for (int c = 0; c<C; c++) {
                if (curr[r_off + c].type == RABBIT) 
                    step_rabbit(curr, next, cfg, g, r, c, 0);
            }
        }
        swap_buffers(w);

        // STEP 2 - FOXES
        // Copy cells except for foxes
        curr = w->curr;
        next = w->next;
        for (int i = 0; i < R*C; i++) {
            if (curr[i].type==ROCK || curr[i].type==RABBIT)  next[i]=curr[i];
            else {
                next[i].type = EMPTY;
                next[i].proc_age = 0;
                next[i].food_age = 0;
            }
        }

        // Move foxes according to the rules
        for (int r = 0; r<R; r++) {
            int r_off = r * C;
            for (int c = 0; c<C; c++) {
                if (curr[r_off + c].type == FOX) 
                    step_fox(curr, next, cfg, g, r, c, 0);
            }
        }
        swap_buffers(w);
        if (debug) print_world(w->curr, cfg, g + 1);
    }
}


/* --------------------------------------------- */
/* ----------- V2 : PARALLEL STATIC ------------ */
/* --------------------------------------------- */

void simulate_omp_static(World *w, int debug) {

    // Get initial quantities
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;
    if (debug) print_world(w->curr, cfg, 0);

    // Create locks
    row_locks = (omp_lock_t *)malloc((size_t)R * sizeof(omp_lock_t));
    is_boundary = (unsigned char *)calloc((size_t)R, sizeof(unsigned char));
    for (int r = 0; r<R; r++) omp_init_lock(&row_locks[r]);

    // Begin parallelization
    #pragma omp parallel
    {
        // Divide rows between the threads
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        int base = R / nthreads;
        int rem = R % nthreads;
        int r_start = tid*base + (tid<rem ? tid : rem);
        int r_end = r_start + base + (tid<rem ? 1 : 0);

        // Check those that are boundaries
        if (r_start != r_end) {
            if (r_start>0)  is_boundary[r_start] = 1;
            if (r_end<R)  is_boundary[r_end-1] = 1;
        }
        #pragma omp barrier

        // Simulate n_gen generations
        for (int g = 0; g < cfg->n_gen; g++) {

            // STEP 1 - RABBITS
            // Copy cells except for rabbits
            Cell *curr = w->curr;
            Cell *next = w->next;
            for (int r = r_start; r < r_end; r++) {
                int r_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[r_off+c].type==ROCK || curr[r_off+c].type==FOX) 
                        next[r_off+c] = curr[r_off+c];
                    else {
                        next[r_off+c].type = EMPTY;
                        next[r_off+c].proc_age = 0;
                        next[r_off+c].food_age = 0;
                    }
                }
            }
            #pragma omp barrier

            // Move rabbits according to the rules (using locks now!)
            for (int r = r_start; r<r_end; r++) {
                int r_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[r_off + c].type == RABBIT)
                        step_rabbit(curr, next, cfg, g, r, c, 1);
                }
            }
            #pragma omp barrier

            // Only one thread swaps buffers
            #pragma omp single
            {swap_buffers(w);}

            // STEP 2 - FOXES
            // Copy cells except for foxes
            curr = w->curr;
            next = w->next;
            for (int r = r_start; r < r_end; r++) {
                int r_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[r_off+c].type==ROCK || curr[r_off+c].type==RABBIT)
                        next[r_off+c] = curr[r_off+c];
                    else {
                        next[r_off+c].type = EMPTY;
                        next[r_off+c].proc_age = 0;
                        next[r_off+c].food_age = 0;
                    }
                }
            }
            #pragma omp barrier

            // Move foxes according to the rules (using locks now!)
            for (int r = r_start; r < r_end; r++) {
                int r_off = r * C;
                for (int c = 0; c < C; c++) {
                    if (curr[r_off + c].type == FOX)
                        step_fox(curr, next, cfg, g, r, c, 1);
                }
            }
            #pragma omp barrier

            #pragma omp single
            {swap_buffers(w);
            if (debug) print_world(w->curr, cfg, g + 1);}
        }
    }

    // Remove locks
    for (int r = 0; r<R; r++) omp_destroy_lock(&row_locks[r]);
    free(row_locks);  row_locks = NULL;
    free(is_boundary);  is_boundary = NULL;
}


/* --------------------------------------------- */
/* ----------- V3 : PARALLEL DYNAMIC ----------- */
/* --------------------------------------------- */

void simulate_omp_dynamic(World *w, int debug) {

    // Get initial quantities
    const Config *cfg = &w->cfg;
    const int R = cfg->R;
    const int C = cfg->C;
    if (debug) print_world(w->curr, cfg, 0);

    // Begin parallelization
    #pragma omp parallel
    {
        // Simulate n_gens generations
        for (int g = 0; g < cfg->n_gen; g++) {

            // STEP 1 - RABBITS
            // Copy cells except for rabbits
            Cell *curr = w->curr;
            Cell *next = w->next;
            #pragma omp for schedule(static)
            for (int i = 0; i < R*C; i++) {
                if (curr[i].type==ROCK || curr[i].type==FOX) next[i] = curr[i];
                else {
                    next[i].type = EMPTY;
                    next[i].proc_age = 0;
                    next[i].food_age = 0;
                }
            }

            // Move rabbits according to the rules (using colors now!)
            int CHUNK = 1;  // <-- change this if wanted!
            for (int color = 0; color < 3; color++) {
                #pragma omp for schedule(dynamic, CHUNK)
                for (int r = color; r < R; r += 3) {
                    int r_off = r * C;
                    for (int c = 0; c < C; c++) {
                        if (curr[r_off + c].type == RABBIT) 
                            step_rabbit(curr, next, cfg, g, r, c, 0);
                    }
                }
            }
            #pragma omp single
            {swap_buffers(w);}

            // STEP 2 - FOXES
            // Copy cells except for foxes
            curr = w->curr;
            next = w->next;
            #pragma omp for schedule(static)
            for (int i = 0; i < R*C; i++) {
                if (curr[i].type==ROCK || curr[i].type==RABBIT)next[i] = curr[i];
                else {
                    next[i].type = EMPTY;
                    next[i].proc_age = 0;
                    next[i].food_age = 0;
                }
            }

            // Move foxes according to the rules (using colors now!)
            for (int color = 0; color < 3; color++) {
                #pragma omp for schedule(dynamic, CHUNK)
                for (int r = color; r < R; r += 3) {
                    int r_off = r * C;
                    for (int c = 0; c < C; c++) {
                        if (curr[r_off + c].type == FOX)
                            step_fox(curr, next, cfg, g, r, c, 0);
                    }
                }
            }

            #pragma omp single
            {swap_buffers(w);
            if (debug) print_world(w->curr, cfg, g + 1);}
        }
    }
}
