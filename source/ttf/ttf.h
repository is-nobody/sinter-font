#ifndef SINTER_TTF_H
#define SINTER_TTF_H
#include "outline.h"
#include "buf.h"

typedef struct { int gid; double dx, dy, s; } Comp;

typedef struct {
    int cp;
    double adv;
    Outline ol;
    int ncomp;
    Comp *comp;
} GlyphRec;

int write_ttf(const char *path, GlyphRec *gl, int ng, int upm, const Buf *gpos, const Buf *gsub);
#endif
