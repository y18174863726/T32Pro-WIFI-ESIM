/*
 * Ingenic IMP ISPOSD solution.
 *
 * Copyright (C) 2021 Ingenic Semiconductor Co.,Ltd
 * Author: Jim <jim.wang@ingenic.com>
 */

#include <stdio.h>
#include <string.h>
#include <semaphore.h>
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <imp/imp_log.h>
#include <imp/imp_osd.h>
//#include <constraints.h>
#include <imp/imp_utils.h>

#ifndef __ISP_OSD_H__
#define __ISP_OSD_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */


/**
 * @fn int IMP_OSD_Init_ISP(void);
 *
 * Initialize ISP OSD resources.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks This initialization flow is already integrated into
 * @ref IMP_System_Init , so applications normally do not need to call it
 * manually.
 * @remarks The API supports only PRJ007, PRJ008, and PRJ009/PRJ010
 * platforms, with up to 8, 4, and 8 picture regions per channel
 * respectively.
 *
 * @attention This interface is being deprecated. Initialization fails on
 * unsupported CPU types.
 */
int IMP_OSD_Init_ISP(void);

/**
 * @fn int IMP_OSD_SetPoolSize_ISP(int size)
 *
 * Set the rmem pool size used by ISP OSD.
 *
 * @param[in] size rmem pool size for ISP OSD. The value must be greater than 0.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks The API stores only the global pool-size
 * configuration. Actual memory allocation happens later during initialization or
 * region attribute setup.
 *
 * @attention This interface is being deprecated. Call it before @ref IMP_OSD_Init_ISP; once the related rmem pool has been initialized, changing this value does not resize the already allocated pool.
 */
int IMP_OSD_SetPoolSize_ISP(int size);

/**
 * @fn int IMP_OSD_CreateRgn_ISP(int chn,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Create an ISP OSD region and return its handle.
 *
 * @param[in] chn Sensor index for ISP OSD creation. Callers must enforce
 * 0 <= chn < MAXSUPCHNMUN.
 * @param[in] pIspOsdAttr Must be NULL. Passing
 * attributes at create time is not supported yet.
 *
 * @retval >=0 success, returns the region handle
 * @retval <0 failure
 *
 * @remarks The number of creatable regions per channel depends on the current
 * CPU type. Creation fails when the free-node list is exhausted.
 *
 * @attention This interface is being deprecated. After creation, call
 * @ref IMP_OSD_SetRgnAttr_PicISP to configure the region attributes.
 * @attention chn must satisfy 0 <= chn < MAXSUPCHNMUN; 4 or larger values
 * are outside the supported range.
 */
int IMP_OSD_CreateRgn_ISP(int chn,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_SetRgnAttr_PicISP(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Set picture-region attributes for ISP OSD.
 *
 * @param[in] chn Sensor index for ISP OSD configuration. Callers must enforce
 * 0 <= chn < MAXSUPCHNMUN.
 * @param[in] handle ISP OSD region handle.
 * @param[in] pIspOsdAttr ISP OSD attribute structure. It must not be NULL.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks The API supports only the ISP_OSD_REG_PIC
 * region type and checks top/left/width/height against the current frame
 * size.
 * @remarks osd_stride and osd_height must be greater than 0. The internal allocation/copy size is osd_stride * osd_height.
 * @remarks On the first successful setup, image data is copied into SDK-managed
 * rmem, so the caller may reuse or free the original image buffer after the
 * call returns.
 * @remarks Dynamic picture-size changes are not supported. Destroy and recreate
 * the region if the picture size changes.
 *
 * @attention This interface is being deprecated. The region remains hidden
 * after setting attributes; call @ref IMP_OSD_ShowRgn_ISP to make it visible.
 * @attention handle must be a valid, not-yet-destroyed region handle
 * returned by a successful create call.
 * @attention chn must satisfy 0 <= chn < MAXSUPCHNMUN; 4 or larger values
 * are outside the supported range.
 */
int IMP_OSD_SetRgnAttr_PicISP(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_GetRgnAttr_ISPPic(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Get picture-region attributes for ISP OSD.
 *
 * @param[in] chn Sensor index whose ISP OSD attributes are queried. Callers
 * must enforce 0 <= chn < MAXSUPCHNMUN.
 * @param[in] handle ISP OSD region handle.
 * @param[out] pIspOsdAttr Destination structure for returned attributes. It
 * must not be NULL.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks The API returns a copy of the SDK-side cached
 * attributes.
 *
 * @attention This interface is being deprecated. handle must be a valid,
 * not-yet-destroyed region handle; when the call fails, the contents of
 * pIspOsdAttr should not be treated as valid output.
 * @attention The returned osd_image inside the structure points to an
 * SDK-owned RMEM virtual address. Do not free or write through it; use the Set
 * API to copy new image content.
 * @attention chn must satisfy 0 <= chn < MAXSUPCHNMUN; 4 or larger values
 * are outside the supported range.
 */

int IMP_OSD_GetRgnAttr_ISPPic(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_ShowRgn_ISP( int chn,int handle, int showFlag)
 *
 * Set the visibility state of an ISP OSD region.
 *
 * @param[in] chn Sensor index for enabling/disabling ISP OSD. Callers must
 * enforce 0 <= chn < MAXSUPCHNMUN.
 * @param[in] handle ISP OSD region handle.
 * @param[in] showFlag 0 hides the region, non-zero shows it.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks The API performs software overlap avoidance. If
 * same-class picture blocks overlap, a later region in the list may be
 * automatically disabled to avoid garbled output or stream interruption.
 *
 * @attention This interface is being deprecated. The region must be created and
 * configured first; regions still in FREE state return failure.
 * The API programs ISP through ISP Tuning calls, so the corresponding Sensor/ISP
 * Tuning path must be available before calling it.
 * @attention handle must be a valid, not-yet-destroyed region handle.
 * @attention chn must satisfy 0 <= chn < MAXSUPCHNMUN; 4 or larger values
 * are outside the supported range.
 */
int IMP_OSD_ShowRgn_ISP( int chn,int handle, int showFlag);

/**
 * @fn int IMP_OSD_DestroyRgn_ISP(int chn,int handle)
 *
 * Destroy an ISP OSD region and release its associated rmem.
 *
 * @param[in] chn Sensor index for destroying the ISP OSD region. Callers must
 * enforce 0 <= chn < MAXSUPCHNMUN.
 * @param[in] handle ISP OSD region handle.
 *
 * @retval 0 success
 * @retval no-0 failure
 *
 * @remarks If the region is still visible, the API first
 * calls IMP_OSD_ShowRgn_ISP(chn, handle, 0), then destroys the region and
 * returns its node to the free list.
 *
 * @attention This interface is being deprecated. For this API,
 * an out-of-range handle returns 0 directly and may behave like a no-op.
 * @attention chn must satisfy 0 <= chn < MAXSUPCHNMUN; 4 or larger values
 * are outside the supported range.
 */
int IMP_OSD_DestroyRgn_ISP(int chn,int handle);

/**
 * @fn void IMP_OSD_Exit_ISP(void)
 *
 * Destroy ISP OSD resources.
 *
 * @retval void
 *
 * @remarks This exit flow is already integrated into @ref IMP_System_Exit , so
 * applications normally do not need to call it manually.
 *
 * @attention This interface is being deprecated. If resources have already been
 * destroyed, a later call has no additional effect.
 */
void IMP_OSD_Exit_ISP(void);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif
