// source/ttf/ttf.c
// TrueType file serialization for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ttf.h"
#include "buf.h"

#define K 4                                             // font units per design unit

// rounds half away from zero into int
static int32_t rnd(double v) { return (int32_t)floor(v + 0.5); }

// one TrueType contour point; on-curve when on == 1
typedef struct { int x, y, on; } TP;

// converts one fitted contour into TrueType points; returns the point count
static int build_contour(const Contour *c, TP **out) {
    int cap = c->nseg * 2 + 4, n = 0;
    TP *pts = malloc(cap * sizeof(TP));
    int sx = rnd(c->start.x * K), sy = rnd(c->start.y * K);
    pts[n++] = (TP){sx, sy, 1};
    int cx = sx, cy = sy;
    for (int i = 0; i < c->nseg; i++) {
        Seg s = c->seg[i];
        int qx = rnd(s.e.x * K), qy = rnd(s.e.y * K);
        if (qx == cx && qy == cy) continue;                  // segment collapsed onto the last point
        if (!s.is_q) {
            pts[n++] = (TP){qx, qy, 1};                      // straight: one on-curve point
        } else {
            int kx = rnd(s.c.x * K), ky = rnd(s.c.y * K);
            if ((kx == cx && ky == cy) || (kx == qx && ky == qy)) {
                pts[n++] = (TP){qx, qy, 1};                  // degenerate control: straight line
            } else {
                pts[n++] = (TP){kx, ky, 0};                  // off-curve control, then end point
                pts[n++] = (TP){qx, qy, 1};
            }
        }
        cx = qx;
        cy = qy;
    }

    if (n > 1 && pts[n - 1].on && pts[n - 1].x == pts[0].x && pts[n - 1].y == pts[0].y) n--;   // drop the closing point
    *out = pts;
    return n;
}

// integer bounds accumulator
typedef struct { int x0, y0, x1, y1; int any; } IBox;

// grows b to include (x, y)
static void ibox_add(IBox *b, int x, int y) {
    if (!b->any) { b->x0 = b->x1 = x; b->y0 = b->y1 = y; b->any = 1; return; }
    if (x < b->x0) b->x0 = x;
    if (x > b->x1) b->x1 = x;
    if (y < b->y0) b->y0 = y;
    if (y > b->y1) b->y1 = y;
}

// encodes one simple glyph: contours, flags and delta-packed coordinates
static void encode_simple(Buf *b, GlyphRec *g, IBox *bb) {
    TP **cpts = NULL;
    int *cn = NULL;
    int ncont = 0, total = 0;
    if (g->ol.n > 0) {
        cpts = malloc(g->ol.n * sizeof(TP *));
        cn = malloc(g->ol.n * sizeof(int));
        for (int i = 0; i < g->ol.n; i++) {
            int n = build_contour(&g->ol.c[i], &cpts[i]);
            if (n < 3) { free(cpts[i]); cpts[i] = NULL; cn[i] = 0; continue; }   // drop degenerate contours
            cn[i] = n;
            total += n;
            ncont++;
        }
    }
    if (ncont == 0) { free(cpts); free(cn); return; }

    // concat the contours; ends[] marks the last point of each
    TP *all = malloc(total * sizeof(TP));
    int *ends = malloc(ncont * sizeof(int));
    int k = 0, ci = 0;
    for (int i = 0; i < g->ol.n; i++) {
        if (!cpts[i]) continue;
        memcpy(all + k, cpts[i], cn[i] * sizeof(TP));
        k += cn[i];
        ends[ci++] = k - 1;
        free(cpts[i]);
    }
    free(cpts);
    free(cn);

    for (int i = 0; i < total; i++) ibox_add(bb, all[i].x, all[i].y);
    u16(b, (unsigned)(int16_t)ncont);
    u16(b, (unsigned)(int16_t)bb->x0); u16(b, (unsigned)(int16_t)bb->y0);
    u16(b, (unsigned)(int16_t)bb->x1); u16(b, (unsigned)(int16_t)bb->y1);
    for (int i = 0; i < ncont; i++) u16(b, ends[i]);
    u16(b, 0);                                               // instruction length: none

    // flags and deltas: 8-bit or 16-bit per axis, chosen per point
    unsigned char *flags = malloc(total);
    Buf xs = {0}, ys = {0};
    int px = 0, py = 0;
    for (int i = 0; i < total; i++) {
        int dx = all[i].x - px, dy = all[i].y - py;
        unsigned char f = all[i].on ? 1 : 0;
        if (dx == 0) f |= 0x10;
        else if (dx >= -255 && dx <= 255) {
            f |= 0x02;
            if (dx > 0) f |= 0x10;
            u8(&xs, abs(dx));
        } else {
            u16(&xs, (unsigned)(uint16_t)(int16_t)dx);
        }
        if (dy == 0) f |= 0x20;
        else if (dy >= -255 && dy <= 255) {
            f |= 0x04;
            if (dy > 0) f |= 0x20;
            u8(&ys, abs(dy));
        } else {
            u16(&ys, (unsigned)(uint16_t)(int16_t)dy);
        }
        flags[i] = f;
        px = all[i].x;
        py = all[i].y;
    }
    for (int i = 0; i < total; i++) u8(b, flags[i]);
    buf_bytes(b, xs.d, xs.n);
    buf_bytes(b, ys.d, ys.n);
    buf_free(&xs);
    buf_free(&ys);
    free(flags);
    free(all);
    free(ends);
}

// encodes one composite glyph: component records with placement
static void encode_composite(Buf *b, GlyphRec *g, const IBox *bboxes_gid, IBox *bb) {
    (void)bboxes_gid;
    u16(b, (unsigned)(int16_t)-1);                           // composite marker

    // accumulate the composite bounds from the component boxes
    for (int i = 0; i < g->ncomp; i++) {
        Comp c = g->comp[i];
        const IBox *cb = &bboxes_gid[c.gid];
        if (!cb->any) continue;
        int dx = rnd(c.dx * K), dy = rnd(c.dy * K);
        ibox_add(bb, rnd(cb->x0 * c.s + dx), rnd(cb->y0 * c.s + dy));
        ibox_add(bb, rnd(cb->x1 * c.s + dx), rnd(cb->y1 * c.s + dy));
    }
    u16(b, (unsigned)(int16_t)bb->x0); u16(b, (unsigned)(int16_t)bb->y0);
    u16(b, (unsigned)(int16_t)bb->x1); u16(b, (unsigned)(int16_t)bb->y1);
    for (int i = 0; i < g->ncomp; i++) {
        Comp c = g->comp[i];
        int scaled = fabs(c.s - 1.0) > 1e-9;
        unsigned flags = 0x0001 | 0x0002 | (i + 1 < g->ncomp ? 0x0020 : 0) | (scaled ? 0x0008 : 0);
        u16(b, flags);                                       // args are words; more components; scaled
        u16(b, c.gid);
        u16(b, (unsigned)(int16_t)rnd(c.dx * K));
        u16(b, (unsigned)(int16_t)rnd(c.dy * K));
        if (scaled) u16(b, (unsigned)(int16_t)rnd(c.s * 16384.0));   // 2.14 fixed-point scale
    }
}

// TrueType checksum: big-endian u32s summed mod 2^32, zero padded
static uint32_t checksum(const unsigned char *p, size_t n) {
    uint32_t s = 0;
    for (size_t i = 0; i < n; i += 4) {
        uint32_t v = 0;
        for (int k = 0; k < 4; k++) v = (v << 8) | (i + k < n ? p[i + k] : 0);
        s += v;
    }
    return s;
}

// one sfnt table directory entry
typedef struct { char tag[4]; Buf data; } Table;

// appends a table to the directory
static void add_table(Table *t, int *n, const char *tag, Buf data) {
    memcpy(t[*n].tag, tag, 4);
    t[*n].data = data;
    (*n)++;
}

// serializes the cmap as a format 4 segmented mapping
static void build_cmap(Buf *cmap, GlyphRec *gl, int ng) {
    int *cps = malloc(ng * sizeof(int)), *gids = malloc(ng * sizeof(int)), n = 0;
    for (int i = 0; i < ng; i++)
        if (gl[i].cp >= 0 && gl[i].cp <= 0xFFFF) { cps[n] = gl[i].cp; gids[n] = i; n++; }

    // insertion sort by codepoint
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && cps[j] < cps[j - 1]; j--) {
            int t = cps[j]; cps[j] = cps[j - 1]; cps[j - 1] = t;
            t = gids[j]; gids[j] = gids[j - 1]; gids[j - 1] = t;
        }
    // merge consecutive codepoints with the same id delta into segments
    int *s0 = malloc((n + 1) * sizeof(int)), *s1 = malloc((n + 1) * sizeof(int)), *sd = malloc((n + 1) * sizeof(int));
    int nseg = 0;
    for (int i = 0; i < n;) {
        int j = i;
        while (j + 1 < n && cps[j + 1] == cps[j] + 1 && gids[j + 1] - cps[j + 1] == gids[i] - cps[i]) j++;
        s0[nseg] = cps[i];
        s1[nseg] = cps[j];
        sd[nseg] = (gids[i] - cps[i]) & 0xFFFF;
        nseg++;
        i = j + 1;
    }
    s0[nseg] = 0xFFFF; s1[nseg] = 0xFFFF; sd[nseg] = 1; nseg++;   // mandatory 0xFFFF sentinel segment
    unsigned segX2 = nseg * 2;
    unsigned sr = 1, es = 0;
    while (sr * 2 <= (unsigned)nseg) { sr *= 2; es++; }     // binary search: 2^es entries per probe
    unsigned length = 16 + 8 * nseg;
    u16(cmap, 0); u16(cmap, 1);                             // version, one encoding record
    u16(cmap, 3); u16(cmap, 1); u32(cmap, 12);               // platform 3, encoding 1, offset 12
    u16(cmap, 4); u16(cmap, length); u16(cmap, 0);           // format 4, language 0
    u16(cmap, segX2); u16(cmap, 2 * sr); u16(cmap, es); u16(cmap, segX2 - 2 * sr);
    for (int i = 0; i < nseg; i++) u16(cmap, s1[i]);
    u16(cmap, 0);
    for (int i = 0; i < nseg; i++) u16(cmap, s0[i]);
    for (int i = 0; i < nseg; i++) u16(cmap, sd[i]);
    for (int i = 0; i < nseg; i++) u16(cmap, 0);
    free(cps); free(gids); free(s0); free(s1); free(sd);
}

// serializes the glyph records into a TrueType file; returns 0 on failure
int write_ttf(const char *path, GlyphRec *gl, int ng, int upm, const Buf *gpos, const Buf *gsub) {
    // glyf + loca + hmtx in one pass, tracking global bounds
    Buf glyf = {0}, loca = {0}, hmtx = {0};
    IBox *bbox = calloc(ng, sizeof(IBox));
    IBox all = {0};
    int advmax = 0, lsbmin = 0, rsbmin = 0, xmaxext = 0, maxpts = 0, maxcont = 0, maxcomp = 0;
    for (int i = 0; i < ng; i++) {
        u32(&loca, (uint32_t)glyf.n);
        int adv = rnd(gl[i].adv * K);
        int lsb = 0, rsb = 0;
        if (gl[i].ncomp > 0) {
            IBox bb = {0};
            encode_composite(&glyf, &gl[i], bbox, &bb);
            bbox[i] = bb;
            if (gl[i].ncomp > maxcomp) maxcomp = gl[i].ncomp;
        } else {
            IBox bb = {0};
            encode_simple(&glyf, &gl[i], &bb);
            bbox[i] = bb;
            if (bb.any) {
                lsb = bb.x0;
                rsb = adv - bb.x1;
                if (gl[i].ol.n > 0) {
                    int np = 0;
                    for (int c = 0; c < gl[i].ol.n; c++) {
                        np += 1;
                        for (int s = 0; s < gl[i].ol.c[c].nseg; s++) np += gl[i].ol.c[c].seg[s].is_q ? 2 : 1;
                    }
                    if (np > maxpts) maxpts = np;
                    if (gl[i].ol.n > maxcont) maxcont = gl[i].ol.n;
                }
            }
        }
        if (bbox[i].any) {
            if (!all.any) all = bbox[i];
            else {
                if (bbox[i].x0 < all.x0) all.x0 = bbox[i].x0;
                if (bbox[i].y0 < all.y0) all.y0 = bbox[i].y0;
                if (bbox[i].x1 > all.x1) all.x1 = bbox[i].x1;
                if (bbox[i].y1 > all.y1) all.y1 = bbox[i].y1;
                all.any = 1;
            }
            if (bbox[i].x1 > xmaxext) xmaxext = bbox[i].x1;
        }
        pad4(&glyf);
        if (adv > advmax) advmax = adv;
        if (i == 0 || lsb < lsbmin) lsbmin = lsb;
        if (i == 0 || rsb < rsbmin) rsbmin = rsb;
        u16(&hmtx, adv);
        u16(&hmtx, (unsigned)(int16_t)lsb);
    }
    u32(&loca, (uint32_t)glyf.n);
    free(bbox);

    Buf cmap = {0};
    build_cmap(&cmap, gl, ng);

    // head: version, magic, units per em, global bounds, loca format 1
    Buf head = {0};
    u32(&head, 0x00010000); u32(&head, 0x00010000); u32(&head, 0);
    u32(&head, 0x5F0F3CF5); u16(&head, 0x000B); u16(&head, (unsigned)upm);
    u32(&head, 0); u32(&head, 0); u32(&head, 0); u32(&head, 0);
    u16(&head, (unsigned)(int16_t)all.x0); u16(&head, (unsigned)(int16_t)all.y0);
    u16(&head, (unsigned)(int16_t)all.x1); u16(&head, (unsigned)(int16_t)all.y1);
    u16(&head, 0); u16(&head, 8); u16(&head, 2); u16(&head, 1); u16(&head, 0);
    const int head_csum_pos = 8;                             // checkSumAdjustment lives at byte 8

    int ymax = all.y1 / K, ymin = all.y0 / K;
    int winasc = 980, windesc = 260;
    if (ymax + 10 > winasc) winasc = ymax + 10;
    if (-ymin + 10 > windesc) windesc = -ymin + 10;

    // hhea: metrics header with the tracked extremes
    Buf hhea = {0};
    u32(&hhea, 0x00010000);
    u16(&hhea, 3720); u16(&hhea, (unsigned)(int16_t)-960); u16(&hhea, 0);
    u16(&hhea, advmax);
    u16(&hhea, (unsigned)(int16_t)lsbmin); u16(&hhea, (unsigned)(int16_t)rsbmin);
    u16(&hhea, (unsigned)(int16_t)xmaxext);
    u16(&hhea, 1); u16(&hhea, 0); u16(&hhea, 0);
    u16(&hhea, 0); u16(&hhea, 0); u16(&hhea, 0); u16(&hhea, 0);
    u16(&hhea, 0); u16(&hhea, ng);

    // maxp: version 0.5 with the tracked maxima
    Buf maxp = {0};
    u32(&maxp, 0x00010000);
    u16(&maxp, ng); u16(&maxp, maxpts); u16(&maxp, maxcont);
    u16(&maxp, 0); u16(&maxp, 0); u16(&maxp, 1); u16(&maxp, 0);
    u16(&maxp, 0); u16(&maxp, 0); u16(&maxp, 0); u16(&maxp, 0);
    u16(&maxp, maxcomp); u16(&maxp, maxcomp ? 1 : 0); u16(&maxp, 0);

    // OS/2: style, weights, vendor, unicode ranges, win metrics
    Buf os2 = {0};
    u16(&os2, 4); u16(&os2, 0); u16(&os2, 400); u16(&os2, 5); u16(&os2, 0);
    for (int i = 0; i < 10; i++) u16(&os2, 0);
    u16(&os2, 0);
    for (int i = 0; i < 10; i++) u8(&os2, 0);
    u32(&os2, 1); u32(&os2, 0); u32(&os2, 0); u32(&os2, 0);
    buf_bytes(&os2, "SINT", 4);
    u16(&os2, 0x0040); u16(&os2, 32); u16(&os2, 126);
    u16(&os2, 3720); u16(&os2, (unsigned)(int16_t)-960); u16(&os2, 0);
    u16(&os2, (unsigned)(winasc * K)); u16(&os2, (unsigned)(windesc * K));
    u32(&os2, 1); u32(&os2, 0);
    u16(&os2, 2080); u16(&os2, 2800);
    u16(&os2, 0); u16(&os2, 32); u16(&os2, 0);

    // post: version 3.0, no glyph names
    Buf post = {0};
    u32(&post, 0x00030000); u32(&post, 0);
    u16(&post, (unsigned)(int16_t)-100); u16(&post, 50);
    u32(&post, 0); u32(&post, 0); u32(&post, 0); u32(&post, 0); u32(&post, 0);

    // gasp: grid-fit everything at all sizes
    Buf gasp = {0};
    u16(&gasp, 1); u16(&gasp, 1); u16(&gasp, 0xFFFF); u16(&gasp, 0x000F);

    // name: seven UTF-16BE records over one string pool
    const char *strs[] = {
        "Original design, generated by sinter-font",
        "Sinter", "Regular", "Sinter-Regular-1.101", "Sinter Regular",
        "Version 1.101", "Sinter-Regular"};
    int nameids[] = {0, 1, 2, 3, 4, 5, 6};
    int nrec = 7;
    Buf name = {0}, strbuf = {0};
    u16(&name, 0); u16(&name, nrec); u16(&name, 6 + 12 * nrec);
    for (int i = 0; i < nrec; i++) {
        size_t sl = strlen(strs[i]);
        size_t off = strbuf.n;
        for (size_t k = 0; k < sl; k++) { u8(&strbuf, 0); u8(&strbuf, (unsigned char)strs[i][k]); }
        u16(&name, 3); u16(&name, 1); u16(&name, 0x0409); u16(&name, nameids[i]);
        u16(&name, (unsigned)(sl * 2)); u16(&name, (unsigned)off);
    }
    buf_bytes(&name, strbuf.d, strbuf.n);
    buf_free(&strbuf);

    // table directory in tag order; layout tables may be absent
    Table tabs[13];
    int nt = 0;
    if (gpos && gpos->n) add_table(tabs, &nt, "GPOS", *gpos);
    if (gsub && gsub->n) add_table(tabs, &nt, "GSUB", *gsub);
    add_table(tabs, &nt, "OS/2", os2);
    add_table(tabs, &nt, "cmap", cmap);
    add_table(tabs, &nt, "gasp", gasp);
    add_table(tabs, &nt, "glyf", glyf);
    add_table(tabs, &nt, "head", head);
    add_table(tabs, &nt, "hhea", hhea);
    add_table(tabs, &nt, "hmtx", hmtx);
    add_table(tabs, &nt, "loca", loca);
    add_table(tabs, &nt, "maxp", maxp);
    add_table(tabs, &nt, "name", name);
    add_table(tabs, &nt, "post", post);

    // file assembly: header, directory, padded table data
    Buf out = {0};
    u32(&out, 0x00010000);
    unsigned pow2 = 1, log2n = 0;
    while (pow2 * 2 <= (unsigned)nt) { pow2 *= 2; log2n++; }   // search fields need log2(maxPow2)
    u16(&out, nt);
    u16(&out, pow2 * 16);
    u16(&out, log2n);
    u16(&out, nt * 16 - pow2 * 16);
    size_t dir_off = out.n;
    for (int i = 0; i < nt; i++) { buf_bytes(&out, tabs[i].tag, 4); u32(&out, 0); u32(&out, 0); u32(&out, 0); }
    size_t head_off = 0;
    uint32_t offs[13];
    for (int i = 0; i < nt; i++) {
        pad4(&out);
        offs[i] = (uint32_t)out.n;
        if (memcmp(tabs[i].tag, "head", 4) == 0) head_off = out.n;
        buf_bytes(&out, tabs[i].data.d, tabs[i].data.n);
        pad4(&out);
    }
    // fill in the directory: per-table checksum, offset and length
    for (int i = 0; i < nt; i++) {
        size_t p = dir_off + i * 16;
        uint32_t cs = checksum(out.d + offs[i], tabs[i].data.n);
        uint32_t len = (uint32_t)tabs[i].data.n;
        out.d[p + 4] = cs >> 24; out.d[p + 5] = cs >> 16; out.d[p + 6] = cs >> 8; out.d[p + 7] = cs;
        out.d[p + 8] = offs[i] >> 24; out.d[p + 9] = offs[i] >> 16; out.d[p + 10] = offs[i] >> 8; out.d[p + 11] = offs[i];
        out.d[p + 12] = len >> 24; out.d[p + 13] = len >> 16; out.d[p + 14] = len >> 8; out.d[p + 15] = len;
    }
    // checkSumAdjustment: the whole file sums to 0xB1B0AFBA
    uint32_t total = checksum(out.d, out.n);
    uint32_t adj = 0xB1B0AFBA - total;
    size_t ap = head_off + head_csum_pos;
    out.d[ap] = adj >> 24; out.d[ap + 1] = adj >> 16; out.d[ap + 2] = adj >> 8; out.d[ap + 3] = adj;

    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fwrite(out.d, 1, out.n, f);
    fclose(f);
    buf_free(&out);

    // layout tables are owned by the caller; free only what we built
    int external = (gpos && gpos->n ? 1 : 0) + (gsub && gsub->n ? 1 : 0);
    for (int i = external; i < nt; i++) buf_free(&tabs[i].data);
    return 1;
}
