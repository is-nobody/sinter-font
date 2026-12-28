#ifndef POLY_MORPH_H
#define POLY_MORPH_H
#include "overlay.h"

int region_dilate(const Poly *X, int nx, double r, PolySet *out);
int region_erode(const Poly *X, int nx, double r, PolySet *out);
int region_open(const Poly *X, int nx, double r, PolySet *out);
int region_close(const Poly *X, int nx, double r, PolySet *out);

void rings_free_set(PolySet *s);
#endif
