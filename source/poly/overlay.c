// source/poly/overlay.c
// Boolean overlay of two polygon sets for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "overlay.h"
#include "chain.h"
#include "grid.h"

#define EPS 1e-9

// one directed edge, tagged with its input set
typedef struct { V2 a, b; int owner; } Seg;
// growable list of edges
typedef struct { Seg *s; int n, cap; } SegList;

// appends one edge to the list
static void sl_push(SegList *L, V2 a, V2 b, int owner) {
    if (L->n == L->cap) { L->cap = L->cap ? 2 * L->cap : 512; L->s = realloc(L->s, L->cap * sizeof(Seg)); }
    L->s[L->n].a = a; L->s[L->n].b = b; L->s[L->n].owner = owner; L->n++;
}

// qsort comparator for doubles
static int cmp_double_o(const void *p, const void *q) {
    double a = *(const double *)p, b = *(const double *)q;
    return a < b ? -1 : a > b;
}

// true when the points coincide within eps
static int near(V2 p, V2 q) { return fabs(p.x - q.x) < EPS && fabs(p.y - q.y) < EPS; }

// growable list of edge parameters (crossing positions)
typedef struct { double *t; int n, cap; } TBuf;
// appends one parameter to the buffer
static void tb_push(TBuf *b, double t) {
    if (b->n == b->cap) { b->cap = b->cap ? 2 * b->cap : 64; b->t = realloc(b->t, b->cap * sizeof(double)); }
    b->t[b->n++] = t;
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

// overlays two polygon sets: union keeps A outside B, difference keeps A minus B
int boolean_op(BoolOp op, const Poly *A, int na, const Poly *B, int nb, PolySet *out) {
    out->r = NULL; out->n = out->cap = 0;
    int total = 0;
    for (int r = 0; r < na; r++) total += A[r].n;
    for (int r = 0; r < nb; r++) total += B[r].n;
    Edge *E = malloc((size_t)(total > 0 ? total : 1) * sizeof(Edge));
    int ne = 0;
    for (int r = 0; r < na; r++)
        for (int k = 0; k < A[r].n; k++) { E[ne].a = A[r].p[k]; E[ne].b = A[r].p[(k + 1) % A[r].n]; E[ne].owner = 0; ne++; }
    for (int r = 0; r < nb; r++)
        for (int k = 0; k < B[r].n; k++) { E[ne].a = B[r].p[k]; E[ne].b = B[r].p[(k + 1) % B[r].n]; E[ne].owner = 1; ne++; }

    Grid G;
    grid_build(&G, E, ne);
    double GX1 = G.x0 + G.cw * G.nx;                       // far edge of the grid

    // split every edge at its crossings; the crossing tests skip an edge against itself
    SegList all = {0};
    for (int q = 0; q < ne; q++) {
        Edge e = E[q];
        TBuf ts = {0};
        double ex0 = fmin(e.a.x, e.b.x), ex1 = fmax(e.a.x, e.b.x);
        grid_query(&G, ex0, fmin(e.a.y, e.b.y), ex1, fmax(e.a.y, e.b.y));
        for (int c = 0; c < G.nout; c++) {
            int f = G.out[c];
            if (f == q) continue;
            crossings(e.a, e.b, E[f].a, E[f].b, &ts);
        }
        qsort(ts.t, ts.n, sizeof(double), cmp_double_o);
        V2 prev = e.a;
        for (int x = 0; x <= ts.n; x++) {
            double t = x < ts.n ? ts.t[x] : 1.0;
            V2 cur = x < ts.n ? (V2){e.a.x + t * (e.b.x - e.a.x), e.a.y + t * (e.b.y - e.a.y)} : e.b;
            if (!near(prev, cur)) sl_push(&all, prev, cur, e.owner);
            prev = cur;
        }
        free(ts.t);
    }

    // keep the pieces on the output boundary: on coincident walls by direction,
    // elsewhere by inside/on status against the other set
    SegList keep = {0};
    for (int s = 0; s < all.n; s++) {
        Seg S = all.s[s];
        V2 m = {(S.a.x + S.b.x) / 2, (S.a.y + S.b.y) / 2};  // test point: the midpoint
        int other = 1 - S.owner;

        int co = 0;                                         // coincident wall direction, if any
        grid_query(&G, m.x - 1e-7, m.y - 1e-7, m.x + 1e-7, m.y + 1e-7);
        for (int c = 0; c < G.nout && !co; c++) {
            Edge f = E[G.out[c]];
            if (f.owner != other) continue;
            double len = sqrt((f.b.x - f.a.x) * (f.b.x - f.a.x) + (f.b.y - f.a.y) * (f.b.y - f.a.y));
            double cr = (f.b.x - f.a.x) * (m.y - f.a.y) - (f.b.y - f.a.y) * (m.x - f.a.x);
            if (fabs(cr) > EPS * len) continue;             // midpoint not on f's line
            if (m.x < fmin(f.a.x, f.b.x) - EPS || m.x > fmax(f.a.x, f.b.x) + EPS ||
                m.y < fmin(f.a.y, f.b.y) - EPS || m.y > fmax(f.a.y, f.b.y) + EPS) continue;
            double dot = (S.b.x - S.a.x) * (f.b.x - f.a.x) + (S.b.y - S.a.y) * (f.b.y - f.a.y);
            co = dot > 0 ? 1 : -1;                          // same or opposite direction
        }
        if (S.owner == 0) {
            if (co) {
                // on a coincident wall: keep when the directions suit the operation
                int keepit = op == BOOL_UNION ? co > 0 : co < 0;
                if (keepit) sl_push(&keep, S.a, S.b, 0);
                continue;
            }

            int in = 0, onb = 0;
            int goleft = (m.x - G.x0) < (GX1 - m.x);        // cast the shorter horizontal ray
            if (goleft) grid_query(&G, G.x0, m.y, m.x, m.y);
            else grid_query(&G, m.x, m.y, GX1, m.y);
            for (int c = 0; c < G.nout; c++) {
                Edge f = E[G.out[c]];
                if (f.owner != other) continue;
                double cr = (f.b.x - f.a.x) * (m.y - f.a.y) - (f.b.y - f.a.y) * (m.x - f.a.x);
                double len = sqrt((f.b.x - f.a.x) * (f.b.x - f.a.x) + (f.b.y - f.a.y) * (f.b.y - f.a.y));
                if (fabs(cr) <= EPS * len && m.x >= fmin(f.a.x, f.b.x) - EPS && m.x <= fmax(f.a.x, f.b.x) + EPS &&
                    m.y >= fmin(f.a.y, f.b.y) - EPS && m.y <= fmax(f.a.y, f.b.y) + EPS) { onb = 1; break; }
                if ((f.a.y > m.y) != (f.b.y > m.y)) {       // crossing test against the ray
                    double x = f.a.x + (m.y - f.a.y) * (f.b.x - f.a.x) / (f.b.y - f.a.y);
                    if (goleft ? (x < m.x) : (m.x < x)) in = !in;
                }
            }
            if (!onb && !in) sl_push(&keep, S.a, S.b, 0);    // A outside B: always kept
        } else {
            if (co) continue;                               // B on a coincident wall: dropped
            int in = 0, onb = 0;
            int goleft = (m.x - G.x0) < (GX1 - m.x);        // cast the shorter horizontal ray
            if (goleft) grid_query(&G, G.x0, m.y, m.x, m.y);
            else grid_query(&G, m.x, m.y, GX1, m.y);
            for (int c = 0; c < G.nout; c++) {
                Edge f = E[G.out[c]];
                if (f.owner != other) continue;
                double cr = (f.b.x - f.a.x) * (m.y - f.a.y) - (f.b.y - f.a.y) * (m.x - f.a.x);
                double len = sqrt((f.b.x - f.a.x) * (f.b.x - f.a.x) + (f.b.y - f.a.y) * (f.b.y - f.a.y));
                if (fabs(cr) <= EPS * len && m.x >= fmin(f.a.x, f.b.x) - EPS && m.x <= fmax(f.a.x, f.b.x) + EPS &&
                    m.y >= fmin(f.a.y, f.b.y) - EPS && m.y <= fmax(f.a.y, f.b.y) + EPS) { onb = 1; break; }
                if ((f.a.y > m.y) != (f.b.y > m.y)) {       // crossing test against the ray
                    double x = f.a.x + (m.y - f.a.y) * (f.b.x - f.a.x) / (f.b.y - f.a.y);
                    if (goleft ? (x < m.x) : (m.x < x)) in = !in;
                }
            }
            if (onb) continue;
            if (op == BOOL_UNION) { if (!in) sl_push(&keep, S.a, S.b, 1); }   // B outside A
            else { if (in) sl_push(&keep, S.b, S.a, 1); }                       // B inside A, reversed
        }
    }
    free(all.s);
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
