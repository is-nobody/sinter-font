// source/geometry/geom.h
// Points, paths, boxes and glyph primitives for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_GEOM_H
#define SINTER_GEOM_H

// half-width of the "infinite" band used by clip boxes
#define BIG 9000.0

typedef struct { double x, y; } P2;                       // one point
typedef struct { double x0, y0, x1, y1; } Box;           // axis-aligned rectangle

// box literal, and a full-width clip band limited to [y0, y1]
#define BOX(a, b, c, d) ((Box){(a), (b), (c), (d)})
#define CLIPY(y0, y1)   BOX(-BIG, (y0), BIG, (y1))

// growable polyline
typedef struct { P2 *p; int n, cap; } Path;

// resets a path to empty, without freeing
void path_init(Path *pa);
// frees the point storage and resets the path
void path_free(Path *pa);
// appends one point, dropping near-duplicates
void path_add(Path *pa, double x, double y);
// appends n points from a flat x0, y0, x1, y1, ... array
void path_xy(Path *pa, int n, const double *xy);
// appends a superellipse arc from a0 to a1 degrees
void path_arc(Path *pa, double cx, double cy, double rx, double ry, double a0, double a1);
// appends a full superellipse loop
void path_ring(Path *pa, double cx, double cy, double rx, double ry);
// appends a cubic bezier flattened into line segments
void path_bez(Path *pa, P2 p0, P2 p1, P2 p2, P2 p3);
// appends the double-arc s-curve spine used by s, 5 and $
void path_scurve(Path *pa, double cx, double yb, double yt, double rx, double shift, double ta);
// point on the unit superellipse at the given angle
void sp_unit(double radians, double *ux, double *uy);

// primitive kinds; the union fields below are read per kind
enum { PRIM_STROKE = 0, PRIM_DOT = 1, PRIM_BOX = 2, PRIM_DISK = 3 };

// one drawable piece of a glyph
typedef struct {
    int kind;          // one of the PRIM_* kinds
    Path path;         // centre-line, for strokes
    double w;          // stroke width
    int round_join;    // strokes: 1 for round joins at the corners
    P2 c;              // dot/disk center
    double side;       // dot: square side, disk: radius
    int has_clip;      // 1 when the clip box is active
    Box clip;          // ink is kept inside this box
    int n_rm;          // number of removed rectangles
    Box rm[2];         // ink is cut out of these boxes
} Prim;

// growable list of primitives
typedef struct { Prim *p; int n, cap; } Glyph;

// resets a glyph to empty, without freeing
void glyph_init(Glyph *g);
// frees every primitive and resets the glyph
void glyph_free(Glyph *g);
// adds a stroked centre-line to the glyph
void glyph_stroke(Glyph *g, Path pa, double w, int round_join);
// adds a rounded square dot of the given side length
void glyph_dot(Glyph *g, double cx, double cy, double side);
// adds a filled rectangle (also used as the clip source)
void glyph_box(Glyph *g, Box b);
// adds a filled circle of the given radius
void glyph_disk(Glyph *g, double cx, double cy, double r);
// moves every primitive of src onto the end of dst, then clears src
void glyph_merge(Glyph *dst, Glyph *src);
// intersects the clip of the newest primitive with b
void glyph_clip_last(Glyph *g, Box b);
// intersects the clip of every primitive with b
void glyph_clip_all(Glyph *g, Box b);
// marks b as removed from the newest primitive
void glyph_remove_last(Glyph *g, Box b);
// mirrors the glyph around the y axis
void glyph_mirror_x(Glyph *g);
// rotates the glyph 180 degrees around (cx, cy)
void glyph_rot180(Glyph *g, double cx, double cy);
// translates the glyph by (dx, dy)
void glyph_move(Glyph *g, double dx, double dy);
// scales the glyph, including stroke widths, by s
void glyph_scale(Glyph *g, double s);

// builds one ascii codepoint into strokes; returns 0 for unknown cp
int build_ascii_glyph(int cp, Glyph *g);

#endif
