#ifndef MXU_COMPAT_IMGPROC_C_H
#define MXU_COMPAT_IMGPROC_C_H

#include "../core/mxu_core_c.h"
#include "mxu_types_c.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IftConvKernel {
    int cols;
    int rows;
    int anchor_x;
    int anchor_y;
    int shape;
    int* values;
} IftConvKernel;

static inline int mxuIsDefaultStructuringElement(const IftConvKernel* element) {
    return element == NULL ||
           (element->cols == 3 && element->rows == 3 &&
            element->anchor_x == 1 && element->anchor_y == 1 &&
            element->shape == MXU_SHAPE_RECT && element->values == NULL);
}

MXUAPI(IftConvKernel*) mxuCreateStructuringElementEx(int cols, int rows,
                                                     int anchor_x, int anchor_y,
                                                     int shape, int* values);
MXUAPI(void) mxuReleaseStructuringElement(IftConvKernel** element);
MXUAPI(void) mxuErode(const MxuArr* src, MxuArr* dst,
                      IftConvKernel* element, int iterations);
MXUAPI(void) mxuDilate(const MxuArr* src, MxuArr* dst,
                       IftConvKernel* element, int iterations);
MXUAPI(void) mxuMorphologyEx(const MxuArr* src, MxuArr* dst,
                             MxuArr* temp, IftConvKernel* element,
                             int operation, int iterations);
MXUAPI(void) mxuHighErode(const MxuArr* src, MxuArr* dst,
                          IftConvKernel* element, int iterations);
MXUAPI(void) mxuHighDilate(const MxuArr* src, MxuArr* dst,
                           IftConvKernel* element, int iterations);
MXUAPI(void) mxuHighMorphologyEx(const MxuArr* src, MxuArr* dst,
                                 MxuArr* temp, IftConvKernel* element,
                                 int operation, int iterations);
MXUAPI(void) mxuThreshold(const MxuArr* src, MxuArr* dst,
                          double threshold, double max_value,
                          int threshold_type);
MXUAPI(void) mxuMergeThreshold(const MxuArr* src, MxuArr* dst,
                               double threshold, double max_value,
                               int threshold_type);
MXUAPI(void) mxuResizeGrayNN(const unsigned char* src,
                             int src_w,
                             int src_h,
                             unsigned char* dst,
                             int dst_w,
                             int dst_h);

#ifdef __cplusplus
}
#endif

#endif
