/*
 * IMP IVS Move func header file.
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_BASE_MOVE_H__
#define __IMP_IVS_BASE_MOVE_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#define IMP_IVS_MOVE_MAX_ROI_CNT		52

#include <imp/imp_ivs.h>

/**
 * @file
 * IMP IVS Motion detection module
 */
/**
 * @defgroup MoveDetection
 * @ingroup IMP_IVS
 * @brief motion detection interface
 * @{
*/


/**
 * Base motion-detection algorithm input parameter structure
 */
typedef struct {
	int             skipFrameCnt;                      /**< Number of frames skipped between detections. It must be >= 0, and the effective interval is skipFrameCnt + 1 */
	int             referenceNum;                      /**< Distance to the reference frame relative to the current frame. It must be > 0 */
	int             sadMode;                           /**< SAD mode. The API supports 0 only, which outputs one result byte per 8x8 block */
	int             sense;                             /**< Detection sensitivity in the 0-3 range. Larger values mean higher sensitivity */
	IMPFrameInfo    frameInfo;                         /**< Frame information. Only width and height need to be assigned */

} IMP_IVS_BaseMoveParam;

/**
 * Base motion-detection algorithm output parameter structure
 */
typedef struct {
	int ret;										/**< Detection return code */
	uint8_t* data;								/**< Output result-map buffer owned by the algorithm; callers must not free it, and the contents may be overwritten when the same result slot is reused */
	int datalen;								/**< Byte length of data; in the current 8x8 mode, each 8x8 block contributes one byte */
	int64_t timeStamp;	/**< Frame timestamp in us, copied from the input frame */
} IMP_IVS_BaseMoveOutput;

/**
 * Create motion detection interface
 *
 * @fn IMPIVSInterface *IMP_IVS_CreateBaseMoveInterface(IMP_IVS_BaseMoveParam *param);
 *
 * @param[in] param motion detection algorithm input parameter structure
 *
 * @retval not NULL success, returns the motion detection interface handler pointer
 * @retval NULL failed
 *
 * @remark The interface copies param and fixes the input pixel format to PIX_FMT_NV12.
 * After the IVS channel is initialized, the algorithm keeps 6 internal result
 * slots. Each slot's data buffer is allocated as
 * frameInfo.width * frameInfo.height / 64; IMP_IVS_GetResult returns an
 * internal result pointer, and IMP_IVS_ReleaseResult currently releases no
 * extra resource for this algorithm.
 *
 * @attention param must not be NULL because the API dereferences it directly.
 * skipFrameCnt must be >= 0, referenceNum must be > 0, sadMode currently
 * supports 0 only, and sense supports 0-3. The API also rounds
 * param->frameInfo.height upward to a multiple of 16 and writes the aligned
 * value back into param before copying it. Save the original height first if
 * the caller still needs it unchanged.
 */

IMPIVSInterface *IMP_IVS_CreateBaseMoveInterface(IMP_IVS_BaseMoveParam *param);
/**
 * Destroy move detection interface
 *
 * @fn void IMP_IVS_DestroyBaseMoveInterface(IMPIVSInterface *baseMoveInterface);
 *
 * @param[in] baseMoveInterface motion detection interface handler pointer
 *
 * @retval no return
 *
 * @attention Destroy the interface only after no IVS channel is still using it. The API frees the interface object itself only.
 * @attention The usual order is @ref IMP_IVS_StopRecvPic, release all results,
 * @ref IMP_IVS_UnRegisterChn, @ref IMP_IVS_DestroyChn, then this API. After destroy,
 * baseMoveInterface and its param pointer are invalid.
 */
void IMP_IVS_DestroyBaseMoveInterface(IMPIVSInterface *baseMoveInterface);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
#endif /* __IMP_IVS_BASE_MOVE_H__ */
