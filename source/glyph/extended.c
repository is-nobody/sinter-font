#include <math.h>
#include <string.h>
#include "extended.h"
#include "compose.h"

#define T_ 86.0
#define XH_ 520.0
#define CH_ 700.0
#define PI_E 3.14159265358979323846

static void sp_pt(double cx, double cy, double rx, double ry, double deg, double *x, double *y) {
    double ux, uy;
    sp_unit(deg * PI_E / 180.0, &ux, &uy);
    *x = cx + rx * ux;
    *y = cy + ry * uy;
}

static void e_bowl(Glyph *g, double cx, double cy, double rx, double ry) {
    Path p;
    path_init(&p);
    path_arc(&p, cx, cy, rx, ry, -7.4, 326);
    glyph_stroke(g, p, T_, 0);
    Path q;
    path_init(&q);
    path_xy(&q, 2, (double[]){cx - rx, cy + 2, cx + rx, cy + 2});
    glyph_stroke(g, q, T_, 0);
}

static void add_stroke(Glyph *g, double w, const double *xy, int n) {
    Path p;
    path_init(&p);
    path_xy(&p, n, xy);
    glyph_stroke(g, p, w, 0);
}

static void with_ascii(Glyph *g, int base_cp) {
    Glyph t;
    build_ascii_glyph(base_cp, &t);
    glyph_merge(g, &t);
    glyph_free(&t);
}

int build_ext_glyph(int cp, Glyph *g) {
    glyph_init(g);
    switch (cp) {
    case 0x0237:
        {
            Path p;
            path_init(&p);
            path_xy(&p, 2, (double[]){200, XH_, 200, -30});
            path_arc(&p, 95, -30, 105, 127, 0, -140);
            glyph_stroke(g, p, T_, 0);
        }
        return 1;
    case 0x0142:
        with_ascii(g, 'l');
        add_stroke(g, 58, (double[]){-34, 292, 126, 438}, 2);
        return 1;
    case 0x0141:
        with_ascii(g, 'L');
        add_stroke(g, 64, (double[]){-36, 285, 172, 468}, 2);
        return 1;
    case 0x0111:
        with_ascii(g, 'd');
        add_stroke(g, 58, (double[]){-171, 612, 19, 612}, 2);
        return 1;
    case 0x0110:
        with_ascii(g, 'D');
        add_stroke(g, 66, (double[]){-68, 350, 170, 350}, 2);
        return 1;
    case 0x0153: {
        Path p;
        path_init(&p);
        path_ring(&p, 215, 260, 185, 225);
        glyph_stroke(g, p, T_, 1);
        e_bowl(g, 585, 260, 185, 225);
        return 1;
    }
    case 0x0152: {
        Path p;
        path_init(&p);
        path_ring(&p, 300, 350, 260, 315);
        glyph_stroke(g, p, T_, 1);
        add_stroke(g, T_, (double[]){560, 0, 560, CH_}, 2);
        add_stroke(g, T_, (double[]){560, 657, 940, 657}, 2);
        add_stroke(g, T_, (double[]){560, 345, 890, 345}, 2);
        add_stroke(g, T_, (double[]){560, 43, 950, 43}, 2);
        glyph_clip_all(g, CLIPY(-20, 720));
        return 1;
    }
    default:
        return 0;
    }
}

int horn_point(int base, double *x, double *y) {
    switch (base) {
    case 'o': sp_pt(260, 260, 217, 225, 30, x, y); return 1;
    case 'O': sp_pt(370, 350, 327, 315, 30, x, y); return 1;
    case 'u': *x = 436; *y = 390; return 1;
    case 'U': *x = 494; *y = 570; return 1;
    default: return 0;
    }
}

void horn_prims(Glyph *g, double s0, double s1) {
    Path p;
    path_init(&p);
    path_bez(&p, (P2){s0, s1}, (P2){s0 + 40, s1 + 4}, (P2){s0 + 84, s1 + 30}, (P2){s0 + 88, s1 + 98});
    glyph_stroke(g, p, 62, 1);
}

static const struct { int base; double x; } OGX[] = {{'a', 435}, {'A', 585}, {'e', 350}, {'E', 418}};

int ogonek_x(int base, double *x) {
    for (unsigned i = 0; i < sizeof OGX / sizeof OGX[0]; i++)
        if (OGX[i].base == base) { *x = OGX[i].x; return 1; }
    return 0;
}

void ogonek_prims(Glyph *g, double x) {
    Path p;
    path_init(&p);
    path_add(&p, x, 30);
    path_add(&p, x, -52);
    path_bez(&p, (P2){x, -52}, (P2){x, -100}, (P2){x + 34, -112}, (P2){x + 70, -92});
    glyph_stroke(g, p, 56, 1);
}
