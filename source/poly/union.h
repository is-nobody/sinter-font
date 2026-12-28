#ifndef POLY_UNION_H
#define POLY_UNION_H

typedef struct { double x, y; } V2;
typedef struct { V2 *p; int n; } Poly;
typedef struct { Poly *r; int n, cap; } PolySet;

int poly_union(const Poly *in, int n, PolySet *out);
void polyset_free(PolySet *s);
#endif
