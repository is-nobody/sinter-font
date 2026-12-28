// source/glyph/extended.h
// Extended latin glyph builders for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_EXTENDED_H
#define SINTER_EXTENDED_H
#include "geom.h"

// builds a stroke-modified latin letter (d/l-stroke, oe, dotless j); returns 0 for unknown cp
int build_ext_glyph(int cp, Glyph *g);

// horn anchor point of a base letter; returns 0 when it has no horn
int horn_point(int base, double *x, double *y);

// strokes the horn (the 'oh' hook of o+ horn letters)
void horn_prims(Glyph *g, double sx, double sy);

// strokes the ogonek hook at x
void ogonek_prims(Glyph *g, double x);

// ogonek anchor x of a base letter; returns 0 when it has no ogonek
int ogonek_x(int base, double *x);
#endif
