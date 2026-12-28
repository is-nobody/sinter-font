// source/layout/layout.h
// Kerning and GPOS/GSUB table serialization for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_LAYOUT_H
#define SINTER_LAYOUT_H
#include "buf.h"

// registers cp -> gid for the cmap and the layout tables
void gid_register(int cp, int gid);
// looks up the glyph id of a codepoint, or -1
int gid_of_cp(int cp);

// cyrillic homoglyph of a latin letter, or -1
int cyr_of_latin(int latin);
// latin homoglyph of a cyrillic letter, or -1
int latin_of_cyr(int cyr);

// records cp as a spacing variant of base (it inherits the base's kerning)
void kern_add_variant(int base, int cp);

// one kerning pair, value in units per 1/k em
typedef struct { int first, second, value; } KernPair;

// expands the kern rule table into explicit pairs; returns the count
int kern_pairs(KernPair **out);

// one ccmp rule: (seq[0], ..., seq[n-1]) -> target
typedef struct { int n; int seq[4]; int target; } CcmpRule;

// serializes the kerning pairs as a GPOS pair adjustment table
int build_gpos_kern(Buf *out, const KernPair *kp, int n, int upm_k);
// serializes the ccmp rules as a GSUB ligature table
int build_gsub_ccmp(Buf *out, const CcmpRule *rules, int nr);

#endif
