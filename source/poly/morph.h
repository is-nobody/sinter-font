// source/poly/morph.h
// Morphological operations on polygon sets for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_MORPH_H
#define POLY_MORPH_H
#include "overlay.h"

// grows every ring outward by r
int region_dilate(const Poly *X, int nx, double r, PolySet *out);
// shrinks every ring inward by r
int region_erode(const Poly *X, int nx, double r, PolySet *out);
// erode then dilate: rounds outer corners, removes spikes
int region_open(const Poly *X, int nx, double r, PolySet *out);
// dilate then erode: fills pits and small holes
int region_close(const Poly *X, int nx, double r, PolySet *out);

// frees a polygon set (alias of polyset_free)
void rings_free_set(PolySet *s);
#endif
