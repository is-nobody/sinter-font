// source/poly/grid.c
// Uniform-grid edge lookup for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include "grid.h"

// appends one edge id to a cell, growing the list as needed
static void cell_push(Grid *g, int c, int id) {
    if (g->cnt[c] == g->cap[c]) {
        g->cap[c] = g->cap[c] ? 2 * g->cap[c] : 4;
        g->cell[c] = realloc(g->cell[c], g->cap[c] * sizeof(int));
    }
    g->cell[c][g->cnt[c]++] = id;
}

// clamps v into [lo, hi]
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// cell range covering the box [x0, y0] x [x1, y1]
static void cells_of(const Grid *g, double x0, double y0, double x1, double y1, int *i0, int *i1, int *j0, int *j1) {
    *i0 = clampi((int)floor((x0 - g->x0) / g->cw), 0, g->nx - 1);
    *i1 = clampi((int)floor((x1 - g->x0) / g->cw), 0, g->nx - 1);
    *j0 = clampi((int)floor((y0 - g->y0) / g->ch), 0, g->ny - 1);
    *j1 = clampi((int)floor((y1 - g->y0) / g->ch), 0, g->ny - 1);
}

// builds the grid and bins every edge into the cells it touches
void grid_build(Grid *g, Edge *e, int n) {
    double lx = 1e300, ly = 1e300, hx = -1e300, hy = -1e300;
    for (int i = 0; i < n; i++) {
        if (e[i].a.x < lx) lx = e[i].a.x;
        if (e[i].b.x < lx) lx = e[i].b.x;
        if (e[i].a.y < ly) ly = e[i].a.y;
        if (e[i].b.y < ly) ly = e[i].b.y;
        if (e[i].a.x > hx) hx = e[i].a.x;
        if (e[i].b.x > hx) hx = e[i].b.x;
        if (e[i].a.y > hy) hy = e[i].a.y;
        if (e[i].b.y > hy) hy = e[i].b.y;
    }
    if (n == 0) { lx = ly = 0; hx = hy = 1; }
    int k = (int)(1.5 * sqrt((double)n));                  // ~1.5*sqrt(n) cells per axis
    if (k < 1) k = 1;
    if (k > 512) k = 512;
    double W = hx - lx, H = hy - ly;
    if (W <= 0) W = 1;
    if (H <= 0) H = 1;
    g->e = e;
    g->n = n;
    g->x0 = lx;
    g->y0 = ly;
    g->nx = k;
    g->ny = k;
    g->cw = W / k;
    g->ch = H / k;
    int N = g->nx * g->ny;
    g->cell = calloc(N, sizeof(int *));
    g->cnt = calloc(N, sizeof(int));
    g->cap = calloc(N, sizeof(int));
    g->stamp = calloc(n > 0 ? n : 1, sizeof(int));
    g->qid = 0;
    g->out = NULL;
    g->nout = g->outcap = 0;
    for (int i = 0; i < n; i++) {
        int i0, i1, j0, j1;
        cells_of(g, fmin(e[i].a.x, e[i].b.x), fmin(e[i].a.y, e[i].b.y),
                 fmax(e[i].a.x, e[i].b.x), fmax(e[i].a.y, e[i].b.y), &i0, &i1, &j0, &j1);
        for (int j = j0; j <= j1; j++)
            for (int ii = i0; ii <= i1; ii++) cell_push(g, j * g->nx + ii, i);
    }
}

// collects the edges touching [qx0, qy0] x [qx1, qy1] into g->out
void grid_query(Grid *g, double qx0, double qy0, double qx1, double qy1) {
    g->qid++;
    g->nout = 0;
    int i0, i1, j0, j1;
    cells_of(g, qx0, qy0, qx1, qy1, &i0, &i1, &j0, &j1);
    for (int j = j0; j <= j1; j++)
        for (int i = i0; i <= i1; i++) {
            int c = j * g->nx + i;
            for (int k = 0; k < g->cnt[c]; k++) {
                int id = g->cell[c][k];
                if (g->stamp[id] == g->qid) continue;       // already reported this query
                g->stamp[id] = g->qid;
                if (g->nout == g->outcap) {
                    g->outcap = g->outcap ? 2 * g->outcap : 256;
                    g->out = realloc(g->out, g->outcap * sizeof(int));
                }
                g->out[g->nout++] = id;
            }
        }
}

// frees every allocation owned by the grid
void grid_free(Grid *g) {
    int N = g->nx * g->ny;
    for (int c = 0; c < N; c++) free(g->cell[c]);
    free(g->cell); free(g->cnt); free(g->cap); free(g->stamp); free(g->out);
}
