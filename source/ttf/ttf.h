// source/ttf/ttf.h
// TrueType writer types for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_TTF_H
#define SINTER_TTF_H
#include "outline.h"
#include "buf.h"

// one composite component: glyph reference plus placement
typedef struct { int gid; double dx, dy, s; } Comp;

// one glyph record: simple (outline) or composite (component list)
typedef struct {
    int cp;          // codepoint, or -1 when the glyph is unencoded
    double adv;      // advance width in design units
    Outline ol;     // fitted contours, for simple glyphs
    int ncomp;      // number of components, 0 for simple glyphs
    Comp *comp;     // component list, for composite glyphs
} GlyphRec;

// serializes the glyph records into a TrueType file; returns 0 on failure
int write_ttf(const char *path, GlyphRec *gl, int ng, int upm, const Buf *gpos, const Buf *gsub);
#endif
