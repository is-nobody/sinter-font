// source/poly/union.c
// Overlap removal between polygons for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "chain.h"
#include "grid.h"
#include "union.h"

#define EPS 1e-9

// one directed edge of an input polygon
typedef struct { V2 a, b; int owner; } Seg;
// growable list of edges
typedef struct { Seg *s; int n, cap; } SegList;

// growable list of edge parameters (crossing positions)
typedef struct { double *t; int n, cap; } TBuf;
// appends one parameter to the buffer
static void tb_push(TBuf *b, double t) {
    if (b->n == b->cap) { b->cap = b->cap ? 2 * b->cap : 64; b->t = realloc(b->t, b->cap * sizeof(double)); }
    b->t[b->n++] = t;
}

// appends one edge to the list
static void sl_push(SegList *L, V2 a, V2 b, int owner) {
    if (L->n == L->cap) { L->cap = L->cap ? 2 * L->cap : 512; L->s = realloc(L->s, L->cap * sizeof(Seg)); }
    L->s[L->n].a = a; L->s[L->n].b = b; L->s[L->n].owner = owner; L->n++;
}

// true when the points coincide within eps
static int near(V2 p, V2 q) { return fabs(p.x - q.x) < EPS && fabs(p.y - q.y) < EPS; }

// qsort comparator for doubles
static int cmp_d(const void *p, const void *q) {
    double a = *(const double *)p, b = *(const double *)q;
    return a < b ? -1 : a > b;
}

// collects the parameters where edge (a, b) crosses or touches edge (c, d)
static void crossings(V2 a, V2 b, V2 c, V2 d, TBuf *ts) {
    double rx = b.x - a.x, ry = b.y - a.y, sx = d.x - c.x, sy = d.y - c.y;
    double den = rx * sy - ry * sx;
    double qx = c.x - a.x, qy = c.y - a.y;
    if (fabs(den) < 1e-12) {
        // parallel: push interior endpoints when the edges overlap
        double cr = qx * ry - qy * rx;
        if (fabs(cr) > EPS * sqrt((rx) * (rx) + (ry) * (ry))) return;
        double L2 = rx * rx + ry * ry;
        double t1 = (qx * rx + qy * ry) / L2;
        double t2 = ((d.x - a.x) * rx + (d.y - a.y) * ry) / L2;
        if (t1 > EPS && t1 < 1 - EPS) tb_push(ts, t1);
        if (t2 > EPS && t2 < 1 - EPS) tb_push(ts, t2);
        return;
    }
    double t = (qx * sy - qy * sx) / den;
    double u = (qx * ry - qy * rx) / den;
    if (t > EPS && t < 1 - EPS && u > -EPS && u < 1 + EPS) tb_push(ts, t);
}

// unions n polygons into one set of disjoint outlines
int poly_union(const Poly *in, int n, PolySet *out) {
    out->r = NULL; out->n = out->cap = 0;
    int total = 0;
    for (int i = 0; i < n; i++) total += in[i].n;
    Edge *E = malloc((size_t)(total > 0 ? total : 1) * sizeof(Edge));
    int ne = 0;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < in[i].n; k++) {
            E[ne].a = in[i].p[k];
            E[ne].b = in[i].p[(k + 1) % in[i].n];
            E[ne].owner = i;
            ne++;
        }
    Grid G;
    grid_build(&G, E, ne);
    double GX1 = G.x0 + G.cw * G.nx, GY1 = G.y0 + G.ch * G.ny;   // far edge of the grid

    // split every edge at the crossings with edges of other owners
    SegList all = {0};
    for (int q = 0; q < ne; q++) {
        Edge e = E[q];
        TBuf ts = {0};
        grid_query(&G, fmin(e.a.x, e.b.x), fmin(e.a.y, e.b.y), fmax(e.a.x, e.b.x), fmax(e.a.y, e.b.y));
        for (int c = 0; c < G.nout; c++) {
            Edge f = E[G.out[c]];
            if (f.owner == e.owner) continue;              // same polygon: overlaps resolve later
            crossings(e.a, e.b, f.a, f.b, &ts);
        }
        qsort(ts.t, ts.n, sizeof(double), cmp_d);
        V2 prev = e.a;
        for (int x = 0; x <= ts.n; x++) {
            double t = x < ts.n ? ts.t[x] : 1.0;
            V2 cur = x < ts.n ? (V2){e.a.x + t * (e.b.x - e.a.x), e.a.y + t * (e.b.y - e.a.y)} : e.b;
            if (!near(prev, cur)) sl_push(&all, prev, cur, e.owner);
            prev = cur;
        }
        free(ts.t);
    }

    // keep the pieces that lie on the union boundary: not interior to, or on a
    // coincident edge of, any other owner
    SegList keep = {0};
    int *par = calloc(n > 0 ? n : 1, sizeof(int)), *onb = calloc(n > 0 ? n : 1, sizeof(int));
    int *pstamp = calloc(n > 0 ? n : 1, sizeof(int)), qstamp = 0;
    int *touched = malloc((size_t)(n > 0 ? n : 1) * sizeof(int));
    for (int s = 0; s < all.n; s++) {
        Seg S = all.s[s];
        V2 m = {(S.a.x + S.b.x) / 2, (S.a.y + S.b.y) / 2}; // test point: the midpoint
        int drop = 0;
        double lenL = m.x - G.x0, lenR = GX1 - m.x, lenD = m.y - G.y0, lenU = GY1 - m.y;
        int dir = 0;                                        // shortest escape ray: 0 L, 1 R, 2 D, 3 U
        double best = lenL;
        if (lenR < best) { best = lenR; dir = 1; }
        if (lenD < best) { best = lenD; dir = 2; }
        if (lenU < best) { best = lenU; dir = 3; }
        if (dir == 0) grid_query(&G, G.x0, m.y, m.x, m.y);
        else if (dir == 1) grid_query(&G, m.x, m.y, GX1, m.y);
        else if (dir == 2) grid_query(&G, m.x, G.y0, m.x, m.y);
        else grid_query(&G, m.x, m.y, m.x, GY1);
        for (int c = 0; c < G.nout && !drop; c++) {
            Edge f = E[G.out[c]];
            if (f.owner == S.owner) continue;
            double len = sqrt((f.b.x - f.a.x) * (f.b.x - f.a.x) + (f.b.y - f.a.y) * (f.b.y - f.a.y));
            double cr = (f.b.x - f.a.x) * (m.y - f.a.y) - (f.b.y - f.a.y) * (m.x - f.a.x);
            if (fabs(cr) > EPS * len) continue;             // midpoint not on f's line
            if (m.x < fmin(f.a.x, f.b.x) - EPS || m.x > fmax(f.a.x, f.b.x) + EPS ||
                m.y < fmin(f.a.y, f.b.y) - EPS || m.y > fmax(f.a.y, f.b.y) + EPS) continue;
            double dot = (S.b.x - S.a.x) * (f.b.x - f.a.x) + (S.b.y - S.a.y) * (f.b.y - f.a.y);
            if (dot < 0) drop = 1;                          // opposite direction: interior wall
            else if (f.owner < S.owner) drop = 1;          // same direction: lower owner wins
        }
        if (drop) continue;
        // parity along the escape ray: interior pieces drop
        qstamp++;
        int inside = 0, nt = 0;
        for (int c = 0; c < G.nout; c++) {
            Edge f = E[G.out[c]];
            int o = f.owner;
            if (o == S.owner) continue;
            if (pstamp[o] != qstamp) { pstamp[o] = qstamp; par[o] = 0; onb[o] = 0; touched[nt++] = o; }
            double cr = (f.b.x - f.a.x) * (m.y - f.a.y) - (f.b.y - f.a.y) * (m.x - f.a.x);
            double len = sqrt((f.b.x - f.a.x) * (f.b.x - f.a.x) + (f.b.y - f.a.y) * (f.b.y - f.a.y));
            if (fabs(cr) <= EPS * len && m.x >= fmin(f.a.x, f.b.x) - EPS && m.x <= fmax(f.a.x, f.b.x) + EPS &&
                m.y >= fmin(f.a.y, f.b.y) - EPS && m.y <= fmax(f.a.y, f.b.y) + EPS) { onb[o] = 1; continue; }
            if (dir < 2) {
                if ((f.a.y > m.y) != (f.b.y > m.y)) {       // horizontal ray: count x crossings
                    double x = f.a.x + (m.y - f.a.y) * (f.b.x - f.a.x) / (f.b.y - f.a.y);
                    if (dir == 0 ? (x < m.x) : (m.x < x)) par[o] = !par[o];
                }
            } else if ((f.a.x > m.x) != (f.b.x > m.x)) {    // vertical ray: count y crossings
                double y = f.a.y + (m.x - f.a.x) * (f.b.y - f.a.y) / (f.b.x - f.a.x);
                if (dir == 2 ? (y < m.y) : (m.y < y)) par[o] = !par[o];
            }
        }
        for (int t = 0; t < nt && !inside; t++) {
            int o = touched[t];
            if (par[o] && !onb[o]) inside = 1;              // strictly inside another owner
        }
        if (!inside) sl_push(&keep, S.a, S.b, S.owner);
    }
    free(all.s);
    free(par); free(onb); free(pstamp); free(touched);
    grid_free(&G);
    free(E);

    // chain the surviving edges back into rings
    V2 *ka = malloc((size_t)(keep.n > 0 ? keep.n : 1) * sizeof(V2));
    V2 *kb = malloc((size_t)(keep.n > 0 ? keep.n : 1) * sizeof(V2));
    for (int s = 0; s < keep.n; s++) { ka[s] = keep.s[s].a; kb[s] = keep.s[s].b; }
    chain_rings(ka, kb, keep.n, out);
    free(ka); free(kb);
    free(keep.s);
    return 1;
}

// frees every polygon in the set
void polyset_free(PolySet *s) {
    for (int i = 0; i < s->n; i++) free(s->r[i].p);
    free(s->r);
    s->r = NULL;
    s->n = s->cap = 0;
}
