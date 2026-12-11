#ifndef BASIC_OPS_H
#define BASIC_OPS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mergemove.h"

/* aligned with the legacy MXU image processing behavior */
void mxuAbsdiff(const jz_mxu_img *src1, const jz_mxu_img *src2, jz_mxu_img *dst);
void mxuThresholdImage(const jz_mxu_img *src, jz_mxu_img *dst, unsigned char thresh, unsigned char max_val, int type);
void mxuErodeImage(const jz_mxu_img *src, jz_mxu_img *dst, int iterations);
void mxuDilateImage(const jz_mxu_img *src, jz_mxu_img *dst, int iterations);

#ifdef __cplusplus
}
#endif

#endif /* BASIC_OPS_H */
