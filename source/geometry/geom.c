// source/geometry/geom.c
// Path construction and primitive transforms for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "geom.h"

#define PI 3.14159265358979323846
#define SQ 2.4                                              // superellipse exponent

// point on the unit superellipse; squarer than a circle at exponent 2.4
void sp_unit(double a, double *ux, double *uy) {
    double c = cos(a), s = sin(a), e = 2.0 / SQ;
    *ux = copysign(pow(fabs(c), e), c);
    *uy = copysign(pow(fabs(s), e), s);
}

// resets a path to empty, without freeing
void path_init(Path *pa) { pa->p = NULL; pa->n = pa->cap = 0; }
// frees the point storage and resets the path
void path_free(Path *pa) { free(pa->p); path_init(pa); }

// appends one point, dropping near-duplicates
void path_add(Path *pa, double x, double y) {
    if (pa->n > 0) {
        double dx = x - pa->p[pa->n - 1].x, dy = y - pa->p[pa->n - 1].y;
        if (sqrt(dx * dx + dy * dy) <= 1e-3) return;
    }
    if (pa->n == pa->cap) {
        pa->cap = pa->cap ? pa->cap * 2 : 64;
        pa->p = realloc(pa->p, pa->cap * sizeof(P2));
    }
    pa->p[pa->n].x = x;
    pa->p[pa->n].y = y;
    pa->n++;
}

// appends n points from a flat x0, y0, x1, y1, ... array
void path_xy(Path *pa, int n, const double *xy) {
    for (int i = 0; i < n; i++) path_add(pa, xy[2 * i], xy[2 * i + 1]);
}

// appends a superellipse arc from a0 to a1 degrees
void path_arc(Path *pa, double cx, double cy, double rx, double ry, double a0, double a1) {
    int n = (int)(fabs(a1 - a0) / 2.0) + 1;                 // one step per ~2 degrees
    if (n < 2) n = 2;
    for (int i = 0; i <= n; i++) {
        double ux, uy;
        sp_unit((a0 + (a1 - a0) * i / n) * PI / 180.0, &ux, &uy);
        path_add(pa, cx + rx * ux, cy + ry * uy);
    }
}

// appends a full superellipse loop
void path_ring(Path *pa, double cx, double cy, double rx, double ry) {
    const int n = 181;
    P2 pts[182];
    for (int i = 0; i <= n; i++) {
        double ux, uy;
        sp_unit((360.0 * i / n) * PI / 180.0, &ux, &uy);
        pts[i].x = cx + rx * ux;
        pts[i].y = cy + ry * uy;
    }
    pts[n] = pts[0];                                        // close the loop
    for (int i = 0; i <= n; i++) path_add(pa, pts[i].x, pts[i].y);
}

// appends a cubic bezier flattened into 28 line segments
void path_bez(Path *pa, P2 p0, P2 p1, P2 p2, P2 p3) {
    const int n = 28;
    for (int i = 0; i <= n; i++) {
        double t = (double)i / n;
        double a = (1 - t) * (1 - t) * (1 - t), b = 3 * (1 - t) * (1 - t) * t;
        double c = 3 * (1 - t) * t * t, d = t * t * t;
        path_add(pa, a * p0.x + b * p1.x + c * p2.x + d * p3.x,
                     a * p0.y + b * p1.y + c * p2.y + d * p3.y);
    }
}

// appends the double-arc s-curve spine used by s, 5 and $
void path_scurve(Path *pa, double cx, double yb, double yt, double rx, double shift, double ta) {
    const double ry_f = 0.235, jt = 238.0;                  // bowl radius factor, joint angle
    double ry = ry_f * (yt - yb);
    double cxu = cx + shift, cyu = yt - ry, cxl = cx - shift, cyl = yb + ry;
    double a = jt * PI / 180.0, ux, uy;
    sp_unit(a, &ux, &uy);
    P2 pu = {cxu + rx * ux, cyu + ry * uy};                 // upper bowl joint
    double ymid = (yb + yt) / 2;
    P2 pl = {2 * cx - pu.x, 2 * ymid - pu.y};               // lower joint, mirrored through the center
    double x1, y1, x0, y0;
    sp_unit(a + 1e-4, &x1, &y1);
    sp_unit(a - 1e-4, &x0, &y0);
    double tx = rx * (x1 - x0), ty = ry * (y1 - y0);
    double ln = hypot(tx, ty);
    tx /= ln;
    ty /= ln;
    double d = hypot(pl.x - pu.x, pl.y - pu.y) / 3;         // handle length: a third of the chord
    P2 c1 = {pu.x + tx * d, pu.y + ty * d}, c2 = {pl.x - tx * d, pl.y - ty * d};
    path_arc(pa, cxu, cyu, rx, ry, ta, jt);
    path_bez(pa, pu, c1, c2, pl);
    path_arc(pa, cxl, cyl, rx, ry, jt - 180, ta - 180);
}

// resets a glyph to empty, without freeing
void glyph_init(Glyph *g) { g->p = NULL; g->n = g->cap = 0; }

// frees every primitive and resets the glyph
void glyph_free(Glyph *g) {
    for (int i = 0; i < g->n; i++) path_free(&g->p[i].path);
    free(g->p);
    glyph_init(g);
}

// appends a zeroed primitive of the given kind to the glyph
static Prim *new_prim(Glyph *g, int kind) {
    if (g->n == g->cap) {
        g->cap = g->cap ? g->cap * 2 : 16;
        g->p = realloc(g->p, g->cap * sizeof(Prim));
    }
    Prim *p = &g->p[g->n++];
    memset(p, 0, sizeof *p);
    p->kind = kind;
    path_init(&p->path);
    return p;
}

// adds a stroked centre-line to the glyph
void glyph_stroke(Glyph *g, Path pa, double w, int round_join) {
    Prim *p = new_prim(g, PRIM_STROKE);
    p->path = pa;
    p->w = w;
    p->round_join = round_join;
}

// adds a rounded square dot of the given side length
void glyph_dot(Glyph *g, double cx, double cy, double side) {
    Prim *p = new_prim(g, PRIM_DOT);
    p->c.x = cx;
    p->c.y = cy;
    p->side = side;
}

// adds a filled rectangle (also used as the clip source)
void glyph_box(Glyph *g, Box b) {
    Prim *p = new_prim(g, PRIM_BOX);
    p->has_clip = 1;
    p->clip = b;
}

// adds a filled circle of the given radius
void glyph_disk(Glyph *g, double cx, double cy, double r) {
    Prim *p = new_prim(g, PRIM_DISK);
    p->c.x = cx;
    p->c.y = cy;
    p->side = r;
}

// moves every primitive of src onto the end of dst, then clears src
void glyph_merge(Glyph *dst, Glyph *src) {
    for (int i = 0; i < src->n; i++) {
        if (dst->n == dst->cap) {
            dst->cap = dst->cap ? dst->cap * 2 : 16;
            dst->p = realloc(dst->p, dst->cap * sizeof(Prim));
        }
        dst->p[dst->n++] = src->p[i];
    }
    free(src->p);
    glyph_init(src);
}

// intersects the clip box of p with b, installing b when there is none yet
static void intersect_clip(Prim *p, Box b) {
    if (!p->has_clip) {
        p->has_clip = 1;
        p->clip = b;
        return;
    }
    if (b.x0 > p->clip.x0) p->clip.x0 = b.x0;
    if (b.y0 > p->clip.y0) p->clip.y0 = b.y0;
    if (b.x1 < p->clip.x1) p->clip.x1 = b.x1;
    if (b.y1 < p->clip.y1) p->clip.y1 = b.y1;
}

// intersects the clip of the newest primitive with b
void glyph_clip_last(Glyph *g, Box b) { intersect_clip(&g->p[g->n - 1], b); }

// intersects the clip of every primitive with b
void glyph_clip_all(Glyph *g, Box b) {
    for (int i = 0; i < g->n; i++) intersect_clip(&g->p[i], b);
}

// marks b as removed from the newest primitive
void glyph_remove_last(Glyph *g, Box b) {
    Prim *p = &g->p[g->n - 1];
    p->rm[p->n_rm++] = b;
}

// maps a box through per-axis functions, keeping it axis-aligned
static Box map_box(Box b, double (*fx)(double, void *), double (*fy)(double, void *), void *ctx) {
    double xa = fx(b.x0, ctx), xb = fx(b.x1, ctx), ya = fy(b.y0, ctx), yb = fy(b.y1, ctx);
    Box r = {fmin(xa, xb), fmin(ya, yb), fmax(xa, xb), fmax(ya, yb)};
    return r;
}

// mirror / identity helpers used by the transforms below
static double neg_x(double v, void *c) { (void)c; return -v; }
static double id_y(double v, void *c) { (void)c; return v; }

typedef struct { double c; } Center;
static double rot_x(double v, void *c) { return 2 * ((Center *)c)->c - v; }   // reflect around a coordinate
static double rot_y(double v, void *c) { return 2 * ((Center *)c)->c - v; }
static double move_x(double v, void *c) { return v + ((Center *)c)->c; }       // translate by a coordinate

// applies per-axis functions to every point, dot and box of the glyph
static void transform_prims(Glyph *g, double (*fx)(double, void *), double (*fy)(double, void *),
                            void *ctx, double (*pfx)(double, void *), double (*pfy)(double, void *)) {
    for (int i = 0; i < g->n; i++) {
        Prim *p = &g->p[i];
        for (int k = 0; k < p->path.n; k++) {
            p->path.p[k].x = pfx(p->path.p[k].x, ctx);
            p->path.p[k].y = pfy(p->path.p[k].y, ctx);
        }
        p->c.x = pfx(p->c.x, ctx);
        p->c.y = pfy(p->c.y, ctx);
        if (p->has_clip) p->clip = map_box(p->clip, fx, fy, ctx);
        for (int r = 0; r < p->n_rm; r++) p->rm[r] = map_box(p->rm[r], fx, fy, ctx);
    }
    (void)pfx;
    (void)pfy;
}

// mirrors the glyph around the y axis
void glyph_mirror_x(Glyph *g) {
    transform_prims(g, neg_x, id_y, NULL, neg_x, id_y);
}

// rotates the glyph 180 degrees around (cx, cy)
void glyph_rot180(Glyph *g, double cx, double cy) {
    Center X = {cx}, Y = {cy};
    for (int i = 0; i < g->n; i++) {
        Prim *p = &g->p[i];
        for (int k = 0; k < p->path.n; k++) {
            p->path.p[k].x = rot_x(p->path.p[k].x, &X);
            p->path.p[k].y = rot_y(p->path.p[k].y, &Y);
        }
        p->c.x = rot_x(p->c.x, &X);
        p->c.y = rot_y(p->c.y, &Y);
        if (p->has_clip) p->clip = map_box(p->clip, rot_x, rot_y, &X);
        for (int r = 0; r < p->n_rm; r++) p->rm[r] = map_box(p->rm[r], rot_x, rot_y, &X);
    }
}

// translates the glyph by (dx, dy)
void glyph_move(Glyph *g, double dx, double dy) {
    for (int i = 0; i < g->n; i++) {
        Prim *p = &g->p[i];
        for (int k = 0; k < p->path.n; k++) {
            p->path.p[k].x += dx;
            p->path.p[k].y += dy;
        }
        p->c.x += dx;
        p->c.y += dy;
        if (p->has_clip) { p->clip.x0 += dx; p->clip.x1 += dx; p->clip.y0 += dy; p->clip.y1 += dy; }
        for (int r = 0; r < p->n_rm; r++) {
            p->rm[r].x0 += dx; p->rm[r].x1 += dx; p->rm[r].y0 += dy; p->rm[r].y1 += dy;
        }
    }
    (void)move_x;
}

// scales the glyph, including stroke widths, by s
void glyph_scale(Glyph *g, double s) {
    for (int i = 0; i < g->n; i++) {
        Prim *p = &g->p[i];
        for (int k = 0; k < p->path.n; k++) {
            p->path.p[k].x *= s;
            p->path.p[k].y *= s;
        }
        if (p->kind == PRIM_STROKE) p->w *= s;
        p->c.x *= s;
        p->c.y *= s;
        p->side *= s;
        if (p->has_clip) { p->clip.x0 *= s; p->clip.x1 *= s; p->clip.y0 *= s; p->clip.y1 *= s; }
        for (int r = 0; r < p->n_rm; r++) {
            p->rm[r].x0 *= s; p->rm[r].x1 *= s; p->rm[r].y0 *= s; p->rm[r].y1 *= s;
        }
    }
}
