// source/poly/chain.h
// Ring chaining from directed edges for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef POLY_CHAIN_H
#define POLY_CHAIN_H
#include "union.h"

// chains directed segments into closed counter-clockwise rings
void chain_rings(const V2 *a, const V2 *b, int n, PolySet *out);
#endif
