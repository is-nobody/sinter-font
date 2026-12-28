#ifndef SINTER_GEOM_H
#define SINTER_GEOM_H

#define BIG 9000.0

typedef struct { double x, y; } P2;
typedef struct { double x0, y0, x1, y1; } Box;

#define BOX(a, b, c, d) ((Box){(a), (b), (c), (d)})
#define CLIPY(y0, y1)   BOX(-BIG, (y0), BIG, (y1))

typedef struct { P2 *p; int n, cap; } Path;

void path_init(Path *pa);
void path_free(Path *pa);
void path_add(Path *pa, double x, double y);
void path_xy(Path *pa, int n, const double *xy);
void path_arc(Path *pa, double cx, double cy, double rx, double ry, double a0, double a1);
void path_ring(Path *pa, double cx, double cy, double rx, double ry);
void path_bez(Path *pa, P2 p0, P2 p1, P2 p2, P2 p3);
void path_scurve(Path *pa, double cx, double yb, double yt, double rx, double shift, double ta);
void sp_unit(double radians, double *ux, double *uy);

enum { PRIM_STROKE = 0, PRIM_DOT = 1, PRIM_BOX = 2, PRIM_DISK = 3 };

typedef struct {
    int kind;
    Path path;
    double w;
    int round_join;
    P2 c;
    double side;
    int has_clip;
    Box clip;
    int n_rm;
    Box rm[2];
} Prim;

typedef struct { Prim *p; int n, cap; } Glyph;

void glyph_init(Glyph *g);
void glyph_free(Glyph *g);
void glyph_stroke(Glyph *g, Path pa, double w, int round_join);
void glyph_dot(Glyph *g, double cx, double cy, double side);
void glyph_box(Glyph *g, Box b);
void glyph_disk(Glyph *g, double cx, double cy, double r);
void glyph_merge(Glyph *dst, Glyph *src);
void glyph_clip_last(Glyph *g, Box b);
void glyph_clip_all(Glyph *g, Box b);
void glyph_remove_last(Glyph *g, Box b);
void glyph_mirror_x(Glyph *g);
void glyph_rot180(Glyph *g, double cx, double cy);
void glyph_move(Glyph *g, double dx, double dy);
void glyph_scale(Glyph *g, double s);

int build_ascii_glyph(int cp, Glyph *g);

#endif
