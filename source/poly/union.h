// source/poly/union.h
// Polygon and polygon set types for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_UNION_H
#define POLY_UNION_H

typedef struct { double x, y; } V2;                  // one polygon vertex
typedef struct { V2 *p; int n; } Poly;              // one ccw polygon
typedef struct { Poly *r; int n, cap; } PolySet;     // growable set of polygons

// unions n polygons into one set of disjoint outlines
int poly_union(const Poly *in, int n, PolySet *out);
// frees every polygon in the set
void polyset_free(PolySet *s);
#endif
