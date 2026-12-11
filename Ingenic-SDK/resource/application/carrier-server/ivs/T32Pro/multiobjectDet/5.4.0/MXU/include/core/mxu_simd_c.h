#ifndef MXU_SIMD_C_H
#define MXU_SIMD_C_H

#include "mxu2_simd_copy.h"
#include "../merge/mergemove.h"

#ifdef __cplusplus
extern "C" {
#endif

int mxuSimdAbsDiff(const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst);
int mxuSimdThreshold(const jz_mxu_img* src, jz_mxu_img* dst,
                     unsigned char thresh, unsigned char max_val, int type);
int mxuSimdErode3x3(const jz_mxu_img* src, jz_mxu_img* dst, int iterations);
int mxuSimdDilate3x3(const jz_mxu_img* src, jz_mxu_img* dst, int iterations);
int mxuSimdCalcMotionGradientU8(const short* dx, const short* dy,
                                const jz_mxu_img* eroded,
                                const jz_mxu_img* dilated,
                                jz_mxu_img* mask,
                                jz_mxu_img* orientation,
                                unsigned char delta1,
                                unsigned char delta2);
int mxuSimdUpdateMotionHistoryU8(const jz_mxu_img* silhouette, jz_mxu_img* mhi,
                                 unsigned char timestamp, int duration);
int mxuSimdUpdateMotionHistoryBinaryMaskU8(const jz_mxu_img* silhouette,
                                           jz_mxu_img* mhi,
                                           jz_mxu_img* mask,
                                           unsigned char timestamp,
                                           int duration);
int mxuSimdCalcGlobalOrientationU16(const jz_mxu_img* orientation,
                                    const jz_mxu_img* mask,
                                    const jz_mxu_img* mhi,
                                    unsigned char timestamp,
                                    unsigned char duration,
                                    short base_orient,
                                    short* result);
int mxuSimdCountNonZeroU8(const unsigned char* data, int width, int height,
                          int stride, int* count);
int mxuSimdCountNonZeroU8Reset(unsigned char* data, int width, int height,
                               int stride, int* count);

#ifdef __cplusplus
}
#endif

#endif /* MXU_SIMD_C_H */
