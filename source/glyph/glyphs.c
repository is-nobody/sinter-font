// source/glyph/glyphs.c
// Stroke definitions of the ascii glyphs for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#include <math.h>
#include <string.h>
#include "geom.h"

#define T 86.0                    // standard stem width
#define XH 520.0                  // x-height
#define CH 700.0                  // cap height
#define AS 740.0                  // ascender height
#define DS (-200.0)               // descender depth
#define PI_G 3.14159265358979323846

// point count of a flat coordinate list
#define NPT(...) ((int)(sizeof((double[]){__VA_ARGS__}) / (2 * sizeof(double))))
// coordinate list as a double array
#define XY(...) ((double[]){__VA_ARGS__})

// strokes a polyline onto g
#define ST(g, w, rnd, ...)                                             \
    do {                                                               \
        Path _pa;                                                      \
        path_init(&_pa);                                               \
        path_xy(&_pa, NPT(__VA_ARGS__), XY(__VA_ARGS__));              \
        glyph_stroke((g), _pa, (w), (rnd));                            \
    } while (0)
#define ST_T(g, ...) ST(g, T, 0, __VA_ARGS__)                           // stroke at stem width

// merges t onto g and releases t
static void sub_add(Glyph *g, Glyph *t) { glyph_merge(g, t); glyph_free(t); }

// standard 96-unit dot
static void dot(Glyph *g, double cx, double cy) { glyph_dot(g, cx, cy, 96); }

// strokes an arc onto g
static void arc_st(Glyph *g, double cx, double cy, double rx, double ry, double a0, double a1, double w, int rnd) {
    Path p;
    path_init(&p);
    path_arc(&p, cx, cy, rx, ry, a0, a1);
    glyph_stroke(g, p, w, rnd);
}

// strokes a full ring onto g
static void ring_st(Glyph *g, double cx, double cy, double rx, double ry, double w, int rnd) {
    Path p;
    path_init(&p);
    path_ring(&p, cx, cy, rx, ry);
    glyph_stroke(g, p, w, rnd);
}

// the double-arc s spine, clipped so the terminals stay open
static void S_glyph(Glyph *g, double cx, double yb, double yt, double rx, double shift) {
    Path p;
    path_init(&p);
    path_scurve(&p, cx, yb, yt, rx, shift, 15.0);
    glyph_stroke(g, p, T, 1);
    double ta = 35.0, ux, uy;
    sp_unit(ta * PI_G / 180.0, &ux, &uy);
    double xu = cx + shift + rx * ux;                       // upper terminal x
    sp_unit((ta + 180) * PI_G / 180.0, &ux, &uy);
    double xl = cx - shift + rx * ux;                       // lower terminal x
    double ym = (yb + yt) / 2;
    glyph_remove_last(g, BOX(xu, ym, BIG, BIG));           // open the top right
    glyph_remove_last(g, BOX(-BIG, -BIG, xl, ym));          // open the bottom left
}

// the n skeleton: stem, arch, downstroke
static void build_n(Glyph *g, double top) {
    ST_T(g, 43, 0, 43, top);
    arc_st(g, 233, 335, 190, 142, 180, -8, T, 0);
    ST_T(g, 423, 335, 423, 0);
}

// the m skeleton: two arches between three stems
static void build_m(Glyph *g) {
    ST_T(g, 43, 0, 43, XH);
    arc_st(g, 208, 335, 165, 142, 180, -8, T, 0);
    ST_T(g, 373, 335, 373, 0);
    arc_st(g, 538, 335, 165, 142, 180, -8, T, 0);
    ST_T(g, 703, 335, 703, 0);
}

// the b skeleton: stem plus a bowl
static void build_b(Glyph *g) {
    ST_T(g, 43, 0, 43, AS);
    ring_st(g, 253, 260, 210, 217, T, 1);
}

// the p skeleton: descender stem plus a bowl
static void build_p(Glyph *g) {
    ST_T(g, 43, XH, 43, DS);
    ring_st(g, 253, 260, 210, 217, T, 1);
}

// the 6 skeleton: a bowl with an open top left
static void build_G6(Glyph *g) {
    ring_st(g, 260, 238, 215, 203, T, 1);
    Path p;
    path_init(&p);
    path_arc(&p, 310, 330, 265, 327, 50, 180);
    path_add(&p, 45, 238);
    glyph_stroke(g, p, T, 0);
}

// the p bowl for cap height: stem plus a half-open arch
static void build_P(Glyph *g) {
    ST_T(g, 43, 0, 43, CH);
    Path p;
    path_init(&p);
    path_xy(&p, 2, XY(43, 657, 250, 657));
    path_arc(&p, 250, 478.5, 230, 178.5, 90, -90);
    path_add(&p, 43, 300);
    glyph_stroke(g, p, T, 0);
}

// builds one ascii codepoint into strokes; returns 0 for unknown cp
int build_ascii_glyph(int cp, Glyph *g) {
    glyph_init(g);
    Glyph t;
    glyph_init(&t);
    switch (cp) {
        case 'o': ring_st(g, 260, 260, 217, 225, T, 1); break;
        case 'c':
            arc_st(g, 240, 260, 195, 225, 25, 335, T, 0);
            glyph_clip_last(g, BOX(-BIG, -BIG, 392, BIG));   // open the right side
            break;
        case 'e': {
            arc_st(g, 250, 260, 207, 225, -7.4, 326, T, 0);
            ST_T(g, 43, 262, 457, 262);                      // crossbar
        } break;
        case 'a': {
            Path bowl;
            path_init(&bowl);
            path_xy(&bowl, 2, XY(435, 303, 245, 303));
            path_arc(&bowl, 245, 173, 190, 130, 90, 360);
            Path arch;
            path_init(&arch);
            path_arc(&arch, 265, 335, 170, 150, 166, 0);
            path_add(&arch, 435, 0);                          // arch down to the baseline
            glyph_stroke(g, arch, T, 0);
            glyph_stroke(g, bowl, T, 0);
        } break;
        case 'b': build_b(g); break;
        case 'd': build_b(&t); glyph_mirror_x(&t); sub_add(g, &t); break;   // mirrored b
        case 'p': build_p(g); break;
        case 'q': build_p(&t); glyph_mirror_x(&t); sub_add(g, &t); break;   // mirrored p
        case 'n': build_n(g, XH); break;
        case 'h': build_n(g, AS); break;                     // n with a taller stem
        case 'u': build_n(&t, XH); glyph_rot180(&t, 233, 260); sub_add(g, &t); break;   // flipped n
        case 'm': build_m(g); break;
        case 'r':
            ST_T(g, 43, 0, 43, XH);
            arc_st(g, 243, 335, 200, 142, 180, 38, T, 0);
            glyph_clip_last(g, BOX(-BIG, -BIG, 376, BIG));   // open the right side
            break;
        case 'i': ST_T(g, 43, 0, 43, XH); dot(g, 43, 668); break;
        case 'j': {
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(200, XH, 200, -30));
            path_arc(&p, 95, -30, 105, 127, 0, -140);        // hook below the baseline
            glyph_stroke(g, p, T, 0);
            dot(g, 200, 668);
        } break;
        case 'l': ST_T(g, 43, 0, 43, AS); break;
        case 'k':
            ST_T(g, 43, 0, 43, AS);
            ST_T(g, 475, 600, 55, 185);                      // upper diagonal
            glyph_clip_last(g, CLIPY(-9, XH));
            ST_T(g, 150, 279, 505, -50);                     // lower diagonal
            glyph_clip_last(g, CLIPY(0, BIG));
            break;
        case 'v':
            ST_T(g, 3, 565, 240, 0, 477, 565);
            glyph_clip_all(g, CLIPY(0, XH));                 // trim the overshoot
            break;
        case 'w':
            ST_T(g, 5, 565, 190, 0, 380, 565, 570, 0, 755, 565);
            glyph_clip_all(g, CLIPY(0, XH));
            break;
        case 'x':
            ST_T(g, 20, 565, 470, -45);
            ST_T(g, 470, 565, 20, -45);
            glyph_clip_all(g, CLIPY(0, XH));
            break;
        case 'y':
            ST_T(g, 5, 565, 235, 45);
            ST_T(g, 480, 565, 100, -240);                    // tail below the baseline
            glyph_clip_all(g, CLIPY(DS, XH));
            break;
        case 'z':
            ST_T(g, 5, 477, 420, 477, 25, 43, 440, 43);
            glyph_clip_all(g, CLIPY(0, XH));
            break;
        case 'f': {
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(125, 0, 125, 585));
            path_arc(&p, 290, 585, 165, 112, 180, 55);       // top hook
            glyph_stroke(g, p, T, 0);
            ST_T(g, 0, 477, 290, 477);                       // crossbar
        } break;
        case 't': {
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(130, 690, 130, 150));
            path_arc(&p, 280, 150, 150, 115, 180, 305);       // bottom hook
            glyph_stroke(g, p, T, 0);
            ST_T(g, 0, 477, 300, 477);                       // crossbar
        } break;
        case 'g': {
            ring_st(g, 260, 260, 217, 217, T, 1);
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(477, XH, 477, -30));
            path_arc(&p, 267, -30, 210, 127, 0, -150);        // descender hook
            glyph_stroke(g, p, T, 0);
        } break;
        case 's': S_glyph(g, 235, 35, 485, 175, 10); break;
        case 'I': ST_T(g, 43, 0, 43, CH); break;
        case 'H':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 477, 0, 477, CH);
            ST_T(g, 43, 335, 477, 335);                      // crossbar
            break;
        case 'E':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 43, 657, 450, 657);
            ST_T(g, 43, 345, 400, 345);
            ST_T(g, 43, 43, 460, 43);
            break;
        case 'F':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 43, 657, 450, 657);
            ST_T(g, 43, 345, 395, 345);
            break;
        case 'L':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 43, 43, 430, 43);                        // baseline foot
            break;
        case 'T':
            ST_T(g, 0, 657, 540, 657);                       // cap bar
            ST_T(g, 270, 0, 270, CH);
            break;
        case 'Z':
            ST_T(g, 0, 657, 450, 657, 25, 43, 480, 43);       // top, diagonal, foot
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'N':
            ST_T(g, 43, 0, 43, 700, 487, 0, 487, 700);       // stems and diagonal
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'M':
            ST_T(g, 43, 0, 43, 700, 360, 30, 677, 700, 677, 0);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'V':
            ST_T(g, 0, 740, 320, 0, 640, 740);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'W':
            ST_T(g, 0, 740, 215, 0, 430, 740, 645, 0, 860, 740);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'A':
            ST_T(g, -8, -40, 320, 725, 648, -40);
            ST_T(g, 99, 210, 541, 210);                       // crossbar
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'K':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 500, 745, 55, 300);                      // upper arm
            ST_T(g, 130, 400, 555, -45);                     // lower leg
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'X':
            ST_T(g, 20, 745, 580, -45);
            ST_T(g, 580, 745, 20, -45);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'Y':
            ST_T(g, 15, 745, 300, 320);
            ST_T(g, 585, 745, 300, 320);
            ST_T(g, 300, 0, 300, 340);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'U': {
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(43, CH, 43, 262));
            path_arc(&p, 263, 262, 220, 227, 180, 360);       // bottom bowl
            path_add(&p, 483, CH);
            glyph_stroke(g, p, T, 0);
        } break;
        case 'J': {
            Path p;
            path_init(&p);
            path_xy(&p, 2, XY(430, CH, 430, 250));
            path_arc(&p, 235, 250, 195, 215, 0, -165);        // descender hook
            glyph_stroke(g, p, T, 0);
        } break;
        case 'O': ring_st(g, 370, 350, 327, 315, T, 1); break;
        case 'Q':
            ring_st(g, 370, 350, 327, 315, T, 1);
            ST_T(g, 480, 225, 655, 5);                        // tail
            glyph_clip_last(g, CLIPY(-20, BIG));
            break;
        case 'C':
            arc_st(g, 345, 350, 297, 315, 25, 335, T, 0);
            glyph_clip_last(g, BOX(-BIG, -BIG, 576, BIG));   // open the right side
            break;
        case 'G':
            arc_st(g, 345, 350, 297, 315, 25, 360, T, 0);
            glyph_remove_last(g, BOX(576, 460, BIG, BIG));    // cut the upper right
            ST_T(g, 642, 350, 385, 350);                      // crossbar
            break;
        case 'D':
            ST_T(g, 43, 0, 43, CH);
            ST_T(g, 43, 657, 290, 657);
            arc_st(g, 290, 350, 300, 307, 90, -90, T, 0);     // bowl
            ST_T(g, 290, 43, 43, 43);
            break;
        case 'B': {
            ST_T(g, 43, 0, 43, CH);
            Path p1, p2;
            path_init(&p1);
            path_xy(&p1, 2, XY(43, 657, 250, 657));
            path_arc(&p1, 250, 518.5, 195, 138.5, 90, -90);   // upper bowl
            path_add(&p1, 43, 380);
            glyph_stroke(g, p1, T, 0);
            path_init(&p2);
            path_xy(&p2, 2, XY(43, 380, 245, 380));
            path_arc(&p2, 245, 211.5, 225, 168.5, 90, -90);   // lower bowl
            path_add(&p2, 43, 43);
            glyph_stroke(g, p2, T, 0);
        } break;
        case 'P': build_P(g); break;
        case 'R':
            build_P(g);
            ST_T(g, 235, 310, 520, -45);                      // kicking leg
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case 'S': S_glyph(g, 300, 35, 665, 235, 14); break;
        case '0': ring_st(g, 260, 350, 217, 315, T, 1); break;
        case '1':
            ST_T(g, 40, 535, 235, 745, 235, 0);               // flag, stem, no foot
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case '2': {
            Path p;
            path_init(&p);
            path_arc(&p, 255, 495, 205, 162, 165, -40);       // top bowl
            path_add(&p, 30, 43);
            path_add(&p, 525, 43);                            // baseline
            glyph_stroke(g, p, T, 0);
            glyph_clip_all(g, CLIPY(0, 720));
        } break;
        case '3':
            arc_st(g, 250, 518, 190, 139, 155, -90, T, 0);    // upper bowl
            arc_st(g, 250, 211, 215, 168, 90, -150, T, 0);    // lower bowl
            ST_T(g, 165, 379, 250, 379);                      // middle bar
            break;
        case '4':
            ST_T(g, 443, 748, 25, 215, 535, 215);             // diagonal, crossbar
            ST_T(g, 405, 0, 405, CH);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case '5':
            ST_T(g, 475, 657, 110, 657, 130, 395);            // top bar into the bowl
            arc_st(g, 255, 235, 215, 192, 125, -145, T, 0);
            break;
        case '6': build_G6(g); break;
        case '7':
            ST_T(g, 0, 657, 520, 657, 167, -45);              // bar and diagonal
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case '8':
            ring_st(g, 260, 510, 180, 147, T, 1);             // upper ring
            ring_st(g, 260, 199, 208, 164, T, 1);             // lower ring
            break;
        case '9': build_G6(&t); glyph_rot180(&t, 260, 350); sub_add(g, &t); break;   // flipped 6
        case '!':
            ST_T(g, 43, 700, 43, 225);                         // stroke
            dot(g, 43, 48);                                    // full stop
            break;
        case '"':
            ST_T(g, 43, 740, 43, 520);
            ST_T(g, 193, 740, 193, 520);
            break;
        case '\'': ST_T(g, 43, 740, 43, 520); break;
        case '.': dot(g, 46, 48); break;
        case ',':
            dot(g, 46, 48);
            ST(g, 78, 0, 65, 45, 15, -140);                    // tail below the dot
            break;
        case ':':
            dot(g, 46, 48);
            dot(g, 46, 472);
            break;
        case ';':
            dot(g, 46, 472);
            dot(g, 46, 48);
            ST(g, 78, 0, 65, 45, 15, -140);                    // tail below the dot
            break;
        case '-': ST_T(g, 0, 270, 280, 270); break;
        case '_': ST_T(g, 0, -105, 560, -105); break;
        case '+':
            ST_T(g, 0, 300, 470, 300);
            ST_T(g, 235, 65, 235, 535);
            break;
        case '=':
            ST_T(g, 0, 235, 470, 235);
            ST_T(g, 0, 385, 470, 385);
            break;
        case '<': ST_T(g, 430, 520, 40, 300, 430, 80); break;
        case '>': build_ascii_glyph('<', &t); glyph_mirror_x(&t); sub_add(g, &t); break;   // mirrored <
        case '/':
            ST_T(g, -10, -130, 420, 780);
            glyph_clip_all(g, CLIPY(-120, 745));
            break;
        case '\\': build_ascii_glyph('/', &t); glyph_mirror_x(&t); sub_add(g, &t); break;
        case '|': ST_T(g, 43, -185, 43, 745); break;
        case '^': ST_T(g, 20, 420, 215, 700, 410, 420); break;
        case '`': ST(g, 76, 0, 20, 740, 150, 605); break;
        case '[': ST_T(g, 215, 745, 43, 745, 43, -185, 215, -185); break;
        case ']': build_ascii_glyph('[', &t); glyph_mirror_x(&t); sub_add(g, &t); break;
        case '(': arc_st(g, 270, 270, 230, 500, 112, 248, T, 0); break;
        case ')': build_ascii_glyph('(', &t); glyph_mirror_x(&t); sub_add(g, &t); break;
        case '{': {
            Path p;
            path_init(&p);
            path_bez(&p, (P2){290, 745}, (P2){215, 745}, (P2){180, 705}, (P2){180, 625});
            path_add(&p, 180, 365);
            path_bez(&p, (P2){180, 365}, (P2){180, 315}, (P2){110, 280}, (P2){10, 280});   // middle point
            path_bez(&p, (P2){10, 280}, (P2){110, 280}, (P2){180, 245}, (P2){180, 195});
            path_add(&p, 180, -65);
            path_bez(&p, (P2){180, -65}, (P2){180, -145}, (P2){215, -185}, (P2){290, -185});
            glyph_stroke(g, p, T, 1);
        } break;
        case '}': build_ascii_glyph('{', &t); glyph_mirror_x(&t); sub_add(g, &t); break;
        case '~': {
            Path p;
            path_init(&p);
            for (int i = 0; i <= 80; i++) {                   // one sine period
                double x = 480.0 * i / 80, y = 290 + 58 * sin(2 * PI_G * i / 80);
                path_add(&p, x, y);
            }
            glyph_stroke(g, p, T, 1);
        } break;
        case '*': {
            double angs[3] = {90, 30, 150};                  // three spokes at 60 degrees
            for (int k = 0; k < 3; k++) {
                double a = angs[k] * PI_G / 180;
                double x0 = 200 - 140 * cos(a), y0 = 545 - 140 * sin(a);
                double x1 = 200 + 140 * cos(a), y1 = 545 + 140 * sin(a);
                ST(g, 66, 0, x0, y0, x1, y1);
            }
        } break;
        case '#':
            ST_T(g, 135, -20, 215, 720);                      // two verticals
            ST_T(g, 345, -20, 425, 720);
            ST_T(g, 10, 235, 560, 235);                       // two horizontals
            ST_T(g, 10, 470, 560, 470);
            glyph_clip_all(g, CLIPY(0, CH));
            break;
        case '$':
            S_glyph(g, 260, 75, 625, 205, 11);
            ST(g, 70, 0, 260, -45, 260, 745);                 // vertical bar
            break;
        case '%':
            ring_st(g, 130, 555, 95, 110, 66, 1);             // two small rings
            ring_st(g, 470, 145, 95, 110, 66, 1);
            ST(g, 66, 0, 500, 720, 100, -20);                 // long diagonal
            break;
        case '?': {
            Path p;
            path_init(&p);
            path_arc(&p, 250, 500, 190, 157, 170, -60);       // top bowl
            path_bez(&p, (P2){345, 364}, (P2){300, 330}, (P2){250, 320}, (P2){250, 260});
            path_add(&p, 250, 205);
            glyph_stroke(g, p, T, 1);
            dot(g, 250, 48);
        } break;
        case '&':
            ring_st(g, 228, 528, 118, 134, 78, 1);            // top loop
            arc_st(g, 248, 200, 205, 168, 100, 340, 78, 0);   // lower bowl
            ST(g, 78, 0, 170, 435, 560, -45);                 // diagonal tail
            glyph_clip_last(g, CLIPY(-5, BIG));
            break;
        case '@': {
            Path outer;
            path_init(&outer);
            path_arc(&outer, 335, 262, 305, 330, 28, 325);    // outer spiral
            double ang = 325 * PI_G / 180, ex, ey, ux, uy;
            sp_unit(ang, &ux, &uy);
            ex = 335 + 305 * ux;                              // spiral end point
            ey = 262 + 330 * uy;
            glyph_stroke(g, outer, 72, 0);
            ring_st(g, 322, 262, 108, 122, 72, 1);            // inner ring
            Path tail;
            path_init(&tail);
            path_xy(&tail, 2, XY(440, 392, 440, 175));
            path_bez(&tail, (P2){440, 175}, (P2){440, 120}, (P2){ex - 45, ey + 55}, (P2){ex, ey});
            glyph_stroke(g, tail, 72, 0);
        } break;
        default:
            glyph_free(g);
            return 0;
    }
    return 1;
}
