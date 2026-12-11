#ifndef MXU_COMPAT_IMGPROC_TYPES_C_H
#define MXU_COMPAT_IMGPROC_TYPES_C_H

#include "../merge/mergemove.h"

enum {
    MXU_SHAPE_RECT = 0,
    MXU_SHAPE_CROSS = 1,
    MXU_SHAPE_ELLIPSE = 2,
    MXU_SHAPE_CUSTOM = 100
};

enum {
    MXU_MOP_ERODE = 0,
    MXU_MOP_DILATE = 1,
    MXU_MOP_OPEN = 2,
    MXU_MOP_CLOSE = 3,
    MXU_MOP_GRADIENT = 4,
    MXU_MOP_TOPHAT = 5,
    MXU_MOP_BLACKHAT = 6
};

#endif
