#ifndef SINTER_EXTENDED_H
#define SINTER_EXTENDED_H
#include "geom.h"

int build_ext_glyph(int cp, Glyph *g);

int horn_point(int base, double *x, double *y);

void horn_prims(Glyph *g, double sx, double sy);

void ogonek_prims(Glyph *g, double x);

int ogonek_x(int base, double *x);
#endif
