#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "compose.h"
#include "extended.h"

#define PI_C 3.14159265358979323846

void glyph_append_moved(Glyph *dst, const Glyph *src, double dx, double dy) {
    for (int i = 0; i < src->n; i++) {
        Glyph one = {0};
        Prim *p;

        one.n = one.cap = 1;
        one.p = malloc(sizeof(Prim));
        memcpy(&one.p[0], &src->p[i], sizeof(Prim));
        one.p[0].path = (Path){0};
        path_init(&one.p[0].path);
        for (int k = 0; k < src->p[i].path.n; k++) path_add(&one.p[0].path, src->p[i].path.p[k].x, src->p[i].path.p[k].y);
        glyph_move(&one, dx, dy);
        if (dst->n == dst->cap) {
            dst->cap = dst->cap ? dst->cap * 2 : 16;
            dst->p = realloc(dst->p, dst->cap * sizeof(Prim));
        }
        p = &dst->p[dst->n++];
        *p = one.p[0];
        free(one.p);
    }
}

static void cedilla_prims(Glyph *g) {
    Path p;
    path_init(&p);
    path_add(&p, 0, 26);
    path_add(&p, 0, -66);
    path_bez(&p, (P2){0, -66}, (P2){0, -110}, (P2){-28, -122}, (P2){-58, -120});
    glyph_stroke(g, p, 56, 1);
}

int mark_prims(int cp, Glyph *g, int normalize) {
    glyph_init(g);
    Path p;
    switch (cp) {
    case 0x0301:
        path_init(&p);
        path_xy(&p, 2, (double[]){-46, 0, 54, 140});
        glyph_stroke(g, p, MW, 0);
        break;
    case 0x0300:
        path_init(&p);
        path_xy(&p, 2, (double[]){-46, 0, 54, 140});
        glyph_stroke(g, p, MW, 0);
        glyph_mirror_x(g);
        break;
    case 0x0302:
        path_init(&p);
        path_xy(&p, 3, (double[]){-84, 0, 0, 90, 84, 0});
        glyph_stroke(g, p, MW, 0);
        break;
    case 0x0303: {
        path_init(&p);
        for (int t = 0; t <= 80; t++)
            path_add(&p, 168.0 * t / 80 - 84, 31 * sin(2 * PI_C * t / 80));
        glyph_stroke(g, p, 50, 1);
        break;
    }
    case 0x0308:
        glyph_dot(g, -68, 0, 96);
        glyph_dot(g, 68, 0, 96);
        break;
    case 0x0306: {
        path_init(&p);
        path_arc(&p, 0, 0, 88, 68, 192, 348);
        glyph_stroke(g, p, MW, 0);
        break;
    }
    case 0x0307:
        glyph_dot(g, 0, 0, 98);
        break;
    case 0x0309:
        path_init(&p);
        path_arc(&p, 0, 48, 52, 44, 178, -84);
        glyph_stroke(g, p, 56, 0);
        break;
    case 0x030C:
        path_init(&p);
        path_xy(&p, 3, (double[]){-84, 0, 0, -90, 84, 0});
        glyph_stroke(g, p, MW, 0);
        break;
    case 0x0327:
        cedilla_prims(g);
        return 1;
    case 0x0328:
        ogonek_prims(g, 0);
        return 1;
    default:
        return 0;
    }
    if (normalize) {
        Box b;
        if (!glyph_ink(g, -1e30, &b)) return 0;
        glyph_move(g, -(b.x0 + b.x1) / 2, -b.y0);
    }
    return 1;
}

void glyph_rot180_center(Glyph *g) {
    Box b;
    if (!glyph_ink(g, -1e30, &b)) return;
    glyph_rot180(g, (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2);
}
