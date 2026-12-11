#ifndef MXU_COMPAT_CORE_C_H
#define MXU_COMPAT_CORE_C_H

#include "mxu_types_c.h"
#include "../merge/mergemove.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef jz_mxu_img MxuArr;
typedef jz_mxu_img MxuMat;

#define MXU_8U JZ_MXU_IMG_TYPE_U8C1
#define MXU_8UC1 JZ_MXU_IMG_TYPE_U8C1
#define MXU_8UC3 JZ_MXU_IMG_TYPE_U8C3_PACKAGE
#define MXU_16S JZ_MXU_IMG_TYPE_S16C1
#define MXU_16SC1 JZ_MXU_IMG_TYPE_S16C1
#define MXU_16U JZ_MXU_IMG_TYPE_U16C1
#define MXU_16UC1 JZ_MXU_IMG_TYPE_U16C1
#define MXU_AA 16
#define MXU_AUTOSTEP 0x7fffffff

MXUAPI(void*) mxuAlloc(size_t size);
MXUAPI(void) mxuFree_(void* ptr);
#define mxuFree(ptr) (mxuFree_(*(ptr)), *(ptr) = 0)

MXUAPI(MxuMat*) mxuCreateMatHeader(int rows, int cols, int type);
MXUAPI(MxuMat*) mxuInitMatHeader(MxuMat* mat, int rows, int cols,
                                 int type, void* data, int step);
MXUAPI(MxuMat*) mxuCreateMat(int rows, int cols, int type);
MXUAPI(void) mxuReleaseMat(MxuMat** mat);
MXUAPI(MxuMat*) mxuCloneMat(const MxuMat* mat);
MXUAPI(void) mxuCreateData(MxuArr* arr);
MXUAPI(void) mxuReleaseData(MxuArr* arr);
MXUAPI(void) mxuSetData(MxuArr* arr, void* data, int step);
MXUAPI(void) mxuGetRawData(const MxuArr* arr, uchar** data,
                           int* step, MxuSize* roi_size);
MXUAPI(MxuSize) mxuGetSize(const MxuArr* arr);
MXUAPI(MxuMat*) mxuGetMat(const MxuArr* arr, MxuMat* header,
                          int* coi, int allowND);
MXUAPI(void) mxuSetZero(MxuArr* arr);
MXUAPI(void) mxuUseMxu(bool flag);
MXUAPI(bool) mxuCheckMxu(void);
MXUAPI(int64) mxuGetTickCount(void);
MXUAPI(double) mxuGetTickFrequency(void);

MXUAPI(void) mxuAbsDiff(const MxuArr* src1, const MxuArr* src2, MxuArr* dst);
MXUAPI(int) mxuCountNonZero(const MxuArr* arr);
MXUAPI(int) mxuCountNonZero_Reset(MxuArr* imgarr);
MXUAPI(void) mxuFillConvexPoly(MxuArr* img, const MxuPoint* pts, int npts,
                               MxuScalar color, int line_type, int shift);
MXUAPI(void) mxuFillPoly(MxuArr* img, MxuPoint** pts, const int* npts,
                         int ncontours, MxuScalar color, int line_type, int shift);

#ifdef __cplusplus
}
#endif

#endif
