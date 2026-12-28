// source/poly/grid.h
// Uniform-grid edge lookup for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_GRID_H
#define POLY_GRID_H
#include "union.h"

// one directed edge of an input polygon
typedef struct { V2 a, b; int owner; } Edge;

// uniform grid over the edges' bounding box
typedef struct {
    Edge *e;             // the edge array this grid indexes into
    int n;               // number of edges
    double x0, y0, cw, ch;   // grid origin and cell size
    int nx, ny;           // cells per axis
    int **cell;           // per-cell edge id lists
    int *cnt, *cap;       // per-cell fill level and capacity
    int *stamp;           // per-edge query stamp, dedupes results
    int qid;              // current query id
    int *out;             // result buffer of the last query
    int nout, outcap;     // result count and capacity
} Grid;

// builds the grid and bins every edge into the cells it touches
void grid_build(Grid *g, Edge *e, int n);
// collects the edges touching [qx0, qy0] x [qx1, qy1] into g->out
void grid_query(Grid *g, double qx0, double qy0, double qx1, double qy1);
// frees every allocation owned by the grid
void grid_free(Grid *g);
#endif
