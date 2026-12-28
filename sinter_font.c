// sinter_font.c
// Top-level font assembly of the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sinter_font.h"

#define SINTER_FONT_VERSION "27.03"
#include "geom.h"
#include "region.h"
#include "outline.h"
#include "buf.h"
#include "compose.h"
#include "extended.h"
#include "latin1_table.h"
#include "exta_table.h"
#include "vn_table.h"
#include "cyr_table.h"
#include "symbols.h"
#include "cyrillic.h"
#include "strong_table.h"
#include "layout.h"
#include "ttf.h"

// ascii characters that take the strong (wider) soften radius
static const char STRONG[] =
    "!!\"#$%()+,-.01245689=@ACDEGHIJKLMNOPQRSTUW[]_abcdefijklopqrtuvwxyz{|}";
static int is_strong(int cp) {
    for (int i = 0; i < N_STRONG_EXTRA; i++)
        if (cp == STRONG_EXTRA[i]) return 1;
    return cp > 0 && cp < 128 && strchr(STRONG, cp) != NULL;
}

// growable array of built glyph records
typedef struct { GlyphRec *g; int n, cap; } Font;

// appends a glyph record and returns its index, growing the array as needed
static int font_push(Font *f, GlyphRec r) {
    if (f->n == f->cap) {
        f->cap = f->cap ? f->cap * 2 : 256;
        f->g = realloc(f->g, f->cap * sizeof(GlyphRec));
    }
    f->g[f->n] = r;
    return f->n++;
}

// placement metrics of one built letter: glyph id, place_glyph shift, side bearings,
// and the unsoftened ink span (ubx0..ubx1)
typedef struct { int gid; double shift, lsb, rsb, ubx0, ubx1; } LetterInfo;

// fits every ring of rs into contours and stores them in ol
static void fit_rings(const Rings *rs, Outline *ol) {
    ol->n = 0;
    ol->c = calloc(rs->n > 0 ? rs->n : 1, sizeof(Contour));
    for (int r = 0; r < rs->n; r++)
        if (fit_ring(rs->r[r].p, rs->r[r].n, &ol->c[ol->n])) ol->n++;
}

// computes the horizontal extent [minx, maxx] over every ring
static void ring_span(const Rings *rs, double *minx, double *maxx) {
    *minx = 1e30;
    *maxx = -1e30;
    for (int r = 0; r < rs->n; r++)
        for (int k = 0; k < rs->r[r].n; k++) {
            if (rs->r[r].p[k].x < *minx) *minx = rs->r[r].p[k].x;
            if (rs->r[r].p[k].x > *maxx) *maxx = rs->r[r].p[k].x;
        }
}

// strokes, softens and places one letter, recording its metrics
static void add_letter(Font *f, Glyph *g, int cp, LetterInfo *li) {
    Rings rs;
    glyph_soft_rings(g, is_strong(cp) ? 4.0 : 3.0, &rs);   // strong glyphs get the wider radius
    double minx, maxx, dx;
    ring_span(&rs, &minx, &maxx);
    li->ubx0 = minx;
    li->ubx1 = maxx;
    double adv = place_glyph(&rs, cp, &dx);
    li->shift = dx;
    li->lsb = minx + dx;
    li->rsb = adv - (li->lsb + (maxx - minx));
    GlyphRec r = {0};
    r.cp = cp;
    r.adv = adv;
    fit_rings(&rs, &r.ol);
    li->gid = font_push(f, r);
    rings_free(&rs);
}

// adds a standalone glyph with a fixed advance, no side-bearing logic
static int add_plain(Font *f, Glyph *g, int cp, double adv) {
    Rings rs;
    glyph_soft_rings(g, 3.0, &rs);
    GlyphRec r = {0};
    r.cp = cp;
    r.adv = adv;
    fit_rings(&rs, &r.ol);
    rings_free(&rs);
    return font_push(f, r);
}

// adds a composite glyph assembled from references to existing glyphs
static int add_composite(Font *f, int cp, double adv, const Comp *c, int n) {
    GlyphRec r = {0};
    r.cp = cp;
    r.adv = adv;
    r.ncomp = n;
    r.comp = malloc(n * sizeof(Comp));
    memcpy(r.comp, c, n * sizeof(Comp));
    return font_push(f, r);
}

// canonical glyph ids per combining mark, indexed by cp - 0x0300
static int canon_gid[0x40];
// canonical glyph ids per horn base letter
static int horn_gid[128];
// returns (and lazily creates) the canonical glyph for a combining mark
static int mark_gid(Font *f, int cp) {
    int idx = cp - 0x0300;
    if (canon_gid[idx] >= 0) return canon_gid[idx];
    Glyph g;
    mark_prims(cp, &g, 1);
    canon_gid[idx] = add_plain(f, &g, -1, 0);
    glyph_free(&g);
    return canon_gid[idx];
}

// returns (and lazily creates) the canonical horn glyph for a base letter
static int horn_canon(Font *f, int base) {
    if (horn_gid[base] >= 0) return horn_gid[base];
    double x, y;
    horn_point(base, &x, &y);
    Glyph g;
    glyph_init(&g);
    horn_prims(&g, x, y);
    horn_gid[base] = add_plain(f, &g, -1, 0);
    glyph_free(&g);
    return horn_gid[base];
}

// true if the combining mark attaches above the base letter
static int is_above(int mark) {
    return mark == 0x300 || mark == 0x301 || mark == 0x302 || mark == 0x303 ||
           mark == 0x306 || mark == 0x307 || mark == 0x308 || mark == 0x309 || mark == 0x30C;
}

// maps a cyrillic twin back to its latin source letter, or returns cp itself
static int latin_src(int cp) {
    int l = latin_of_cyr(cp);
    return l >= 0 ? l : cp;
}

// true for latin and cyrillic uppercase codepoints
static int is_upper_cp(int cp) {
    return (cp >= 'A' && cp <= 'Z') || (cp >= 0x0410 && cp <= 0x042F) ||
           cp == 0x0401 || cp == 0x0404 || cp == 0x0406 || cp == 0x0407 || cp == 0x0490;
}

// canonical glyph id per dot size: index 0 is the 96-unit dot, 1 the 92-unit dot
static int dot_gid_tab[2] = {-1, -1};
// returns (and lazily creates) the canonical dot glyph of a given size
static int dot_canon(Font *f, int size) {
    int k = size == 96 ? 0 : 1;
    if (dot_gid_tab[k] >= 0) return dot_gid_tab[k];
    Glyph g;
    glyph_init(&g);
    glyph_dot(&g, 0, 0, size);
    dot_gid_tab[k] = add_plain(f, &g, -1, 0);
    glyph_free(&g);
    return dot_gid_tab[k];
}

typedef enum { PL_HORN, PL_CEDILLA, PL_OGONEK, PL_DOT, PL_ABOVE } PlanKind;  // which attached piece a plan entry is
typedef struct { PlanKind kind; int m; double x, y, s; double size; } Plan;  // one pending mark attachment

// composes base + marks into a composite glyph, then registers ccmp and kerning
static void add_entry(Font *f, int cp, int basecp, const int *marks, int nm, LetterInfo *info,
                      LetterInfo *dotless, LetterInfo *jdot, CcmpRule *rule, int *nrule) {
    int base = latin_src(basecp);
    int any_above = 0, n_above = 0;
    for (int i = 0; i < nm; i++)
        if (is_above(marks[i])) { any_above = 1; n_above++; }
    LetterInfo *wi = &info[basecp];
    if (any_above && base == 'i') wi = dotless;            // dotted stem would collide: use dotless i
    else if (any_above && base == 'j') wi = jdot;          // likewise for j

    // x center the marks attach to
    double cx;
    if (base == 'J') cx = 430;
    else if (base == 'j') cx = 200;
    else {
        Glyph rawb;
        build_letter_raw(base, &rawb);
        Box bb;
        glyph_ink(&rawb, -1e30, &bb);
        glyph_free(&rawb);
        cx = (bb.x0 + bb.x1) / 2;
    }

    // build the composite skeleton: base letter first
    Glyph comp;
    glyph_init(&comp);
    Glyph wr;
    if (wi == dotless) {
        Path p;
        path_init(&p);
        path_xy(&p, 2, (double[]){43, 0, 43, 520});
        glyph_init(&wr);
        glyph_stroke(&wr, p, 86, 0);
    } else if (wi == jdot) {
        build_ext_glyph(0x0237, &wr);
    } else {
        build_letter_raw(base, &wr);
    }
    glyph_append_moved(&comp, &wr, 0, 0);
    glyph_free(&wr);

    // below-base attachments: horn, cedilla, ogonek, dot
    Plan plans[4];
    int np = 0;
    for (int i = 0; i < nm; i++) {
        int mk = marks[i];
        if (mk == 0x031B) {
            double hx, hy;
            horn_point(base, &hx, &hy);
            Glyph h;
            glyph_init(&h);
            horn_prims(&h, hx, hy);
            glyph_append_moved(&comp, &h, 0, 0);
            glyph_free(&h);
            plans[np++] = (Plan){PL_HORN, mk, 0, 0, 1, 0};
        } else if (mk == 0x0327) {
            Glyph c;
            mark_prims(mk, &c, 0);
            glyph_append_moved(&comp, &c, cx, 0);
            glyph_free(&c);
            plans[np++] = (Plan){PL_CEDILLA, mk, cx, 0, 1, 0};
        } else if (mk == 0x0328) {
            double ox;
            ogonek_x(base, &ox);
            Glyph o;
            glyph_init(&o);
            ogonek_prims(&o, ox);
            glyph_append_moved(&comp, &o, 0, 0);
            glyph_free(&o);
            plans[np++] = (Plan){PL_OGONEK, mk, ox, 0, 1, 0};
        } else if (mk == 0x0323) {
            double dx = cx, dy = -92, sz = 96;
            if (base == 'y') { dx = 318; dy = -78; sz = 92; } // y keeps the dot clear of the tail
            glyph_dot(&comp, dx, dy, sz);
            plans[np++] = (Plan){PL_DOT, mk, dx, dy, 1, sz};
        }
    }

    // above-base attachments: stacked from the letter's top upward
    double y = 590;
    if (is_upper_cp(basecp)) y = 765;
    else if (basecp < 128 && strchr("bdfhklt", basecp)) y = 795;
    if (n_above > 1) y -= 12;                              // two marks: raise the stack
    double scale = n_above > 1 ? 0.84 : 1.0;               // ...and shrink each mark
    for (int i = 0; i < nm; i++) {
        int mk = marks[i];
        if (!is_above(mk)) continue;
        Glyph a;
        mark_prims(mk, &a, 1);
        if (scale != 1.0) glyph_scale(&a, scale);
        Box b;
        double top = 0;
        if (glyph_ink(&a, -1e30, &b)) top = b.y1;
        glyph_append_moved(&comp, &a, cx, y);
        glyph_free(&a);
        plans[np++] = (Plan){PL_ABOVE, mk, cx, y, scale, 0};
        y = y + top + 22;                                  // next mark starts above this one
    }

    // measure the softened composite to derive the final advance
    Box ob;
    if (!soft_ink(&comp, 0.0, &ob)) ob = (Box){0, 0, 0, 0};
    glyph_free(&comp);

    double lsb = info[basecp].lsb, rsb = info[basecp].rsb;
    double bx0 = info[basecp].ubx0, bx1 = info[basecp].ubx1;
    double lsb2 = fmax(lsb, fmax(0, bx0 - ob.x0) + 10);     // never tighter than the bare letter + 10
    double rsb2 = fmax(rsb, fmax(0, ob.x1 - bx1) + 10);
    double T = lsb2 - bx0;                                 // translate so marks land at T
    double adv = lsb2 + (bx1 - bx0) + rsb2;

    // emit the composite: the base letter plus one component per plan
    Comp parts[8];
    int nc = 0;
    parts[nc].gid = wi->gid;
    parts[nc].dx = T - wi->shift;
    parts[nc].dy = 0;
    parts[nc].s = 1;
    nc++;
    for (int i = 0; i < np; i++) {
        Plan *pl = &plans[i];
        Comp *c = &parts[nc++];
        c->s = 1;
        switch (pl->kind) {
            case PL_HORN:    c->gid = horn_canon(f, base);          c->dx = T;         c->dy = 0;      break;
            case PL_CEDILLA: c->gid = mark_gid(f, 0x0327);          c->dx = pl->x + T; c->dy = 0;      break;
            case PL_OGONEK:  c->gid = mark_gid(f, 0x0328);          c->dx = pl->x + T; c->dy = 0;      break;
            case PL_DOT:     c->gid = dot_canon(f, (int)pl->size);  c->dx = pl->x + T; c->dy = pl->y;  break;
            case PL_ABOVE:   c->gid = mark_gid(f, pl->m);           c->dx = pl->x + T; c->dy = pl->y;  c->s = pl->s; break;
        }
    }
    int gid = add_composite(f, cp, adv, parts, nc);

    gid_register(cp, gid);
    kern_add_variant(basecp, cp);
    // ccmp rule: (base, mark...) -> cp, so nfd text composes back
    rule[*nrule].n = 1 + nm;
    rule[*nrule].seq[0] = basecp;
    for (int i = 0; i < nm; i++) rule[*nrule].seq[1 + i] = marks[i];
    rule[*nrule].target = cp;
    (*nrule)++;
}

// adds one single-mark compose entry straight from the table
static void add_single(Font *f, const ComposeEntry *e, LetterInfo *info, LetterInfo *dotless,
                       LetterInfo *jdot, CcmpRule *rule, int *nrule) {
    int marks[1] = {e->mark};
    add_entry(f, e->cp, e->base, marks, 1, info, dotless, jdot, rule, nrule);
}

// adds a standalone combining mark, anchored on its own advance
static int add_combining(Font *f, int cp) {
    if (cp == 0x031B) {
        Glyph g;
        glyph_init(&g);
        horn_prims(&g, -70, 440);
        int gid = add_plain(f, &g, cp, 0);
        glyph_free(&g);
        return gid;
    }
    Comp c = {0};
    c.s = 1;
    if (cp == 0x0323) { c.gid = dot_canon(f, 96); c.dx = -230; c.dy = -92; }
    else if (cp == 0x0327) { c.gid = mark_gid(f, cp); c.dx = -230; c.dy = 0; }
    else if (cp == 0x0328) { c.gid = mark_gid(f, cp); c.dx = -250; c.dy = 0; }
    else { c.gid = mark_gid(f, cp); c.dx = -230; c.dy = 590; }
    return add_composite(f, cp, 0, &c, 1);
}

// sorts ccmp rules longest-first so longer sequences match before shorter ones
static void sort_rules(CcmpRule *r, int n) {
    for (int i = 1; i < n; i++) {
        CcmpRule t = r[i];
        int j = i;
        while (j > 0 && r[j - 1].n < t.n) { r[j] = r[j - 1]; j--; }
        r[j] = t;
    }
}

// builds every glyph and writes the TrueType file; returns 0 on success
int sinter_font_build(const char *out) {
    for (int i = 0; i < 0x40; i++) canon_gid[i] = -1;
    for (int i = 0; i < 128; i++) horn_gid[i] = -1;

    Font f = {0};
    static LetterInfo info[0x500];
    LetterInfo dotless, jdot;
    memset(info, 0, sizeof info);
    for (int i = 0; i < 0x500; i++) info[i].gid = -1;

    // .notdef: an outer box with an inner rectangle removed
    Glyph g;
    glyph_init(&g);
    glyph_box(&g, BOX(60, 0, 540, 700));
    glyph_remove_last(&g, BOX(130, 70, 470, 630));
    add_plain(&f, &g, -1, 600);
    glyph_free(&g);

    // space: an advance-only record at gid 1
    GlyphRec sp = {0};
    sp.cp = 32;
    sp.adv = 325;
    font_push(&f, sp);
    gid_register(32, 1);

    // ascii letters
    for (int cp = 33; cp <= 126; cp++) {
        if (!build_ascii_glyph(cp, &g)) return 1;
        add_letter(&f, &g, cp, &info[cp]);
        glyph_free(&g);
    }

    // dotless i: a bare stem, reusing the i skeleton
    {
        Path p;
        path_init(&p);
        path_xy(&p, 2, (double[]){43, 0, 43, 520});
        glyph_init(&g);
        glyph_stroke(&g, p, 86, 0);
        add_letter(&f, &g, 0x0131, &dotless);
        glyph_free(&g);
    }

    // letters drawn directly: d-stroke, l-stroke, d-stroke (upper), oe ligature...
    {
        int direct[] = {0x0110, 0x0111, 0x0141, 0x0142, 0x0152, 0x0153};
        for (int i = 0; i < 6; i++) {
            build_ext_glyph(direct[i], &g);
            LetterInfo tmp;
            add_letter(&f, &g, direct[i], &tmp);
            glyph_free(&g);
        }
    }

    // dotless j, kept out of the cmap (cp reset to -1 below)
    build_ext_glyph(0x0237, &g);
    add_letter(&f, &g, 0x0237, &jdot);
    f.g[jdot.gid].cp = -1;
    glyph_free(&g);

    // punctuation and symbols
    {
        static const int SYMS[] = {0x2019, 0x2018, 0x201A, 0x201C, 0x201D, 0x201E, 0x2039, 0x203A,
            0x00AB, 0x00BB, 0x2013, 0x2014, 0x2026, 0x2022, 0x00B7, 0x00B0, 0x00D7, 0x00F7,
            0x00B1, 0x00A1, 0x00BF, 0x00AA, 0x00BA, 0x00DF};
        for (unsigned i = 0; i < sizeof SYMS / sizeof SYMS[0]; i++) {
            if (!build_sym_glyph(SYMS[i], &g)) return 1;
            LetterInfo tmp;
            add_letter(&f, &g, SYMS[i], &tmp);
            glyph_free(&g);
        }
    }

    // cyrillic twins reuse the latin outlines as composites
    {
        static const int LATIN_TWINS[] = {'A','B','E','K','M','H','O','P','C','T','X','I','a','e','o','p','c','x','y','i'};
        for (unsigned i = 0; i < sizeof LATIN_TWINS / sizeof LATIN_TWINS[0]; i++) {
            int lat = LATIN_TWINS[i], cyr = cyr_of_latin(lat);
            LetterInfo *src = &info[lat];
            Comp c = {0};
            c.gid = src->gid;
            c.s = 1;
            double adv = src->lsb + (src->ubx1 - src->ubx0) + src->rsb;
            int gid = add_composite(&f, cyr, adv, &c, 1);
            gid_register(cyr, gid);
            info[cyr] = *src;
            info[cyr].gid = gid;
        }
    }

    // cyrillic letters with their own strokes
    {
        static const int DRAWN[] = {
            0x0411, 0x0413, 0x0490, 0x0414, 0x0416, 0x0417, 0x0418, 0x041B, 0x041F, 0x0423,
            0x0424, 0x0426, 0x0427, 0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x0404, 0x042D,
            0x042E, 0x042F,
            0x0431, 0x0432, 0x0433, 0x0491, 0x0434, 0x0436, 0x0437, 0x0438, 0x043A, 0x043B,
            0x043C, 0x043D, 0x043F, 0x0442, 0x0444, 0x0446, 0x0447, 0x0448, 0x0449, 0x044A,
            0x044B, 0x044C, 0x0454, 0x044D, 0x044E, 0x044F,
            0x2116, 0x02BC};
        for (unsigned i = 0; i < sizeof DRAWN / sizeof DRAWN[0]; i++) {
            if (!build_cyr_glyph(DRAWN[i], &g)) return 1;

            LetterInfo scratch;
            add_letter(&f, &g, DRAWN[i], DRAWN[i] < 0x500 ? &info[DRAWN[i]] : &scratch);
            glyph_free(&g);
        }
    }

    // compose entries: latin-1 supplement, extended-a, vietnamese, cyrillic
    CcmpRule rules[N_LATIN1 + N_EXTA + N_VIET + N_CYRC];
    int nrule = 0;
    for (int i = 0; i < N_LATIN1; i++) add_single(&f, &LATIN1[i], info, &dotless, &jdot, rules, &nrule);
    for (int i = 0; i < N_EXTA; i++) add_single(&f, &EXTA[i], info, &dotless, &jdot, rules, &nrule);

    for (int i = 0; i < N_VIET; i++)
        add_entry(&f, VIET[i].cp, VIET[i].base, VIET[i].marks, VIET[i].nm, info, &dotless, &jdot, rules, &nrule);

    for (int i = 0; i < N_CYRC; i++) {
        if (info[CYRC[i].base].gid < 0) continue;
        int marks[1] = {CYRC[i].mark};
        add_entry(&f, CYRC[i].cp, CYRC[i].base, marks, 1, info, &dotless, &jdot, rules, &nrule);
    }

    // extra space widths: nbsp, thin space, narrow nbsp
    struct { int cp; double adv; } spaces[] = {{0x00A0, 340}, {0x2009, 120}, {0x202F, 120}};
    for (int i = 0; i < 3; i++) {
        GlyphRec r = {0};
        r.cp = spaces[i].cp;
        r.adv = spaces[i].adv;
        int gid = font_push(&f, r);
        gid_register(r.cp, gid);
    }

    // standalone combining marks
    int combining[] = {0x0300, 0x0301, 0x0302, 0x0303, 0x0306, 0x0307, 0x0308, 0x0309,
                       0x030C, 0x031B, 0x0323, 0x0327, 0x0328};
    for (int i = 0; i < 13; i++) {
        int gid = add_combining(&f, combining[i]);
        gid_register(combining[i], gid);
    }

    // cmap registration for everything not already registered above
    for (int i = 0; i < f.n; i++)
        if (f.g[i].cp >= 0 && f.g[i].cp < 0x10000) gid_register(f.g[i].cp, i);

    // gpos kerning pairs + gsub ccmp rules
    KernPair *kp = NULL;
    int nk = kern_pairs(&kp);
    Buf gpos = {0}, gsub = {0};
    build_gpos_kern(&gpos, kp, nk, 4);
    sort_rules(rules, nrule);
    build_gsub_ccmp(&gsub, rules, nrule);
    free(kp);

    int ok = write_ttf(out, f.g, f.n, 4000, &gpos, &gsub);
    for (int i = 0; i < f.n; i++) {
        for (int c = 0; c < f.g[i].ol.n; c++) contour_free(&f.g[i].ol.c[c]);
        free(f.g[i].ol.c);
        free(f.g[i].comp);
    }
    free(f.g);
    buf_free(&gpos);
    buf_free(&gsub);
    if (!ok) {
        fprintf(stderr, "sinter-font: cannot write %s\n", out);
        return 1;
    }
    return 0;
}

// returns the version string of the builder
const char *sinter_font_version(void) {
    return SINTER_FONT_VERSION;
}

#ifndef SINTER_FONT_NO_MAIN
// writes sinter-font.ttf (or the path argument) and prints a short report
int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "sinter-font.ttf";
    if (sinter_font_build(out) != 0)
        return 1;
    printf("sinter-font %s: wrote %s\n", sinter_font_version(), out);
    return 0;
}
#endif
