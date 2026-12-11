#ifndef MXU_TRACKER_C_H
#define MXU_TRACKER_C_H

#include <stddef.h>
#include <stdint.h>

#include "../core/mxu_core_c.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MxuTracker2C MxuTracker2C;

#ifndef MXU_TRACKER_RECT2F_C_DEFINED
#define MXU_TRACKER_RECT2F_C_DEFINED
typedef struct {
    float x;
    float y;
    float width;
    float height;
} MxuRect2fC;
#endif

MxuTracker2C *mxuTracker2CreateC(void);
void mxuTracker2DestroyC(MxuTracker2C *tracker);

int mxuTracker2InitMatC(MxuTracker2C *tracker,
                        const MxuMat *image,
                        const MxuRect2fC *bbox);

int mxuTracker2PrepareV1V(MxuTracker2C *tracker, int width, int height);
int mxuTracker2PrepareV1VExternal(MxuTracker2C *tracker,
                                  int width,
                                  int height,
                                  void *workspace_vaddr,
                                  uintptr_t workspace_paddr,
                                  size_t workspace_size);
unsigned char *mxuTracker2GetFrameBufferV1V(MxuTracker2C *tracker,
                                            int width,
                                            int height);
int mxuTracker2InitMatV1V(MxuTracker2C *tracker,
                          const MxuMat *image,
                          const MxuRect2fC *bbox);

int mxuTracker2UpdateMatC(MxuTracker2C *tracker,
                          const MxuMat *image,
                          MxuRect2fC *bbox,
                          int *is_learning,
                          float *confidence,
                          int clone_image);

int mxuTracker2UpdateMatV1V(MxuTracker2C *tracker,
                            const MxuMat *image,
                            MxuRect2fC *bbox,
                            int *is_learning,
                            float *confidence,
                            int clone_image);

int mxuTracker2InitC(MxuTracker2C *tracker,
                     const unsigned char *data,
                     int width,
                     int height,
                     size_t step,
                     const MxuRect2fC *bbox);

int mxuTracker2UpdateC(MxuTracker2C *tracker,
                       const unsigned char *data,
                       int width,
                       int height,
                       size_t step,
                       MxuRect2fC *bbox,
                       int *is_learning,
                       float *confidence,
                       int clone_image);

#ifdef __cplusplus
}
#endif

#endif
