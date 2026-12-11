#ifndef MXU_COMPAT_TRACKING_H
#define MXU_COMPAT_TRACKING_H

#include "../core/mxu_core_c.h"

#ifdef __cplusplus
extern "C" {
#endif

MXUAPI(void) mxuUpdateMotionHistory(const MxuArr* silhouette, MxuArr* mhi,
                                    uchar timestamp, int duration);
MXUAPI(void) mxuUpdateMotionHistoryBinaryMask(const MxuArr* silhouette, MxuArr* mhi,
                                              MxuArr* mask, uchar timestamp,
                                              int duration);
MXUAPI(void) mxuCalcMotionGradient(const MxuArr* mhi, MxuArr* mask,
                                   MxuArr* orientation,
                                   uchar delta1, uchar delta2,
                                   int aperture_size);
MXUAPI(short) mxuCalcBaseOrientation(const MxuArr* orientation,
                                     const MxuArr* mask);
MXUAPI(short) mxuCalcGlobalOrientation(const MxuArr* orientation,
                                       const MxuArr* mask,
                                       const MxuArr* mhi,
                                       uchar timestamp,
                                       uchar duration);

#ifdef __cplusplus
}
#endif

#endif
