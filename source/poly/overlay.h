#ifndef POLY_OVERLAY_H
#define POLY_OVERLAY_H
#include "union.h"

typedef enum { BOOL_UNION, BOOL_DIFF } BoolOp;

int boolean_op(BoolOp op, const Poly *A, int na, const Poly *B, int nb, PolySet *out);
#endif
