/*
 * IMP IVS Move func header file.
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_MOVE_H__
#define __IMP_IVS_MOVE_H__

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
 * Motion detection algorithm input parameter structure
 */
typedef struct {
	int				sense[IMP_IVS_MOVE_MAX_ROI_CNT];	/**< Per-ROI sensitivity. During creation, the API effectively uses values in the 0-4 range; larger values mean higher sensitivity */
	int				skipFrameCnt;					/**< Number of frames skipped between detections; 0 means every frame is processed */
	IMPFrameInfo	frameInfo;						/**< Frame size information. Only width and height need to be assigned; the algorithm models the frame at half resolution */
	IMPRect			roiRect[IMP_IVS_MOVE_MAX_ROI_CNT];	/**< ROI coordinates to be checked. The API clips them to the frameInfo bounds */
	int				roiRectCnt;						/**< Number of active ROIs, in the range [0, IMP_IVS_MOVE_MAX_ROI_CNT]. Only the first roiRectCnt entries are used, and 0 disables detection */
} IMP_IVS_MoveParam;

/**
 * Motion detection algorithm output parameter structure
 */
typedef struct {
	int retRoi[IMP_IVS_MOVE_MAX_ROI_CNT];				/**< Motion result for each ROI. Only the first roiRectCnt entries are meaningful; 0 means no motion and 1 means motion detected */
} IMP_IVS_MoveOutput;

/**
 * Create motion detection interface
 *
 * @fn IMPIVSInterface *IMP_IVS_CreateMoveInterface(IMP_IVS_MoveParam *param);
 *
 * @param[in] param motion detection algorithm input parameter structure
 *
 * @retval not NULL success, returns the motion detection interface handler pointer
 * @retval NULL failed
 *
 * @remark The interface copies param and fixes the input pixel format to PIX_FMT_NV12.
 * After the IVS channel is initialized, the algorithm keeps 6 internal result
 * slots; IMP_IVS_GetResult returns a pointer to one of those slots, and
 * IMP_IVS_ReleaseResult currently releases no extra resource for this
 * algorithm.
 *
 * @attention param must not be NULL because the API dereferences it directly.
 * roiRectCnt is clipped to [0, IMP_IVS_MOVE_MAX_ROI_CNT]; during creation
 * sense values are clipped to 0-4. The API also rounds
 * param->frameInfo.height upward to a multiple of 16 and writes the aligned
 * value back into param before copying it. Save the original height first if
 * the caller still needs it unchanged.
 */
IMPIVSInterface *IMP_IVS_CreateMoveInterface(IMP_IVS_MoveParam *param);

/**
 * Destroy move detection interface
 *
 * @fn void IMP_IVS_DestroyMoveInterface(IMPIVSInterface *moveInterface);
 *
 * @param[in] moveInterface motion detection interface handler pointer
 *
 * @retval no return
 *
 * @attention Destroy the interface only after no IVS channel is still using it. The API frees the interface object itself only.
 * @attention The usual order is @ref IMP_IVS_StopRecvPic, release all results,
 * @ref IMP_IVS_UnRegisterChn, @ref IMP_IVS_DestroyChn, then this API. After destroy,
 * moveInterface and its param pointer are invalid.
 */
void IMP_IVS_DestroyMoveInterface(IMPIVSInterface *moveInterface);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
#endif /* __IMP_IVS_MOVE_H__ */
