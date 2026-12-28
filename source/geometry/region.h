#ifndef SINTER_REGION_H
#define SINTER_REGION_H
#include "geom.h"

typedef struct { P2 *p; int n; } Ring;
typedef struct { Ring *r; int n, cap; } Rings;

void glyph_soft_rings(const Glyph *g, double tol, Rings *out);
void rings_free(Rings *rs);
int glyph_ink(const Glyph *g, double ymin, Box *b);
int soft_ink(const Glyph *g, double ymin, Box *b);
#endif
