#ifndef SINTER_COMPOSE_H
#define SINTER_COMPOSE_H
#include "region.h"

#define MW 72.0

int mark_prims(int cp, Glyph *g, int normalize);

void glyph_rot180_center(Glyph *g);

void glyph_append_moved(Glyph *dst, const Glyph *src, double dx, double dy);

#endif
