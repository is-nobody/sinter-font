// source/geometry/region.h
// Glyph rasterization to polygon rings for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_REGION_H
#define SINTER_REGION_H
#include "geom.h"

typedef struct { P2 *p; int n; } Ring;              // one closed polygon
typedef struct { Ring *r; int n, cap; } Rings;      // growable set of rings

// converts a glyph's primitives to softened rings, simplified to tol
void glyph_soft_rings(const Glyph *g, double tol, Rings *out);
// frees the ring storage
void rings_free(Rings *rs);
// unsoftened ink bounds of a glyph above ymin; returns 1 when any ink exists
int glyph_ink(const Glyph *g, double ymin, Box *b);
// ink bounds of the softened glyph; returns 1 when any ink exists
int soft_ink(const Glyph *g, double ymin, Box *b);
#endif
