// source/geometry/outline.c
// Curve fitting of sampled rings for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "outline.h"

#define FIT_TOL 0.8                     // max deviation of a fitted segment from the samples
#define PI_D 3.14159265358979323846
#define PRE_TOL 0.5                      // pre-fit ring simplification tolerance

// growable list of segments
typedef struct { Seg *s; int n, cap; } SegList;

// appends one segment to the list, growing it as needed
static void sl_push(SegList *L, int is_q, P2 c, P2 e) {
    if (L->n == L->cap) {
        L->cap = L->cap ? L->cap * 2 : 32;
        L->s = realloc(L->s, L->cap * sizeof(Seg));
    }
    L->s[L->n].is_q = is_q;
    L->s[L->n].c = c;
    L->s[L->n].e = e;
    L->n++;
}

// distance between two points
static double hyp(P2 a, P2 b) { return hypot(a.x - b.x, a.y - b.y); }

// distance from p to the segment [a, b]
static double dist_seg(P2 p, P2 a, P2 b) {
    double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
    if (l2 < 1e-18) return hyp(p, a);
    double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / l2;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy));
}

// point on the quadratic (p0, c, p2) at parameter t
static P2 qpoint(P2 p0, P2 c, P2 p2, double t) {
    double u = 1 - t;
    return (P2){u * u * p0.x + 2 * u * t * c.x + t * t * p2.x,
                u * u * p0.y + 2 * u * t * c.y + t * t * p2.y};
}

// distance from pt to the quadratic (p0, c, p2); coarse scan then local refinement
static double dist_quad(P2 pt, P2 p0, P2 c, P2 p2) {
    double best = 1e18, bt = 0;
    for (int i = 0; i <= 16; i++) {                        // coarse: 17 samples along the curve
        double t = i / 16.0;
        P2 q = qpoint(p0, c, p2, t);
        double d = (q.x - pt.x) * (q.x - pt.x) + (q.y - pt.y) * (q.y - pt.y);
        if (d < best) { best = d; bt = t; }
    }
    double step = 1.0 / 16;
    for (int it = 0; it < 3; it++) {                       // refine: shrink the window each pass
        step *= 0.35;
        double cand[2] = {bt - step, bt + step};
        for (int k = 0; k < 2; k++) {
            double t = cand[k];
            if (t < 0 || t > 1) continue;
            P2 q = qpoint(p0, c, p2, t);
            double d = (q.x - pt.x) * (q.x - pt.x) + (q.y - pt.y) * (q.y - pt.y);
            if (d < best) { best = d; bt = t; }
        }
    }
    return sqrt(best);
}

// drops consecutive and closing duplicates closer than eps; returns the new count
static int dedupe(const P2 *in, int n, double eps, P2 *out) {
    int m = 0;
    for (int i = 0; i < n; i++)
        if (m == 0 || hyp(in[i], out[m - 1]) > eps) out[m++] = in[i];
    if (m > 2 && hyp(out[0], out[m - 1]) <= eps) m--;
    return m;
}

// marks the interior point farthest from the [lo, hi] chord, if it strays past tol
static void rdp_mark(const P2 *p, int lo, int hi, double tol, char *keep) {
    if (hi - lo < 2) return;
    double worst = 0;
    int wi = lo;
    for (int k = lo + 1; k < hi; k++) {
        double d = dist_seg(p[k], p[lo], p[hi]);
        if (d > worst) { worst = d; wi = k; }
    }
    if (worst <= tol) return;
    keep[wi] = 1;
    rdp_mark(p, lo, wi, tol, keep);                        // recurse on both halves
    rdp_mark(p, wi, hi, tol, keep);
}

// douglas-peucker simplification of an open run of points
static int rdp(const P2 *in, int n, double tol, P2 *out) {
    if (n < 3) {
        memcpy(out, in, n * sizeof(P2));
        return n;
    }
    char *keep = calloc(n, 1);
    keep[0] = keep[n - 1] = 1;
    rdp_mark(in, 0, n - 1, tol, keep);
    int m = 0;
    for (int i = 0; i < n; i++) if (keep[i]) out[m++] = in[i];
    free(keep);
    return m;
}

// reduces a ring's point count while staying within tol of the original shape
void simplify_ring(Ring *r, double tol) {
    int n = r->n;
    if (n < 4) return;
    P2 *ext = malloc((n + 1) * sizeof(P2));
    memcpy(ext, r->p, n * sizeof(P2));
    ext[n] = ext[0];                                       // close the ring for the pass below
    P2 *out = malloc((n + 1) * sizeof(P2));
    int m = rdp(ext, n + 1, tol, out);
    if (m >= 2 && hyp(out[0], out[m - 1]) <= 1e-9) m--;     // drop the duplicated closing point
    free(r->p);
    free(ext);
    r->p = out;
    r->n = m;
}

// horizontal entry and exit of all rings at height y, or nothing in *any
static void row_hits(const Ring *rs, int nr, double y, double *xl, double *xr, int *any) {
    *any = 0;
    for (int r = 0; r < nr; r++) {
        const P2 *p = rs[r].p;
        int n = rs[r].n;
        for (int k = 0; k < n; k++) {
            P2 a = p[k], b = p[(k + 1) % n];
            if ((a.y <= y && y < b.y) || (b.y <= y && y < a.y)) {
                double x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
                if (!*any) { *xl = *xr = x; *any = 1; }
                if (x < *xl) *xl = x;
                if (x > *xr) *xr = x;
            }
        }
    }
}

// samples side bearings over the letter body and averages them toward the target A
static void auto_sb(const Ring *rs, int nr, double minx, double maxx, double y0, double y1,
                    double A, double *lsb, double *rsb) {
    const double cap = 110, w = 0.5;                       // per-row bearing cap, average weight
    double sL = 0, sR = 0;
    for (int k = 0; k <= 30; k++) {
        double y = y0 + (y1 - y0) * k / 30.0, xl, xr;
        int any;
        row_hits(rs, nr, y, &xl, &xr, &any);
        double L = cap, R = cap;
        if (any) {
            L = fmin(cap, xl - minx);
            R = fmin(cap, maxx - xr);
        }
        sL += L;
        sR += R;
    }
    *lsb = A - w * (sL / 31);
    *rsb = A - w * (sR / 31);
}

// shifts a letter's rings so its advance suits the codepoint class; returns the advance
double place_glyph(Rings *rs, int cp, double *shift) {
    double minx = 1e30, maxx = -1e30;
    for (int r = 0; r < rs->n; r++)
        for (int k = 0; k < rs->r[r].n; k++) {
            if (rs->r[r].p[k].x < minx) minx = rs->r[r].p[k].x;
            if (rs->r[r].p[k].x > maxx) maxx = rs->r[r].p[k].x;
        }
    if (rs->n == 0) { *shift = 0; return 600; }            // no ink: fixed advance, no shift
    double adv, dx;
    if (cp >= '0' && cp <= '9') {
        adv = 600;                                         // digits share a tabular advance
        dx = (adv - (maxx - minx)) / 2 - minx;
    } else {
        double lsb, rsb;

        int lower = (cp >= 'a' && cp <= 'z') || cp == 0x0131 || cp == 0x0142 ||
                    cp == 0x0153 || cp == 0x0111 || cp == 0x0237 || cp == 0x00DF ||
                    cp == 0x00AA || cp == 0x00BA ||
                    (cp >= 0x0430 && cp <= 0x044F) || cp == 0x0451 || cp == 0x0454 ||
                    cp == 0x0456 || cp == 0x0457 || cp == 0x0491;
        int upper = (cp >= 'A' && cp <= 'Z') || cp == 0x0141 || cp == 0x0152 || cp == 0x0110 ||
                    (cp >= 0x0410 && cp <= 0x042F) || cp == 0x0401 || cp == 0x0404 ||
                    cp == 0x0406 || cp == 0x0407 || cp == 0x0490;
        int alpha = upper || lower || cp == 0x00AA || cp == 0x00BA || cp == 0x02BC;
        if (lower) {
            auto_sb(rs->r, rs->n, minx, maxx, 20, 500, 68, &lsb, &rsb);  // x-height band
            if (cp == 'j') {
                double v = 28 - (157 - minx);              // j: keep the tail's left bearing sane
                lsb = v > 12 ? v : 12;
            }
        } else if (upper) {
            auto_sb(rs->r, rs->n, minx, maxx, 20, 680, 72, &lsb, &rsb);  // cap-height band
        } else {
            lsb = rsb = 50;                                // punctuation: fixed bearings
            if (cp < 128 && strchr("([{<", cp)) { lsb = 55; rsb = 35; }
            else if (cp < 128 && strchr(")]}>", cp)) { lsb = 35; rsb = 55; }
        }
        if (alpha) {
            if (lsb < 38) lsb = 38;                        // letters never sit tighter than this
            if (rsb < 38) rsb = 38;
        }
        adv = lsb + (maxx - minx) + rsb;
        dx = lsb - minx;
    }
    for (int r = 0; r < rs->n; r++)
        for (int k = 0; k < rs->r[r].n; k++) rs->r[r].p[k].x += dx;
    *shift = dx;
    return adv;
}

// index of the point farthest from the closing chord
static void chord_far(const P2 *p, int n, double *worst, int *wi) {
    *worst = 0;
    *wi = 0;
    for (int i = 0; i < n; i++) {
        double d = dist_seg(p[i], p[0], p[n - 1]);
        if (d > *worst) { *worst = d; *wi = i; }
    }
}

// worst deviation between the run and the quadratic (p0, c, p2)
static void quad_far(const P2 *p, int n, P2 p0, P2 c, P2 p2, double *worst, int *wi) {
    *worst = 0;
    *wi = 1;
    for (int i = 0; i < n; i++) {
        double d = dist_quad(p[i], p0, c, p2);
        if (d > *worst) { *worst = d; *wi = i; }
    }
    for (int i = 1; i < 8; i++) {                          // probe the curve side too
        P2 q = qpoint(p0, c, p2, i / 8.0);
        double d = 1e18;
        for (int j = 0; j + 1 < n; j++) {
            double dd = dist_seg(q, p[j], p[j + 1]);
            if (dd < d) d = dd;
        }
        if (d > *worst) {
            *worst = d;
            int half = n / 2;
            *wi = *wi > half ? *wi : half;
        }
    }
}

// intersection of ray (p0, t0) with ray (p2, t2); both parameters must be positive
static int ray_isect(P2 p0, P2 t0, P2 p2, P2 t2, P2 *C, double *a, double *b) {
    double det = t0.x * t2.y - t0.y * t2.x;
    if (fabs(det) < 1e-9) return 0;                        // parallel rays never meet
    double rx = p2.x - p0.x, ry = p2.y - p0.y;
    *a = (rx * t2.y - ry * t2.x) / det;
    *b = (t0.x * ry - t0.y * rx) / det;
    if (*a <= 1e-4 || *b <= 1e-4) return 0;                 // meeting behind a start point
    C->x = p0.x + *a * t0.x;
    C->y = p0.y + *a * t0.y;
    return 1;
}

// appends a straight segment ending at e
static void seg_L(SegList *L, P2 e) { sl_push(L, 0, e, e); }

// fallback: rdp-simplify the run and emit straight segments
static void lines_of(const P2 *p, int n, double tol, SegList *out) {
    P2 *tmp = malloc(n * sizeof(P2));
    int m = rdp(p, n, tol, tmp);
    for (int i = 1; i < m; i++) seg_L(out, tmp[i]);
    free(tmp);
}

// fits an open run to lines and quadratics, splitting where the error stays too high
static void fit_open(const P2 *p, const P2 *t, int n, double tol, int depth, SegList *out) {
    if (n < 2) return;
    if (n == 2) { seg_L(out, p[1]); return; }
    double cd;
    int ci;
    chord_far(p, n, &cd, &ci);
    if (cd <= tol) { seg_L(out, p[n - 1]); return; }       // flat enough: one straight step
    if (depth > 12 || n < 4) { lines_of(p, n, tol, out); return; }  // too deep or too short: lines only
    P2 C;
    double a, b;
    int split = -1;
    if (ray_isect(p[0], t[0], p[n - 1], t[n - 1], &C, &a, &b)) {
        double chord = hyp(p[n - 1], p[0]);
        if (chord < 1e-12) chord = 1.0;
        if (a < chord * 6 && b < chord * 6) {              // intersection near the run: try one quad
            double err;
            int ei;
            quad_far(p, n, p[0], C, p[n - 1], &err, &ei);
            if (err <= tol) { sl_push(out, 1, C, p[n - 1]); return; }
            split = ei;
        }
    }
    if (split < 0 || split < 2 || split > n - 3) {
        split = ci;
        if (split < 2 || split > n - 3) split = n / 2;
    }
    if (split < 1 || split > n - 2) { lines_of(p, n, tol, out); return; }
    fit_open(p, t, split + 1, tol, depth + 1, out);        // recurse on both halves
    fit_open(p + split, t + split, n - split, tol, depth + 1, out);
}

// tangent at each ring point, measured over an arc-length window
static void tangents_closed(const P2 *p, int n, double win, P2 *ts) {
    double *seg = malloc(n * sizeof(double));
    for (int i = 0; i < n; i++) seg[i] = hyp(p[(i + 1) % n], p[i]);
    for (int i = 0; i < n; i++) {
        double dist = 0;
        int j = i;
        while (dist < win) {                               // walk backwards over the ring
            j = (j - 1 + n) % n;
            dist += seg[j];
            if (j == i) break;
        }
        dist = 0;
        int k = i;
        while (dist < win) {                               // ...and forwards
            dist += seg[k];
            k = (k + 1) % n;
            if (k == i) break;
        }
        double tx = p[k].x - p[j].x, ty = p[k].y - p[j].y, tl = hypot(tx, ty);
        if (tl > 1e-12) { ts[i].x = tx / tl; ts[i].y = ty / tl; }
        else {
            double ux = p[(i + 1) % n].x - p[i].x, uy = p[(i + 1) % n].y - p[i].y, ul = hypot(ux, uy);
            if (ul > 1e-12) { ts[i].x = ux / ul; ts[i].y = uy / ul; }
            else { ts[i].x = 0; ts[i].y = 0; }
        }
    }
    free(seg);
}

// angle between two unit vectors, clamped for acos
static double ang_between(P2 a, P2 b) {
    double d = a.x * b.x + a.y * b.y;
    if (d > 1) d = 1;
    if (d < -1) d = -1;
    return acos(d);
}

// drops straight segments whose removal keeps the path within tol
static void merge_lines(P2 start, SegList *L, double tol) {
    for (int guard = 0; guard < 16 && L->n >= 4; guard++) {
        SegList NL = {0};
        int dropped = 0;
        for (int i = 0; i < L->n;) {
            if (i + 1 < L->n && !L->s[i].is_q && !L->s[i + 1].is_q) {
                P2 prev = i == 0 ? start : L->s[i - 1].e;
                if (dist_seg(L->s[i].e, prev, L->s[i + 1].e) <= tol) {
                    dropped = 1;
                    i++;
                    continue;
                }
            }
            sl_push(&NL, L->s[i].is_q, L->s[i].c, L->s[i].e);
            i++;
        }
        free(L->s);
        *L = NL;
        if (!dropped) break;
    }
}

// fits a closed ring: dedupe, rotate to the leftmost start, split at corners, fit each span
static int fit_closed(const P2 *in, int n0, P2 *start, SegList *out) {
    P2 *pts = malloc((n0 + 1) * sizeof(P2));
    int n = dedupe(in, n0, 0.12, pts);
    if (n < 3) { free(pts); return 0; }
    int i0 = 0;
    for (int i = 1; i < n; i++)                            // start at the leftmost point
        if (pts[i].x < pts[i0].x || (pts[i].x == pts[i0].x && pts[i].y < pts[i0].y)) i0 = i;
    P2 *rot = malloc((n + 1) * sizeof(P2));
    for (int i = 0; i < n; i++) rot[i] = pts[(i + i0) % n];
    rot[n] = rot[0];
    P2 *simp = malloc((n + 2) * sizeof(P2));
    int ns = rdp(rot, n + 1, PRE_TOL, simp);
    if (ns >= 2 && hyp(simp[0], simp[ns - 1]) <= 0.05) ns--;
    P2 *p2 = malloc((ns + 1) * sizeof(P2));
    int m = dedupe(simp, ns, 0.05, p2);
    free(pts); free(rot); free(simp);
    if (m < 3) { free(p2); return 0; }
    *start = p2[0];
    if (m <= 5) {                                          // tiny ring: straight sides suffice
        for (int i = 1; i < m; i++) seg_L(out, p2[i]);
        seg_L(out, p2[0]);
        free(p2);
        return 1;
    }
    P2 *t = malloc(m * sizeof(P2));
    tangents_closed(p2, m, 5.0, t);
    int *splits = malloc((m + 1) * sizeof(int));
    int ns_ = 1;
    splits[0] = 0;
    double acc = 0;
    for (int i = 1; i < m; i++) {                          // split where turning accumulates
        double ang = 0;
        if (hypot(t[i - 1].x, t[i - 1].y) > 0 && hypot(t[i].x, t[i].y) > 0)
            ang = ang_between(t[i - 1], t[i]);
        acc += ang;
        if (ang > 50 * PI_D / 180 || acc >= 75 * PI_D / 180) {
            if (i - splits[ns_ - 1] >= 2) { splits[ns_++] = i; acc = 0; }
        }
    }
    if (m - splits[ns_ - 1] < 2 && ns_ > 1) ns_--;          // last span too short: fold it back
    if (ns_ < 2) { splits[0] = 0; splits[1] = m / 2; ns_ = 2; }   // no corners found: halve the ring
    SegList tmp = {0};
    P2 *span = malloc((m + 2) * sizeof(P2));
    P2 *stan = malloc((m + 2) * sizeof(P2));
    for (int s = 0; s < ns_; s++) {
        int a = splits[s], b = splits[(s + 1) % ns_];
        int len = 0;
        if (b > a) {
            for (int k = a; k <= b; k++) { span[len] = p2[k]; stan[len++] = t[k]; }
        } else {                                           // wrap-around span
            for (int k = a; k < m; k++) { span[len] = p2[k]; stan[len++] = t[k]; }
            for (int k = 0; k <= b; k++) { span[len] = p2[k]; stan[len++] = t[k]; }
        }
        if (len >= 2) fit_open(span, stan, len, FIT_TOL, 0, &tmp);
    }
    free(span); free(stan); free(splits); free(t);
    if (tmp.n == 0) { free(tmp.s); free(p2); return 0; }
    merge_lines(*start, &tmp, FIT_TOL);
    *out = tmp;
    free(p2);
    return 1;
}

// signed area of a ring
static double shoelace(const P2 *p, int n) {
    double a = 0;
    for (int i = 0; i < n; i++) {
        P2 u = p[i], v = p[(i + 1) % n];
        a += u.x * v.y - v.x * u.y;
    }
    return a / 2;
}

// flattens the segment list back into a point run starting at start
static int flatten(P2 start, const SegList *L, P2 *out) {
    int m = 0;
    out[m++] = start;
    P2 cur = start;
    for (int i = 0; i < L->n; i++) {
        if (!L->s[i].is_q) {
            out[m++] = L->s[i].e;
        } else {
            for (int k = 1; k <= 6; k++) out[m++] = qpoint(cur, L->s[i].c, L->s[i].e, k / 6.0);
        }
        cur = L->s[i].e;
    }
    return m;
}

// frees the segment storage of a contour
void contour_free(Contour *c) {
    free(c->seg);
    c->seg = NULL;
    c->nseg = 0;
}

// fits a sampled ring into line and quadratic segments; returns 0 on failure
int fit_ring(const P2 *src, int n, Contour *out) {
    P2 start;
    SegList L = {0};
    int ok = fit_closed(src, n, &start, &L);
    if (ok) {
        // area check: reject fits that changed the covered area by more than 3.5%
        P2 *flat = malloc((n * 8 + 16) * sizeof(P2));
        int fm = flatten(start, &L, flat);
        double a0 = fabs(shoelace(src, n)), a1 = fabs(shoelace(flat, fm));
        free(flat);
        if (a0 > 20 && fabs(a1 - a0) / a0 > 0.035) ok = 0;
    }
    if (!ok) {
        // fallback: plain rdp lines over the deduped ring
        free(L.s);
        L = (SegList){0};
        P2 *pts = malloc((n + 1) * sizeof(P2)), *ext = malloc((n + 2) * sizeof(P2));
        int m = dedupe(src, n, 0.12, pts);
        memcpy(ext, pts, m * sizeof(P2));
        ext[m] = pts[0];
        P2 *simp = malloc((m + 2) * sizeof(P2));
        int ns = rdp(ext, m + 1, FIT_TOL, simp);
        if (ns >= 2 && hyp(simp[0], simp[ns - 1]) <= 1e-9) ns--;
        free(pts);
        free(ext);
        if (ns < 3) { free(simp); return 0; }
        start = simp[0];
        for (int i = 1; i < ns; i++) seg_L(&L, simp[i]);
        seg_L(&L, simp[0]);
        free(simp);
    }
    out->start = start;
    out->nseg = L.n;
    out->seg = L.s;
    return 1;
}
