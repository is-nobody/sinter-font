// source/glyph/symbols.c
// Punctuation and symbol glyphs for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <string.h>
#include "compose.h"
#include "extended.h"
#include "symbols.h"

#define T_S 86.0                 // stem width, matches the ascii set

// the comma: a dot with a tail
static void comma_glyph(Glyph *g) {
    glyph_dot(g, 46, 48, 96);
    Path p;
    path_init(&p);
    path_xy(&p, 2, (double[]){65, 45, 15, -140});
    glyph_stroke(g, p, 78, 0);
}

// the right quote: a raised comma
static void right_quote(Glyph *g) {
    Glyph c;
    glyph_init(&c);
    comma_glyph(&c);
    glyph_move(&c, 0, 604);
    glyph_merge(g, &c);
}

// one chevron pointing left
static void chev(Glyph *g, double x0, double w) {
    Path p;
    path_init(&p);
    path_xy(&p, 3, (double[]){x0 + 130, 420, x0, 270, x0 + 130, 120});
    glyph_stroke(g, p, w, 0);
}

// a small raised letter with a bar under it: a or o
static int build_ordinal(char base, Glyph *g) {
    Glyph p;
    if (!build_ascii_glyph(base, &p)) return 0;
    glyph_scale(&p, 0.56);
    Box b;
    if (!glyph_ink(&p, -1e30, &b)) { glyph_free(&p); return 0; }
    glyph_move(&p, 0, 392 - b.y0);                          // lift it above the baseline
    glyph_merge(g, &p);
    Path bar;
    path_init(&bar);
    path_xy(&bar, 2, (double[]){b.x0, 340, b.x1, 340});
    glyph_stroke(g, bar, 46, 0);                             // underline
    return 1;
}

// builds a punctuation or symbol glyph; returns 0 for unknown cp
int build_sym_glyph(int cp, Glyph *g) {
    glyph_init(g);
    Glyph t;
    Path p;
    switch (cp) {
        case 0x2019:                                         // right single quote
            right_quote(g);
            return 1;
        case 0x2018:                                         // left single quote
            right_quote(g);
            glyph_rot180_center(g);
            return 1;
        case 0x201A:                                         // low single quote
            comma_glyph(g);
            return 1;
        case 0x201D:                                         // right double quote
            right_quote(g);
            {
                Glyph u;
                glyph_init(&u);
                right_quote(&u);
                glyph_move(&u, 135, 0);
                glyph_merge(g, &u);
            }
            return 1;
        case 0x201C: {                                       // left double quote
            Glyph l, l2;
            glyph_init(&l);
            glyph_init(&l2);
            right_quote(&l);
            glyph_rot180_center(&l);
            glyph_merge(g, &l);
            right_quote(&l2);
            glyph_rot180_center(&l2);
            glyph_move(&l2, 135, 0);
            glyph_merge(g, &l2);
            return 1;
        }
        case 0x201E: {                                       // low double quote
            comma_glyph(g);
            Glyph c2;
            glyph_init(&c2);
            comma_glyph(&c2);
            glyph_move(&c2, 135, 0);
            glyph_merge(g, &c2);
            return 1;
        }
        case 0x2039:                                         // single left chevron
            chev(g, 40, 78);
            return 1;
        case 0x203A:                                         // single right chevron
            chev(g, 40, 78);
            glyph_mirror_x(g);
            return 1;
        case 0x00AB:                                         // double left chevron
            chev(g, 40, 78);
            chev(g, 190, 78);
            return 1;
        case 0x00BB:                                         // double right chevron
            chev(g, 40, 78);
            chev(g, 190, 78);
            glyph_mirror_x(g);
            return 1;
        case 0x2013:                                         // en dash
            path_init(&p);
            path_xy(&p, 2, (double[]){0, 270, 500, 270});
            glyph_stroke(g, p, T_S, 0);
            return 1;
        case 0x2014:                                         // em dash
            path_init(&p);
            path_xy(&p, 2, (double[]){0, 270, 880, 270});
            glyph_stroke(g, p, T_S, 0);
            return 1;
        case 0x2026:                                         // ellipsis
            for (int i = 0; i < 3; i++) glyph_dot(g, 46 + 160 * i, 48, 96);
            return 1;
        case 0x2022:                                         // bullet
            glyph_disk(g, 120, 270, 92);
            return 1;
        case 0x00B7:                                         // middle dot
            glyph_dot(g, 46, 270, 96);
            return 1;
        case 0x00B0:                                         // degree
            path_init(&p);
            path_ring(&p, 62, 612, 58, 58);
            glyph_stroke(g, p, 54, 1);
            return 1;
        case 0x00D7:                                         // multiplication
            path_init(&p);
            path_xy(&p, 2, (double[]){40, 120, 400, 480});
            glyph_stroke(g, p, 76, 0);
            path_init(&p);
            path_xy(&p, 2, (double[]){40, 480, 400, 120});
            glyph_stroke(g, p, 76, 0);
            return 1;
        case 0x00F7:                                         // division
            path_init(&p);
            path_xy(&p, 2, (double[]){0, 300, 470, 300});
            glyph_stroke(g, p, T_S, 0);
            glyph_dot(g, 235, 475, 84);
            glyph_dot(g, 235, 125, 84);
            return 1;
        case 0x00B1:                                         // plus-minus
            path_init(&p);
            path_xy(&p, 2, (double[]){0, 354, 470, 354});
            glyph_stroke(g, p, T_S, 0);
            path_init(&p);
            path_xy(&p, 2, (double[]){235, 162, 235, 572});
            glyph_stroke(g, p, T_S, 0);
            path_init(&p);
            path_xy(&p, 2, (double[]){0, 72, 470, 72});
            glyph_stroke(g, p, T_S, 0);
            return 1;
        case 0x00A1: {                                       // inverted exclamation
            build_ascii_glyph('!', &t);
            glyph_rot180_center(&t);
            glyph_merge(g, &t);
            return 1;
        }
        case 0x00BF: {                                       // inverted question
            build_ascii_glyph('?', &t);
            glyph_rot180_center(&t);
            glyph_merge(g, &t);
            return 1;
        }
        case 0x00AA:                                         // feminine ordinal
            return build_ordinal('a', g);
        case 0x00BA:                                         // masculine ordinal
            return build_ordinal('o', g);
        case 0x00DF: {                                       // sharp s: long s + z bowl
            Path up, lo;
            path_init(&up);
            path_xy(&up, 2, (double[]){43, 0, 43, 535});
            path_arc(&up, 205, 535, 162, 165, 180, -75);
            path_bez(&up, (P2){258, 376}, (P2){242, 361}, (P2){224, 355}, (P2){208, 355});
            glyph_stroke(g, up, T_S, 1);
            path_init(&lo);
            path_add(&lo, 208, 355);
            path_arc(&lo, 235, 196, 192, 160, 90, -150);
            glyph_stroke(g, lo, T_S, 1);
            return 1;
        }
        default:
            return 0;
    }
}
