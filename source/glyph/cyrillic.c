#include <string.h>
#include "compose.h"
#include "cyrillic.h"
#include "symbols.h"

#define T_C 86.0
#define CH_C 700.0
#define XH_C 520.0
#define AS_C 740.0
#define DS_C (-200.0)

static void line(Glyph *g, int n, const double *xy) {
    Path p;
    path_init(&p);
    path_xy(&p, n, xy);
    glyph_stroke(g, p, T_C, 0);
}

static void lower_bowl(Glyph *g, double x, double xr, double rx, double top, double bot) {
    double ry = (top - bot) / 2;
    Path p;
    path_init(&p);
    path_xy(&p, 2, (double[]){x, top, xr, top});
    path_arc(&p, xr, bot + ry, rx, ry, 90, -90);
    path_add(&p, x, bot);
    glyph_stroke(g, p, T_C, 0);
}

static void add_ascii(Glyph *g, int cp) {
    Glyph t;
    build_ascii_glyph(cp, &t);
    glyph_merge(g, &t);
    glyph_free(&t);
}

int build_letter_raw(int cp, Glyph *g) {
    if (cp < 128) return build_ascii_glyph(cp, g);
    return build_cyr_glyph(cp, g);
}

static void ring_round(Glyph *g, double cx, double cy, double rx, double ry) {
    Path p;
    path_init(&p);
    path_ring(&p, cx, cy, rx, ry);
    glyph_stroke(g, p, T_C, 1);
}

int build_cyr_glyph(int cp, Glyph *g) {
    glyph_init(g);
    Glyph t;
    switch (cp) {

    case 0x0411:
        line(g, 2, (double[]){43, 0, 43, CH_C});
        line(g, 2, (double[]){43, 657, 450, 657});
        lower_bowl(g, 43, 245, 215, 380, 43);
        return 1;
    case 0x0413:
        line(g, 2, (double[]){43, 0, 43, CH_C});
        line(g, 2, (double[]){43, 657, 440, 657});
        return 1;
    case 0x0490:
        build_cyr_glyph(0x0413, &t);
        glyph_merge(g, &t);
        line(g, 2, (double[]){397, 657, 397, 785});
        return 1;
    case 0x0414: {
        line(g, 4, (double[]){55, 43, 200, 657, 480, 657, 480, 43});
        line(g, 4, (double[]){25, -140, 25, 43, 535, 43, 535, -140});
        return 1;
    }
    case 0x0416:
        add_ascii(g, 'X');
        line(g, 2, (double[]){300, 0, 300, CH_C});
        return 1;
    case 0x0417:
        build_ascii_glyph('3', g);
        return 1;
    case 0x0418:
        line(g, 4, (double[]){43, CH_C, 43, 0, 487, CH_C, 487, 0});
        glyph_clip_all(g, CLIPY(0, CH_C));
        return 1;
    case 0x041B:
        line(g, 4, (double[]){15, -45, 190, 657, 487, 657, 487, 0});
        glyph_clip_all(g, CLIPY(0, CH_C));
        return 1;
    case 0x041F:
        line(g, 4, (double[]){43, 0, 43, 657, 487, 657, 487, 0});
        return 1;
    case 0x0423:
        line(g, 2, (double[]){585, 745, 150, -45});
        line(g, 2, (double[]){15, 745, 357, 330});
        glyph_clip_all(g, CLIPY(0, CH_C));
        return 1;
    case 0x0424:
        line(g, 2, (double[]){310, 0, 310, CH_C});
        ring_round(g, 310, 350, 255, 215);
        return 1;
    case 0x0426:
        line(g, 3, (double[]){43, CH_C, 43, 43, 487, 43});
        line(g, 2, (double[]){487, CH_C, 487, -140});
        return 1;
    case 0x0427: {
        Path p;
        path_init(&p);
        path_xy(&p, 2, (double[]){43, CH_C, 43, 400});
        path_arc(&p, 265, 400, 222, 130, 180, 360);
        glyph_stroke(g, p, T_C, 0);
        line(g, 2, (double[]){487, CH_C, 487, 0});
        return 1;
    }
    case 0x0428:
        line(g, 4, (double[]){43, CH_C, 43, 43, 527, 43, 527, CH_C});
        line(g, 2, (double[]){285, CH_C, 285, 43});
        return 1;
    case 0x0429:
        line(g, 3, (double[]){43, CH_C, 43, 43, 527, 43});
        line(g, 2, (double[]){285, CH_C, 285, 43});
        line(g, 2, (double[]){527, CH_C, 527, -140});
        return 1;
    case 0x042A:
        line(g, 2, (double[]){0, 657, 140, 657});
        line(g, 2, (double[]){140, 0, 140, CH_C});
        lower_bowl(g, 140, 290, 200, 380, 43);
        return 1;
    case 0x042B:
        line(g, 2, (double[]){43, 0, 43, CH_C});
        lower_bowl(g, 43, 245, 215, 380, 43);
        line(g, 2, (double[]){641, 0, 641, CH_C});
        return 1;
    case 0x042C:
        line(g, 2, (double[]){43, 0, 43, CH_C});
        lower_bowl(g, 43, 245, 215, 380, 43);
        return 1;
    case 0x0404:
        add_ascii(g, 'C');
        line(g, 2, (double[]){48, 350, 450, 350});
        return 1;
    case 0x042D:
        build_cyr_glyph(0x0404, &t);
        glyph_mirror_x(&t);
        glyph_merge(g, &t);
        return 1;
    case 0x042E:
        line(g, 2, (double[]){43, 0, 43, CH_C});
        line(g, 2, (double[]){43, 350, 170, 350});
        ring_round(g, 415, 350, 245, 315);
        return 1;
    case 0x042F:
        build_ascii_glyph('R', &t);
        glyph_mirror_x(&t);
        glyph_merge(g, &t);
        return 1;

    case 0x0431: {
        Path top;
        path_init(&top);
        path_xy(&top, 2, (double[]){43, 260, 43, 600});
        path_bez(&top, (P2){43, 600}, (P2){43, 690}, (P2){100, 697}, (P2){190, 697});
        path_add(&top, 340, 697);
        ring_round(g, 253, 260, 210, 217);
        glyph_stroke(g, top, T_C, 1);
        return 1;
    }
    case 0x0432: {
        line(g, 2, (double[]){43, 0, 43, XH_C});
        Path a, b;
        path_init(&a);
        path_xy(&a, 2, (double[]){43, 477, 185, 477});
        path_arc(&a, 185, 373.5, 140, 103.5, 90, -90);
        path_add(&a, 43, 270);
        glyph_stroke(g, a, T_C, 0);
        path_init(&b);
        path_xy(&b, 2, (double[]){43, 270, 190, 270});
        path_arc(&b, 190, 156.5, 165, 113.5, 90, -90);
        path_add(&b, 43, 43);
        glyph_stroke(g, b, T_C, 0);
        return 1;
    }
    case 0x0433:
        line(g, 2, (double[]){43, 0, 43, XH_C});
        line(g, 2, (double[]){43, 477, 330, 477});
        return 1;
    case 0x0491:
        build_cyr_glyph(0x0433, &t);
        glyph_merge(g, &t);
        line(g, 2, (double[]){287, 477, 287, 645});
        return 1;
    case 0x0434:
        line(g, 4, (double[]){55, 43, 190, 477, 385, 477, 385, 43});
        line(g, 4, (double[]){25, -130, 25, 43, 440, 43, 440, -130});
        return 1;
    case 0x0436:
        line(g, 2, (double[]){0, 565, 500, -45});
        line(g, 2, (double[]){500, 565, 0, -45});
        line(g, 2, (double[]){250, 0, 250, XH_C});
        glyph_clip_all(g, CLIPY(0, XH_C));
        return 1;
    case 0x0437: {
        Path a, b;
        path_init(&a);
        path_arc(&a, 250, 373.5, 140, 103.5, 155, -90);
        glyph_stroke(g, a, T_C, 0);
        path_init(&b);
        path_arc(&b, 250, 156.5, 160, 113.5, 90, -150);
        glyph_stroke(g, b, T_C, 0);
        line(g, 2, (double[]){165, 270, 250, 270});
        return 1;
    }
    case 0x0438:
        line(g, 4, (double[]){43, XH_C, 43, 0, 423, XH_C, 423, 0});
        glyph_clip_all(g, CLIPY(0, XH_C));
        return 1;
    case 0x043A:
        build_ascii_glyph('k', g);
        glyph_clip_all(g, CLIPY(-100, XH_C));
        return 1;
    case 0x043B:
        line(g, 4, (double[]){10, -30, 175, 477, 395, 477, 395, 0});
        glyph_clip_all(g, CLIPY(0, XH_C));
        return 1;
    case 0x043C:
        line(g, 5, (double[]){43, 0, 43, XH_C, 270, 25, 497, XH_C, 497, 0});
        glyph_clip_all(g, CLIPY(0, XH_C));
        return 1;
    case 0x043D:
        line(g, 2, (double[]){43, 0, 43, XH_C});
        line(g, 2, (double[]){423, 0, 423, XH_C});
        line(g, 2, (double[]){43, 250, 423, 250});
        return 1;
    case 0x043F:
        line(g, 4, (double[]){43, 0, 43, 477, 423, 477, 423, 0});
        return 1;
    case 0x0442:
        line(g, 2, (double[]){0, 477, 400, 477});
        line(g, 2, (double[]){200, 0, 200, 477});
        return 1;
    case 0x0444:
        line(g, 2, (double[]){253, DS_C, 253, AS_C});
        ring_round(g, 253, 260, 210, 217);
        return 1;
    case 0x0446:
        line(g, 3, (double[]){43, XH_C, 43, 43, 423, 43});
        line(g, 2, (double[]){423, XH_C, 423, -140});
        return 1;
    case 0x0447: {
        Path p;
        path_init(&p);
        path_xy(&p, 2, (double[]){43, XH_C, 43, 360});
        path_arc(&p, 233, 360, 190, 110, 180, 360);
        glyph_stroke(g, p, T_C, 0);
        line(g, 2, (double[]){423, XH_C, 423, 0});
        return 1;
    }
    case 0x0448:
        line(g, 4, (double[]){43, XH_C, 43, 43, 461, 43, 461, XH_C});
        line(g, 2, (double[]){252, XH_C, 252, 43});
        return 1;
    case 0x0449:
        line(g, 3, (double[]){43, XH_C, 43, 43, 461, 43});
        line(g, 2, (double[]){252, XH_C, 252, 43});
        line(g, 2, (double[]){461, XH_C, 461, -140});
        return 1;
    case 0x044A:
        line(g, 2, (double[]){0, 477, 130, 477});
        line(g, 2, (double[]){130, 0, 130, XH_C});
        lower_bowl(g, 130, 260, 165, 330, 43);
        return 1;
    case 0x044B:
        line(g, 2, (double[]){43, 0, 43, XH_C});
        lower_bowl(g, 43, 173, 165, 330, 43);
        line(g, 2, (double[]){510, 0, 510, XH_C});
        return 1;
    case 0x044C:
        line(g, 2, (double[]){43, 0, 43, XH_C});
        lower_bowl(g, 43, 173, 165, 330, 43);
        return 1;
    case 0x0454:
        add_ascii(g, 'c');
        line(g, 2, (double[]){45, 260, 320, 260});
        return 1;
    case 0x044D:
        build_cyr_glyph(0x0454, &t);
        glyph_mirror_x(&t);
        glyph_merge(g, &t);
        return 1;
    case 0x044E:
        line(g, 2, (double[]){43, 0, 43, XH_C});
        line(g, 2, (double[]){43, 260, 185, 260});
        ring_round(g, 362, 260, 182, 225);
        return 1;
    case 0x044F: {
        Glyph u;
        glyph_init(&u);
        line(&u, 2, (double[]){43, 0, 43, XH_C});
        lower_bowl(&u, 43, 175, 140, 477, 190);
        line(&u, 2, (double[]){120, 200, 335, -45});
        glyph_clip_all(&u, CLIPY(0, XH_C));
        glyph_mirror_x(&u);
        glyph_merge(g, &u);
        return 1;
    }

    case 0x2116: {
        Glyph n, o;
        build_ascii_glyph('N', &n);
        build_sym_glyph(0x00BA, &o);
        Box bn, bo;
        glyph_ink(&n, -1e30, &bn);
        glyph_ink(&o, -1e30, &bo);
        glyph_move(&o, bn.x1 + 50 - bo.x0, 0);
        glyph_merge(g, &n);
        glyph_merge(g, &o);
        return 1;
    }
    case 0x02BC:
        build_sym_glyph(0x2019, g);
        return 1;
    default:
        return 0;
    }
}
