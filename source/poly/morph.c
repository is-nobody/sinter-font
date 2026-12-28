// source/poly/morph.c
// Dilate / erode / open / close on polygon rings for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "morph.h"
#include "simplify.h"

#define DISK_SEG 64          // vertices on a disk approximation
#define BASE_OVERLAP 0.01     // extra overlap so erode pieces connect
#define PI_M 3.14159265358979323846

// stores a ring, reversed to ccw when needed
static void push_ccw(Poly *P, V2 *v, int n) {
    double A = 0;
    for (int i = 0; i < n; i++) { V2 a = v[i], b = v[(i + 1) % n]; A += a.x * b.y - b.x * a.y; }
    P->n = n;
    P->p = malloc(n * sizeof(V2));
    if (A >= 0) memcpy(P->p, v, n * sizeof(V2));
    else for (int i = 0; i < n; i++) P->p[i] = v[n - 1 - i];
}

#define WEDGE_SEG 16         // arc steps per quarter circle for join wedges
#define JOIN_MIN 1e-3        // skip joins flatter than this
// covers every ring with offset rectangles and corner wedges of radius r
static void dilation_pieces(const Poly *X, int nx, double r, double ov, Poly **pieces, int *np) {
    int total = 0;
    for (int k = 0; k < nx; k++) total += X[k].n * 2;
    Poly *P = malloc((size_t)(total > 0 ? total : 1) * sizeof(Poly));
    int m = 0;
    for (int k = 0; k < nx; k++) {
        const Poly *R = &X[k];
        for (int i = 0; i < R->n; i++) {                    // one offset rectangle per edge
            V2 a = R->p[i], b = R->p[(i + 1) % R->n];
            double dx = b.x - a.x, dy = b.y - a.y, L = hypot(dx, dy);
            if (L < 1e-12) continue;
            double nxr = dy / L * r, nyr = -dx / L * r;      // outward normal * r
            double ox = nxr / r * ov, oy = nyr / r * ov;    // overlap extension
            V2 q[4] = {{a.x - ox, a.y - oy}, {b.x - ox, b.y - oy}, {b.x + nxr, b.y + nyr}, {a.x + nxr, a.y + nyr}};
            push_ccw(&P[m++], q, 4);
        }
        for (int i = 0; i < R->n; i++) {                    // one wedge per convex corner
            V2 pprev = R->p[(i + R->n - 1) % R->n], c = R->p[i], pnext = R->p[(i + 1) % R->n];
            double ax = c.x - pprev.x, ay = c.y - pprev.y, la = hypot(ax, ay);
            double bx = pnext.x - c.x, by = pnext.y - c.y, lb = hypot(bx, by);
            if (la < 1e-12 || lb < 1e-12) continue;
            ax /= la; ay /= la; bx /= lb; by /= lb;
            double cross = ax * by - ay * bx;
            if (cross <= 1e-12) continue;                   // reflex or flat: no wedge needed

            double u1x = ay, u1y = -ax, u2x = by, u2y = -bx;
            double a1 = atan2(u1y, u1x), a2 = atan2(u2y, u2x), dlt = a2 - a1;
            while (dlt > PI_M) dlt -= 2 * PI_M;
            while (dlt < -PI_M) dlt += 2 * PI_M;
            if (fabs(dlt) < JOIN_MIN) continue;
            int steps = (int)ceil(fabs(dlt) / (PI_M / 2) * WEDGE_SEG);
            if (steps < 1) steps = 1;
            V2 *w = malloc((size_t)(steps + 2) * sizeof(V2));
            int nw = 0;
            w[nw++] = c;
            for (int s = 0; s <= steps; s++) {
                double ang = a1 + dlt * s / steps;
                w[nw++] = (V2){c.x + r * cos(ang), c.y + r * sin(ang)};
            }
            push_ccw(&P[m++], w, nw);
            free(w);
        }
    }
    *pieces = P;
    *np = m;
}

#define SNAP 0.05            // distance below which vertices merge
#define SIMPLIFY_TOL 0.5     // post-operation ring simplification tolerance

// snaps near-duplicate and near-closing vertices together
static void snap_rings(const Poly *X, int nx, Poly **out) {
    Poly *C = malloc((size_t)(nx > 0 ? nx : 1) * sizeof(Poly));
    for (int k = 0; k < nx; k++) {
        V2 *v = malloc((size_t)X[k].n * sizeof(V2));
        int m = 0;
        for (int i = 0; i < X[k].n; i++) {
            V2 p = X[k].p[i];
            if (m > 0 && hypot(p.x - v[m - 1].x, p.y - v[m - 1].y) < SNAP) continue;
            v[m++] = p;
        }
        while (m > 2 && hypot(v[m - 1].x - v[0].x, v[m - 1].y - v[0].y) < SNAP) m--;
        C[k].p = v;
        C[k].n = m;
    }
    *out = C;
}

// grows every ring outward by r
int region_dilate(const Poly *X0, int nx, double r, PolySet *out) {
    Poly *X;
    snap_rings(X0, nx, &X);
    Poly *pieces; int np;
    dilation_pieces(X, nx, r, 0.0, &pieces, &np);            // rectangles + wedges cover the band
    PolySet S;
    poly_union(pieces, np, &S);                             // band as one set
    for (int i = 0; i < np; i++) free(pieces[i].p);
    free(pieces);
    boolean_op(BOOL_UNION, X, nx, S.r, S.n, out);           // original + band
    polyset_free(&S);
    poly_simplify_set(out, SIMPLIFY_TOL);
    for (int k = 0; k < nx; k++) free(X[k].p);
    free(X);
    return 1;
}

// shrinks every ring inward by r
int region_erode(const Poly *X0, int nx, double r, PolySet *out) {
    Poly *Rev = malloc((size_t)(nx > 0 ? nx : 1) * sizeof(Poly));
    for (int k = 0; k < nx; k++) {                          // reverse every ring: outer band
        Rev[k].n = X0[k].n;
        Rev[k].p = malloc((size_t)X0[k].n * sizeof(V2));
        for (int i = 0; i < X0[k].n; i++) Rev[k].p[i] = X0[k].p[X0[k].n - 1 - i];
    }
    Poly *Xs;
    snap_rings(Rev, nx, &Xs);
    Poly *pieces; int np;
    dilation_pieces(Xs, nx, r, BASE_OVERLAP, &pieces, &np); // band around the reversed rings
    PolySet S;
    poly_union(pieces, np, &S);
    for (int i = 0; i < np; i++) free(pieces[i].p);
    free(pieces);
    boolean_op(BOOL_DIFF, X0, nx, S.r, S.n, out);            // original minus the band
    polyset_free(&S);
    poly_simplify_set(out, SIMPLIFY_TOL);
    for (int k = 0; k < nx; k++) { free(Xs[k].p); free(Rev[k].p); }
    free(Xs);
    free(Rev);
    return 1;
}

// erode then dilate: rounds outer corners, removes spikes
int region_open(const Poly *X, int nx, double r, PolySet *out) {
    PolySet e;
    region_erode(X, nx, r, &e);
    region_dilate(e.r, e.n, r, out);
    polyset_free(&e);
    return 1;
}

// dilate then erode: fills pits and small holes
int region_close(const Poly *X, int nx, double r, PolySet *out) {
    PolySet d;
    region_dilate(X, nx, r, &d);
    region_erode(d.r, d.n, r, out);
    polyset_free(&d);
    return 1;
}

// frees a polygon set (alias of polyset_free)
void rings_free_set(PolySet *s) { polyset_free(s); }
