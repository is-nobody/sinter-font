#ifndef SINTER_OUTLINE_H
#define SINTER_OUTLINE_H
#include "region.h"

typedef struct { int is_q; P2 c, e; } Seg;
typedef struct { P2 start; int nseg; Seg *seg; } Contour;
typedef struct { Contour *c; int n; } Outline;

void simplify_ring(Ring *r, double tol);
double place_glyph(Rings *rs, int cp, double *shift);
int fit_ring(const P2 *src, int n, Contour *out);
void contour_free(Contour *c);
#endif
