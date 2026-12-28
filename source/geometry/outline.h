// source/geometry/outline.h
// Fitted outline types for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_OUTLINE_H
#define SINTER_OUTLINE_H
#include "region.h"

// one path piece: a straight step or a quadratic curve
typedef struct { int is_q; P2 c, e; } Seg;                       // is_q: 1 = quadratic with control c
// a closed contour: start point plus the segments that follow it
typedef struct { P2 start; int nseg; Seg *seg; } Contour;
// a set of contours, one per ring of the glyph
typedef struct { Contour *c; int n; } Outline;

// reduces a ring's point count while staying within tol of the original shape
void simplify_ring(Ring *r, double tol);
// shifts a letter's rings so its advance suits the codepoint class; returns the advance
double place_glyph(Rings *rs, int cp, double *shift);
// fits a sampled ring into line and quadratic segments; returns 0 on failure
int fit_ring(const P2 *src, int n, Contour *out);
// frees the segment storage of a contour
void contour_free(Contour *c);
#endif
