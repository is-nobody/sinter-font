#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "outline.h"
#include "poly/morph.h"
#include "poly/simplify.h"
#include "poly/union.h"
#include "region.h"

#define QUAD 16
#define MITRE_LIMIT 6.0
#define R_SOFT 17.0
#define R_FILL 10.0
#define DISK_SEG 64
#define SIMPLIFY_IN 0.1
#define PI_R 3.14159265358979323846

typedef struct { V2 *v; int n; } Conv;
typedef struct { Conv *c; int n, cap; } Convs;

static void convs_push(Convs *cs, V2 *v, int n) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0 && fabs(v[i].x - v[m - 1].x) < 1e-9 && fabs(v[i].y - v[m - 1].y) < 1e-9) continue;
        v[m++] = v[i];
    }
    while (m > 1 && fabs(v[m - 1].x - v[0].x) < 1e-9 && fabs(v[m - 1].y - v[0].y) < 1e-9) m--;
    n = m;
    if (n < 3) { free(v); return; }
    double a = 0;
    for (int i = 0; i < n; i++) {
        V2 p = v[i], q = v[(i + 1) % n];
        a += p.x * q.y - q.x * p.y;
    }
    if (fabs(a) < 1e-9) { free(v); return; }
    if (a < 0)
        for (int i = 0, k = n - 1; i < k; i++, k--) { V2 t = v[i]; v[i] = v[k]; v[k] = t; }
    if (cs->n == cs->cap) {
        cs->cap = cs->cap ? 2 * cs->cap : 256;
        cs->c = realloc(cs->c, cs->cap * sizeof(Conv));
    }
    cs->c[cs->n].v = v;
    cs->c[cs->n].n = n;
    cs->n++;
}

static void convs_free(Convs *cs) {
    for (int k = 0; k < cs->n; k++) free(cs->c[k].v);
    free(cs->c);
    cs->c = NULL;
    cs->n = cs->cap = 0;
}

static int halfclip(const V2 *in, int n, double a, double b, double c, V2 *out) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        V2 p = in[i], q = in[(i + 1) % n];
        double dp = a * p.x + b * p.y + c, dq = a * q.x + b * q.y + c;
        if (dp >= 0) out[m++] = p;
        if ((dp >= 0) != (dq >= 0)) {
            double t = dp / (dp - dq);
            out[m++] = (V2){p.x + t * (q.x - p.x), p.y + t * (q.y - p.y)};
        }
    }
    return m;
}

static void conv_halfclip(Conv in, double a, double b, double c, Convs *out) {
    V2 *o = malloc((size_t)(2 * in.n + 4) * sizeof(V2));
    int m = halfclip(in.v, in.n, a, b, c, o);
    if (m >= 3) convs_push(out, o, m);
    else free(o);
}

static void conv_box_clip(Conv in, Box b, Convs *out) {
    Convs cur = {0}, nxt = {0};
    cur.n = 0;
    Conv c0 = in;
    V2 *copy = malloc((size_t)in.n * sizeof(V2));
    memcpy(copy, in.v, (size_t)in.n * sizeof(V2));
    c0.v = copy;
    double hp[4][3] = {{1, 0, -b.x0}, {-1, 0, b.x1}, {0, 1, -b.y0}, {0, -1, b.y1}};
    Conv work = c0;
    for (int k = 0; k < 4; k++) {
        V2 *o = malloc((size_t)(2 * work.n + 4) * sizeof(V2));
        int m = halfclip(work.v, work.n, hp[k][0], hp[k][1], hp[k][2], o);
        free(work.v);
        if (m < 3) { free(o); work.v = NULL; work.n = 0; break; }
        work.v = o;
        work.n = m;
    }
    if (work.v) convs_push(out, work.v, work.n);
    (void)cur; (void)nxt;
}

static void conv_remove_box(Conv in, Box b, Convs *out) {
    conv_halfclip(in, 0, -1, b.y0, out);
    conv_halfclip(in, 0, 1, -b.y1, out);
    Convs band = {0};
    Conv tmp = in;
    V2 *copy = malloc((size_t)in.n * sizeof(V2));
    memcpy(copy, in.v, (size_t)in.n * sizeof(V2));
    tmp.v = copy;
    Convs t1 = {0};
    conv_halfclip(tmp, 0, 1, -b.y0, &t1);
    free(copy);
    for (int k = 0; k < t1.n; k++) {
        conv_halfclip(t1.c[k], 0, -1, b.y1, &band);
        free(t1.c[k].v);
    }
    free(t1.c);
    for (int k = 0; k < band.n; k++) {
        Conv bc = band.c[k];
        conv_halfclip(bc, -1, 0, b.x0, out);
        conv_halfclip(bc, 1, 0, -b.x1, out);
        free(bc.v);
    }
    free(band.c);
}

static void rect_conv(Convs *cs, Box b) {
    V2 *v = malloc(4 * sizeof(V2));
    v[0] = (V2){b.x0, b.y0};
    v[1] = (V2){b.x1, b.y0};
    v[2] = (V2){b.x1, b.y1};
    v[3] = (V2){b.x0, b.y1};
    convs_push(cs, v, 4);
}

static void sector_conv(Convs *cs, P2 c, double r, double a1, double sweep) {
    int steps = (int)ceil(fabs(sweep) / (PI_R / 2) * QUAD);
    if (steps < 1) steps = 1;
    V2 *v = malloc((size_t)(steps + 2) * sizeof(V2));
    v[0] = (V2){c.x, c.y};
    for (int i = 0; i <= steps; i++) {
        double a = a1 + sweep * i / steps;
        v[i + 1] = (V2){c.x + r * cos(a), c.y + r * sin(a)};
    }
    convs_push(cs, v, steps + 2);
}

static void stroke_convs(const Prim *pr, Convs *cs) {
    const Path *pa = &pr->path;
    double h = pr->w * 0.5;
    int n = pa->n;

    int closed = n > 3 && fabs(pa->p[0].x - pa->p[n - 1].x) < 1e-6 && fabs(pa->p[0].y - pa->p[n - 1].y) < 1e-6;
    int m = closed ? n - 1 : n;
    int nseg = closed ? m : m - 1;
    for (int i = 0; i < nseg; i++) {
        P2 A = pa->p[i], B = pa->p[(i + 1) % m];
        double dx = B.x - A.x, dy = B.y - A.y, L = sqrt(dx * dx + dy * dy);
        double ux = dx / L, uy = dy / L;
        V2 *v = malloc(4 * sizeof(V2));
        v[0] = (V2){A.x + uy * h, A.y - ux * h};
        v[1] = (V2){B.x + uy * h, B.y - ux * h};
        v[2] = (V2){B.x - uy * h, B.y + ux * h};
        v[3] = (V2){A.x - uy * h, A.y + ux * h};
        convs_push(cs, v, 4);
    }
    int j0 = closed ? 0 : 1, j1 = closed ? m : m - 1;
    for (int i = j0; i < j1; i++) {
        P2 P0 = pa->p[i];
        P2 Pp = pa->p[(i + m - 1) % m], Pn = pa->p[(i + 1) % m];
        double ax = P0.x - Pp.x, ay = P0.y - Pp.y;
        double la = sqrt(ax * ax + ay * ay);
        ax /= la;
        ay /= la;
        double bx = Pn.x - P0.x, by = Pn.y - P0.y;
        double lb = sqrt(bx * bx + by * by);
        bx /= lb;
        by /= lb;
        double cross = ax * by - ay * bx, dot = ax * bx + ay * by;
        if (fabs(cross) < 1e-12 && dot > 0) continue;
        double s = cross > 0 ? 1.0 : -1.0;
        double u1x = s * ay, u1y = -s * ax;
        double u2x = s * by, u2y = -s * bx;
        double cosphi = u1x * u2x + u1y * u2y;
        if (pr->round_join) {
            double a1 = atan2(u1y, u1x), a2 = atan2(u2y, u2x), d = a2 - a1;
            while (d > PI_R) d -= 2 * PI_R;
            while (d < -PI_R) d += 2 * PI_R;
            sector_conv(cs, P0, h, a1, d);
            continue;
        }
        double ratio = (1.0 + cosphi) > 1e-12 ? 1.0 / sqrt((1.0 + cosphi) * 0.5) : 1e9;
        if (ratio > MITRE_LIMIT) {
            V2 *v = malloc(3 * sizeof(V2));
            v[0] = (V2){P0.x, P0.y};
            v[1] = (V2){P0.x + h * u1x, P0.y + h * u1y};
            v[2] = (V2){P0.x + h * u2x, P0.y + h * u2y};
            convs_push(cs, v, 3);
        } else {
            double k = h / (1.0 + cosphi);
            V2 *v = malloc(4 * sizeof(V2));
            v[0] = (V2){P0.x, P0.y};
            v[1] = (V2){P0.x + h * u1x, P0.y + h * u1y};
            v[2] = (V2){P0.x + (u1x + u2x) * k, P0.y + (u1y + u2y) * k};
            v[3] = (V2){P0.x + h * u2x, P0.y + h * u2y};
            convs_push(cs, v, 4);
        }
    }
}

static void disk_conv(Convs *cs, P2 c, double r) {
    V2 *v = malloc(DISK_SEG * sizeof(V2));
    for (int i = 0; i < DISK_SEG; i++) {
        double a = 2 * PI_R * i / DISK_SEG;
        v[i] = (V2){c.x + r * cos(a), c.y + r * sin(a)};
    }
    convs_push(cs, v, DISK_SEG);
}

static void dot_conv(Convs *cs, P2 c, double side) {
    double r = 0.3 * side, hs = side * 0.5 - r;
    V2 *v = malloc((size_t)(4 * (QUAD + 1)) * sizeof(V2));
    int m = 0;
    double cx[4] = {hs, -hs, -hs, hs}, cy[4] = {hs, hs, -hs, -hs};
    for (int k = 0; k < 4; k++)
        for (int i = 0; i <= QUAD; i++) {
            double a = (k * 90.0 + 90.0 * i / QUAD) * PI_R / 180.0;
            v[m++] = (V2){c.x + cx[k] + r * cos(a), c.y + cy[k] + r * sin(a)};
        }
    convs_push(cs, v, m);
}

static void prim_pieces(const Prim *pr, Convs *out) {
    Convs own = {0};
    if (pr->kind == PRIM_STROKE) stroke_convs(pr, &own);
    else if (pr->kind == PRIM_DISK) disk_conv(&own, pr->c, pr->side);
    else if (pr->kind == PRIM_DOT) dot_conv(&own, pr->c, pr->side);
    else rect_conv(&own, pr->clip);

    Convs cur = {0};
    for (int k = 0; k < own.n; k++) {
        if (pr->has_clip) conv_box_clip(own.c[k], pr->clip, &cur);
        else {
            V2 *c = malloc((size_t)own.c[k].n * sizeof(V2));
            memcpy(c, own.c[k].v, (size_t)own.c[k].n * sizeof(V2));
            convs_push(&cur, c, own.c[k].n);
        }
    }
    convs_free(&own);

    for (int r = 0; r < pr->n_rm; r++) {
        Convs next = {0};
        for (int k = 0; k < cur.n; k++) {
            conv_remove_box(cur.c[k], pr->rm[r], &next);
            free(cur.c[k].v);
        }
        free(cur.c);
        cur = next;
    }

    for (int k = 0; k < cur.n; k++) convs_push(out, cur.c[k].v, cur.c[k].n);
    free(cur.c);
}

static void glyph_pieces(const Glyph *g, Convs *out) {
    for (int k = 0; k < g->n; k++) prim_pieces(&g->p[k], out);
}

static void ring_bounds(const V2 *v, int n, double ymin, Box *b, int *any) {
    for (int i = 0; i < n; i++) {
        if (v[i].y < ymin) continue;
        if (!*any) { b->x0 = b->x1 = v[i].x; b->y0 = b->y1 = v[i].y; *any = 1; }
        if (v[i].x < b->x0) b->x0 = v[i].x;
        if (v[i].x > b->x1) b->x1 = v[i].x;
        if (v[i].y < b->y0) b->y0 = v[i].y;
        if (v[i].y > b->y1) b->y1 = v[i].y;
    }
}

int glyph_ink(const Glyph *g, double ymin, Box *b) {
    Convs cs = {0};
    glyph_pieces(g, &cs);
    int any = 0;
    for (int k = 0; k < cs.n; k++) {
        Convs clip = {0};
        conv_halfclip(cs.c[k], 0, 1, -ymin, &clip);
        for (int t = 0; t < clip.n; t++) ring_bounds(clip.c[t].v, clip.c[t].n, ymin, b, &any);
        if (clip.n == 0) ring_bounds(cs.c[k].v, cs.c[k].n, ymin, b, &any);
        convs_free(&clip);
    }
    convs_free(&cs);
    return any;
}

static void union_of(const Convs *cs, PolySet *u) {
    Poly *P = malloc((size_t)(cs->n > 0 ? cs->n : 1) * sizeof(Poly));
    for (int k = 0; k < cs->n; k++) {
        P[k].p = cs->c[k].v;
        P[k].n = cs->c[k].n;
    }
    poly_union(P, cs->n, u);
    free(P);
}

static void soften(PolySet *u, PolySet *out) {
    poly_simplify_set(u, SIMPLIFY_IN);
    PolySet o;
    region_open(u->r, u->n, R_SOFT, &o);
    region_close(o.r, o.n, R_FILL, out);
    polyset_free(&o);
}

static void to_rings(const PolySet *s, double tol, Rings *out) {
    out->r = NULL;
    out->n = out->cap = 0;
    for (int r = 0; r < s->n; r++) {
        const Poly *P = &s->r[r];
        if (P->n < 3) continue;
        Ring R;
        R.n = P->n;
        R.p = malloc((size_t)R.n * sizeof(P2));
        for (int i = 0; i < R.n; i++) R.p[i] = (P2){P->p[R.n - 1 - i].x, P->p[R.n - 1 - i].y};
        if (out->n == out->cap) {
            out->cap = out->cap ? 2 * out->cap : 16;
            out->r = realloc(out->r, out->cap * sizeof(Ring));
        }
        out->r[out->n++] = R;
    }
    for (int r = 0; r < out->n; r++) simplify_ring(&out->r[r], tol);
}

void glyph_soft_rings(const Glyph *g, double tol, Rings *out) {
    Convs cs = {0};
    glyph_pieces(g, &cs);
    PolySet u = {0}, s = {0};
    union_of(&cs, &u);
    soften(&u, &s);
    to_rings(&s, tol, out);
    polyset_free(&s);
    polyset_free(&u);
    convs_free(&cs);
}

void rings_free(Rings *rs) {
    for (int i = 0; i < rs->n; i++) free(rs->r[i].p);
    free(rs->r);
    rs->r = NULL;
    rs->n = rs->cap = 0;
}

int soft_ink(const Glyph *g, double ymin, Box *b) {
    Convs cs = {0};
    glyph_pieces(g, &cs);
    PolySet u = {0}, s = {0};
    union_of(&cs, &u);
    soften(&u, &s);
    int any = 0;
    for (int r = 0; r < s.n; r++) {
        Convs clip = {0};
        conv_halfclip((Conv){s.r[r].p, s.r[r].n}, 0, 1, -ymin, &clip);
        for (int t = 0; t < clip.n; t++) ring_bounds(clip.c[t].v, clip.c[t].n, ymin, b, &any);
        convs_free(&clip);
    }
    polyset_free(&s);
    polyset_free(&u);
    convs_free(&cs);
    return any;
}
