#ifndef FILLPOLY_H
#define FILLPOLY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mergemove.h"

typedef struct {
    int x;
    int y;
} mxu_point_i32;

void mxuFillConvexPolyC(jz_mxu_img *img, const mxu_point_i32 *pts, int npts, unsigned char color);
void mxuFillPolyC(jz_mxu_img *img, const mxu_point_i32 **pts, const int *npts, int ncontours, unsigned char color);

#ifdef __cplusplus
}
#endif

#endif /* FILLPOLY_H */
