// source/glyph/symbols.h
// Symbol glyph builder for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_SYMBOLS_H
#define SINTER_SYMBOLS_H
#include "geom.h"

// builds a punctuation or symbol glyph; returns 0 for unknown cp
int build_sym_glyph(int cp, Glyph *g);
#endif
