// source/poly/chain.c
// Segment-to-ring chaining for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "chain.h"

#define QS 1e6             // quantization scale for the vertex hash
#define EPS_C 1e-6         // vertex coincidence tolerance

// one open-addressed hash entry: a start vertex pointing at a segment
typedef struct { long long kx, ky; int next; int seg; } Ent;

// quantizes a coordinate onto the vertex grid
static long long qk(double v) { return (long long)floor(v * QS + 0.5); }
// mixes two quantized coordinates into a hash slot
static unsigned hsh(long long x, long long y, unsigned mask) {
    unsigned long long h = (unsigned long long)x * 0x9E3779B97F4A7C15ULL ^ (unsigned long long)y * 0xC2B2AE3D27D4EB4FULL;
    return (unsigned)(h >> 32) & mask;
}

// open-addressed vertex table: head chains entries per bucket
typedef struct { int *head; unsigned mask; Ent *e; int ne; } Table;

// adds one (vertex, segment) pair to the table
static void tab_add(Table *T, long long x, long long y, int seg) {
    unsigned h = hsh(x, y, T->mask);
    T->e[T->ne] = (Ent){x, y, T->head[h], seg};
    T->head[h] = T->ne++;
}

// chains directed segments into closed counter-clockwise rings
void chain_rings(const V2 *a, const V2 *b, int n, PolySet *out) {
    if (n == 0) return;
    unsigned sz = 16;
    while (sz < (unsigned)(2 * n)) sz <<= 1;
    Table T = {calloc(sz, sizeof(int)), sz - 1, malloc((size_t)n * sizeof(Ent)), 0};
    for (unsigned i = 0; i < sz; i++) T.head[i] = -1;
    for (int i = 0; i < n; i++) tab_add(&T, qk(a[i].x), qk(a[i].y), i);
    char *used = calloc(n, 1);

    for (int s = 0; s < n; s++) {
        if (used[s]) continue;
        int cap = 64, m = 0, cur = s;
        V2 *ring = malloc(cap * sizeof(V2));
        for (;;) {
            used[cur] = 1;
            if (m == cap) { cap *= 2; ring = realloc(ring, cap * sizeof(V2)); }
            ring[m++] = a[cur];

            // pick the continuation turning least to the left (tightest ccw turn)
            int best = -1;
            double bestturn = 1e300;
            V2 din = {b[cur].x - a[cur].x, b[cur].y - a[cur].y};
            long long cx = qk(b[cur].x), cy = qk(b[cur].y);
            for (long long dx = -1; dx <= 1; dx++)
                for (long long dy = -1; dy <= 1; dy++) {   // probe neighbour buckets too
                    unsigned h = hsh(cx + dx, cy + dy, T.mask);
                    for (int e = T.head[h]; e >= 0; e = T.e[e].next) {
                        if (T.e[e].kx != cx + dx || T.e[e].ky != cy + dy) continue;
                        int t = T.e[e].seg;
                        if (used[t] || fabs(a[t].x - b[cur].x) > EPS_C || fabs(a[t].y - b[cur].y) > EPS_C) continue;
                        V2 dt = {b[t].x - a[t].x, b[t].y - a[t].y};
                        double turn = atan2(din.x * dt.y - din.y * dt.x, din.x * dt.x + din.y * dt.y);
                        if (turn < bestturn) { bestturn = turn; best = t; }
                    }
                }
            if (best < 0) break;                            // no continuation: open run
            cur = best;
        }
        double ar = 0;
        for (int i = 0; i < m; i++) {
            V2 p = ring[i], q = ring[(i + 1) % m];
            ar += p.x * q.y - q.x * p.y;
        }
        if (m >= 3 && fabs(ar) > 1e-6) {                    // closed ring with area: keep it
            if (out->n == out->cap) { out->cap = out->cap ? 2 * out->cap : 16; out->r = realloc(out->r, out->cap * sizeof(Poly)); }
            out->r[out->n].p = ring;
            out->r[out->n].n = m;
            out->n++;
        } else free(ring);                                  // degenerate: discard
    }
    free(used);
    free(T.head);
    free(T.e);
}
