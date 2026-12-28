// source/glyph/cyrillic.h
// Cyrillic glyph builders for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_CYRILLIC_H
#define SINTER_CYRILLIC_H
#include "geom.h"

// builds one cyrillic letter from its own strokes; returns 0 for unknown cp
int build_cyr_glyph(int cp, Glyph *g);

// builds a base letter by codepoint: ascii below 128, cyrillic above
int build_letter_raw(int cp, Glyph *g);
#endif
