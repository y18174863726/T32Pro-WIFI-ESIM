#ifndef MXU_COMPAT_TYPES_C_H
#define MXU_COMPAT_TYPES_C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MXUAPI
#define MXUAPI(type) type
#endif

typedef uint8_t uchar;
typedef int8_t schar;
typedef int64_t int64;

typedef struct MxuSize {
    int width;
    int height;
} MxuSize;

typedef struct MxuPoint {
    int x;
    int y;
} MxuPoint;

typedef struct MxuRect {
    int x;
    int y;
    int width;
    int height;
} MxuRect;

typedef struct MxuScalar {
    double val[4];
} MxuScalar;

static inline MxuPoint mxuPoint(int x, int y) {
    MxuPoint p;
    p.x = x;
    p.y = y;
    return p;
}

static inline MxuSize mxuSize(int width, int height) {
    MxuSize s;
    s.width = width;
    s.height = height;
    return s;
}

static inline MxuScalar mxuScalar(double v0, double v1, double v2, double v3) {
    MxuScalar s;
    s.val[0] = v0;
    s.val[1] = v1;
    s.val[2] = v2;
    s.val[3] = v3;
    return s;
}

static inline MxuScalar mxuScalarAll(double v) {
    return mxuScalar(v, v, v, v);
}

#ifdef __cplusplus
}
#endif

#endif
