// source/poly/simplify.c
// Despiking and douglas-peucker for rings of the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "simplify.h"

#define FOLD_SIN 1e-3        // near-fold detection: |sin(angle)| below this
#define SLIVER_WIDTH 0.1     // rings with area/width below this are slivers

// iterative douglas-peucker over a closed point run, marking keepers
static void dp_ring(const V2 *p, int n, double tol, char *keep) {
    int *st = malloc((size_t)(2 * n + 4) * sizeof(int));     // explicit stack of (i, j) pairs
    int sp = 0;
    keep[0] = keep[n - 1] = 1;
    st[sp++] = 0;
    st[sp++] = n - 1;
    while (sp > 0) {
        int j = st[--sp], i = st[--sp];
        double ax = p[i].x, ay = p[i].y, bx = p[j].x, by = p[j].y;
        double dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy;
        double best = -1;
        int k = -1;
        for (int m = i + 1; m < j; m++) {                    // farthest point from the chord
            double d;
            if (L2 <= 0) d = hypot(p[m].x - ax, p[m].y - ay);
            else {
                double t = ((p[m].x - ax) * dx + (p[m].y - ay) * dy) / L2;
                if (t < 0) t = 0;
                if (t > 1) t = 1;
                d = hypot(p[m].x - (ax + t * dx), p[m].y - (ay + t * dy));
            }
            if (d > best) { best = d; k = m; }
        }
        if (k >= 0 && best > tol) {
            keep[k] = 1;
            st[sp++] = i; st[sp++] = k;
            st[sp++] = k; st[sp++] = j;
        }
    }
    free(st);
}

// replaces one ring with its douglas-peucker simplification
static void simplify_poly(Poly *P, double tol) {
    int n = P->n;
    if (n < 4) return;
    V2 *ext = malloc((size_t)(n + 1) * sizeof(V2));
    memcpy(ext, P->p, (size_t)n * sizeof(V2));
    ext[n] = ext[0];                                        // close the ring
    char *keep = calloc((size_t)(n + 1), 1);
    dp_ring(ext, n + 1, tol, keep);
    V2 *out = malloc((size_t)n * sizeof(V2));
    int m = 0;
    for (int i = 0; i < n; i++)
        if (keep[i]) out[m++] = ext[i];
    free(ext);
    free(keep);
    if (m < 3) {                                            // collapsed to nothing: drop the ring
        free(out);
        free(P->p);
        P->p = NULL;
        P->n = 0;
        return;
    }
    free(P->p);
    P->p = out;
    P->n = m;
}

// removes spike vertices: a fold-back where the path doubles on itself
static void despike(Poly *P) {
    int changed = 1;
    while (changed && P->n >= 4) {
        changed = 0;
        int n = P->n, m = 0;
        V2 *out = malloc((size_t)n * sizeof(V2));
        for (int i = 0; i < n; i++) {
            V2 a = P->p[(i + n - 1) % n], b = P->p[i], c = P->p[(i + 1) % n];
            double ux = b.x - a.x, uy = b.y - a.y, vx = c.x - b.x, vy = c.y - b.y;
            double l1 = hypot(ux, uy), l2 = hypot(vx, vy);
            if (l1 > 0 && l2 > 0 && ux * vx + uy * vy < 0 && fabs(ux * vy - uy * vx) <= FOLD_SIN * l1 * l2) {
                changed = 1;                                // near-reversal: drop vertex b
                continue;
            }
            out[m++] = b;
        }
        if (changed && m >= 3) {
            free(P->p);
            P->p = out;
            P->n = m;
        } else {
            free(out);
            if (changed) { free(P->p); P->p = NULL; P->n = 0; }   // too few left: drop the ring
            break;
        }
    }
}

// true when a ring's area is too small for its perimeter
static int sliver(const Poly *P) {
    double A = 0, L = 0;
    for (int i = 0; i < P->n; i++) {
        V2 a = P->p[i], b = P->p[(i + 1) % P->n];
        A += a.x * b.y - b.x * a.y;
        L += hypot(b.x - a.x, b.y - a.y);
    }
    return fabs(A) * 0.5 < SLIVER_WIDTH * L;
}

// despikes, simplifies and drops sliver rings in the set
void poly_simplify_set(PolySet *s, double tol) {
    int w = 0;
    for (int r = 0; r < s->n; r++) {
        despike(&s->r[r]);
        if (s->r[r].n < 3) { free(s->r[r].p); continue; }   // degenerate: drop it
        simplify_poly(&s->r[r], tol);
        if (s->r[r].n >= 3 && !sliver(&s->r[r])) s->r[w++] = s->r[r];   // keepers compact left
        else free(s->r[r].p);
    }
    s->n = w;
}
