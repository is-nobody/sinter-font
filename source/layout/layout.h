#ifndef SINTER_LAYOUT_H
#define SINTER_LAYOUT_H
#include "buf.h"

void gid_register(int cp, int gid);
int gid_of_cp(int cp);

int cyr_of_latin(int latin);
int latin_of_cyr(int cyr);

void kern_add_variant(int base, int cp);

typedef struct { int first, second, value; } KernPair;

int kern_pairs(KernPair **out);

typedef struct { int n; int seq[4]; int target; } CcmpRule;

int build_gpos_kern(Buf *out, const KernPair *kp, int n, int upm_k);
int build_gsub_ccmp(Buf *out, const CcmpRule *rules, int nr);

#endif
