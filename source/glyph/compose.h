// source/glyph/compose.h
// Mark and composition helpers for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_COMPOSE_H
#define SINTER_COMPOSE_H
#include "region.h"

// standard stroke width of combining marks
#define MW 72.0

// builds the primitives of a combining mark; returns 0 for unknown cp
int mark_prims(int cp, Glyph *g, int normalize);

// rotates the glyph 180 degrees around its ink center
void glyph_rot180_center(Glyph *g);

// copies every primitive of src onto dst, moved by (dx, dy)
void glyph_append_moved(Glyph *dst, const Glyph *src, double dx, double dy);

#endif
