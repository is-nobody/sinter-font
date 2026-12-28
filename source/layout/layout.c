#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "layout.h"

typedef struct { const char *left, *right; int val, group; } KernRule;
static const KernRule KERN[] = {
    {"A", "T", -80, 0}, {"A", "V", -75, 0}, {"A", "W", -50, 0}, {"A", "Y", -85, 0}, {"A", "v w y", -40, 0},
    {"T V W Y", "A", -70, 0}, {"T", "a c e o s u w y r", -70, 1}, {"V W Y", "a e o u r", -50, 2},
    {"F P", "A", -70, 2}, {"F P", "comma period", -85, 2}, {"L", "T V W Y", -85, 2}, {"L", "y", -30, 2},
    {"r y v w", "comma period", -50, 2},
};
#define NGROUPS 3
#define NKERN ((int)(sizeof KERN / sizeof KERN[0]))

static int gid_tab[0x10000];
static int gid_ready = 0;
#define VMAX 0x460
static int variant_tab[VMAX][64];
static int variant_n[VMAX];

static const struct { int latin, cyr; } HOMO[] = {
    {'A', 0x410}, {'B', 0x412}, {'E', 0x415}, {'K', 0x41A}, {'M', 0x41C}, {'H', 0x41D},
    {'O', 0x41E}, {'P', 0x420}, {'C', 0x421}, {'T', 0x422}, {'X', 0x425}, {'I', 0x406},
    {'a', 0x430}, {'e', 0x435}, {'o', 0x43E}, {'p', 0x440}, {'c', 0x441}, {'x', 0x445},
    {'y', 0x443}, {'i', 0x456},
};
#define NHOMO ((int)(sizeof HOMO / sizeof HOMO[0]))

int cyr_of_latin(int latin) {
    for (int i = 0; i < NHOMO; i++) if (HOMO[i].latin == latin) return HOMO[i].cyr;
    return -1;
}

int latin_of_cyr(int cyr) {
    for (int i = 0; i < NHOMO; i++) if (HOMO[i].cyr == cyr) return HOMO[i].latin;
    return -1;
}

void gid_register(int cp, int gid) {
    if (!gid_ready) {
        for (int i = 0; i < 0x10000; i++) gid_tab[i] = -1;
        gid_ready = 1;
    }
    if (cp >= 0 && cp < 0x10000) gid_tab[cp] = gid;
}

int gid_of_cp(int cp) {
    if (!gid_ready || cp < 0 || cp >= 0x10000) return -1;
    return gid_tab[cp];
}

void kern_add_variant(int base, int cp) {
    if (base < 0 || base >= VMAX || variant_n[base] >= 64) return;
    variant_tab[base][variant_n[base]++] = cp;
}

static int token_cp(const char *s, int len) {
    if (len == 1) return (unsigned char)s[0];
    if (len == 5 && !memcmp(s, "comma", 5)) return ',';
    if (len == 6 && !memcmp(s, "period", 6)) return '.';
    return -1;
}

static void expand_class(const char *s, int *ids, int *n, int cap) {
    const char *p = s;
    while (*p) {
        while (*p == ' ') p++;
        const char *q = p;
        while (*q && *q != ' ') q++;
        if (q > p) {
            int cp = token_cp(p, (int)(q - p));
            int list[160], nl = 0;
            if (cp >= 0) {

                int twin = cyr_of_latin(cp);
                int keys[2] = {cp, twin};
                for (int k = 0; k < 2; k++) {
                    int key = keys[k];
                    if (key < 0 || key >= VMAX) continue;
                    list[nl++] = key;
                    for (int v = 0; v < variant_n[key] && nl < 159; v++) list[nl++] = variant_tab[key][v];
                }
            }
            for (int k = 0; k < nl; k++) {
                int g = gid_of_cp(list[k]);
                if (g < 0) continue;
                int dup = 0;
                for (int i = 0; i < *n; i++) if (ids[i] == g) { dup = 1; break; }
                if (!dup && *n < cap) ids[(*n)++] = g;
            }
        }
        p = q;
    }
}

int kern_pairs(KernPair **out) {
    int cap = 512, n = 0;
    KernPair *kp = malloc(cap * sizeof(KernPair));

    static unsigned char covered[NGROUPS][1024];
    memset(covered, 0, sizeof covered);
    for (int r = 0; r < NKERN; r++) {
        int L[512], nl = 0;
        expand_class(KERN[r].left, L, &nl, 512);
        for (int i = 0; i < nl; i++) if (L[i] < 1024) covered[KERN[r].group][L[i]] = 1;
    }
    for (int r = 0; r < NKERN; r++) {
        int L[512], R[512], nl = 0, nr = 0;
        expand_class(KERN[r].left, L, &nl, 512);
        expand_class(KERN[r].right, R, &nr, 512);
        for (int i = 0; i < nl; i++) {
            int shadowed = 0;
            for (int g = 0; g < KERN[r].group; g++) if (covered[g][L[i]]) shadowed = 1;
            if (shadowed || L[i] >= 1024) continue;
            for (int j = 0; j < nr; j++) {
                if (n == cap) { cap *= 2; kp = realloc(kp, cap * sizeof(KernPair)); }
                kp[n].first = L[i];
                kp[n].second = R[j];
                kp[n].value = KERN[r].val;
                n++;
            }
        }
    }
    *out = kp;
    return n;
}

static int cmp_pair(const void *a, const void *b) {
    const KernPair *x = a, *y = b;
    if (x->first != y->first) return x->first - y->first;
    return x->second - y->second;
}

static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void write_layout(Buf *out, const char *feature_tag, int lookup_type, const Buf *sub) {

    u16(out, 1); u16(out, 0);
    u16(out, 10);
    u16(out, 48);
    u16(out, 62);

    u16(out, 2);
    buf_bytes(out, "DFLT", 4); u16(out, 14);
    buf_bytes(out, "latn", 4); u16(out, 26);
    for (int s = 0; s < 2; s++) {
        u16(out, 4);
        u16(out, 0);
        u16(out, 0);
        u16(out, 0xFFFF);
        u16(out, 1);
        u16(out, 0);
    }

    u16(out, 1);
    buf_bytes(out, feature_tag, 4); u16(out, 8);
    u16(out, 0); u16(out, 1); u16(out, 0);

    u16(out, 1);
    u16(out, 4);
    u16(out, (unsigned)lookup_type);
    u16(out, 0);
    u16(out, 1);
    u16(out, 8);
    buf_bytes(out, sub->d, sub->n);
}

int build_gpos_kern(Buf *out, const KernPair *kp0, int n, int upm_k) {
    if (n == 0) return 0;
    KernPair *kp = malloc(n * sizeof(KernPair));
    memcpy(kp, kp0, n * sizeof(KernPair));
    qsort(kp, n, sizeof(KernPair), cmp_pair);
    for (int i = 1; i < n; i++)
        if (kp[i].first == kp[i - 1].first && kp[i].second == kp[i - 1].second) {
            fprintf(stderr, "duplicate kern pair %d %d\n", kp[i].first, kp[i].second);
            free(kp);
            return 0;
        }

    int *firsts = malloc(n * sizeof(int)), nf = 0;
    int *start = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++)
        if (i == 0 || kp[i].first != kp[i - 1].first) { start[nf] = i; firsts[nf++] = kp[i].first; }
    start[nf] = n;

    Buf sub = {0};
    int header = 10 + 2 * nf;
    int cov = header;
    int cov_size = 4 + 2 * nf;
    int ps = cov + cov_size;
    int *ps_off = malloc(nf * sizeof(int));
    for (int f = 0; f < nf; f++) {
        ps_off[f] = ps;
        ps += 2 + 4 * (start[f + 1] - start[f]);
    }
    u16(&sub, 1);
    u16(&sub, cov);
    u16(&sub, 4);
    u16(&sub, 0);
    u16(&sub, nf);
    for (int f = 0; f < nf; f++) u16(&sub, ps_off[f]);

    u16(&sub, 1); u16(&sub, nf);
    for (int f = 0; f < nf; f++) u16(&sub, firsts[f]);

    for (int f = 0; f < nf; f++) {
        int cnt = start[f + 1] - start[f];
        u16(&sub, cnt);
        for (int i = start[f]; i < start[f + 1]; i++) {
            u16(&sub, kp[i].second);
            u16(&sub, (unsigned)(int16_t)(kp[i].value * upm_k));
        }
    }
    write_layout(out, "kern", 2, &sub);
    buf_free(&sub);
    free(kp); free(firsts); free(start); free(ps_off);
    return 1;
}

int build_gsub_ccmp(Buf *out, const CcmpRule *rules, int nr) {
    if (nr == 0) return 0;

    int *firsts = malloc(nr * sizeof(int)), nf = 0;
    int *gids = malloc(nr * sizeof(int));
    for (int r = 0; r < nr; r++) {
        int g = gid_of_cp(rules[r].seq[0]);
        if (g < 0) { free(firsts); free(gids); return 0; }
        gids[r] = g;
    }
    for (int r = 0; r < nr; r++) {
        int seen = 0;
        for (int k = 0; k < nf; k++) if (firsts[k] == gids[r]) seen = 1;
        if (!seen) firsts[nf++] = gids[r];
    }
    qsort(firsts, nf, sizeof(int), cmp_int);

    Buf sub = {0};
    int header = 6 + 2 * nf;
    int cov = header;
    int cov_size = 4 + 2 * nf;
    int lset = cov + cov_size;
    int *lset_off = malloc(nf * sizeof(int));
    int *lset_size = malloc(nf * sizeof(int));
    for (int f = 0; f < nf; f++) {
        int cnt = 0;
        int size = 2;
        for (int r = 0; r < nr; r++) if (gids[r] == firsts[f]) { cnt++; size += 2; }
        for (int r = 0; r < nr; r++) if (gids[r] == firsts[f]) size += 4 + 2 * (rules[r].n - 1);
        lset_off[f] = lset;
        lset_size[f] = size;
        lset += size;
    }
    u16(&sub, 1);
    u16(&sub, cov);
    u16(&sub, nf);
    for (int f = 0; f < nf; f++) u16(&sub, lset_off[f]);
    u16(&sub, 1); u16(&sub, nf);
    for (int f = 0; f < nf; f++) u16(&sub, firsts[f]);
    for (int f = 0; f < nf; f++) {
        int cnt = 0;
        for (int r = 0; r < nr; r++) if (gids[r] == firsts[f]) cnt++;
        u16(&sub, cnt);
        int base = 2 + 2 * cnt;
        int pos = base;
        int ligoff[256];
        int k = 0;
        for (int r = 0; r < nr; r++) {
            if (gids[r] != firsts[f]) continue;
            ligoff[k++] = pos;
            pos += 4 + 2 * (rules[r].n - 1);
        }
        for (int i = 0; i < k; i++) u16(&sub, ligoff[i]);
        for (int r = 0; r < nr; r++) {
            if (gids[r] != firsts[f]) continue;
            u16(&sub, gid_of_cp(rules[r].target));
            u16(&sub, rules[r].n);
            for (int c = 1; c < rules[r].n; c++) u16(&sub, gid_of_cp(rules[r].seq[c]));
        }
    }
    write_layout(out, "ccmp", 4, &sub);
    buf_free(&sub);
    free(firsts); free(gids); free(lset_off); free(lset_size);
    return 1;
}
