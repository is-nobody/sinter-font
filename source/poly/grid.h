#ifndef POLY_GRID_H
#define POLY_GRID_H
#include "union.h"

typedef struct { V2 a, b; int owner; } Edge;

typedef struct {
    Edge *e;
    int n;
    double x0, y0, cw, ch;
    int nx, ny;
    int **cell;
    int *cnt, *cap;
    int *stamp;
    int qid;
    int *out;
    int nout, outcap;
} Grid;

void grid_build(Grid *g, Edge *e, int n);
void grid_query(Grid *g, double qx0, double qy0, double qx1, double qy1);
void grid_free(Grid *g);
#endif
