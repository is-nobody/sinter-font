// source/poly/overlay.h
// Boolean overlay operations for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_OVERLAY_H
#define POLY_OVERLAY_H
#include "union.h"

typedef enum { BOOL_UNION, BOOL_DIFF } BoolOp;  // keep A outside B, or A minus B

// overlays two polygon sets: union keeps A outside B, difference keeps A minus B
int boolean_op(BoolOp op, const Poly *A, int na, const Poly *B, int nb, PolySet *out);
#endif
