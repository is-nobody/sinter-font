// source/poly/simplify.h
// Ring simplification for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_SIMPLIFY_H
#define POLY_SIMPLIFY_H
#include "union.h"
// despikes, simplifies and drops sliver rings in the set
void poly_simplify_set(PolySet *s, double tol);
#endif
