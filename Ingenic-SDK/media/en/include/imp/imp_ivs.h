/*
 * IMP IVS header file.
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_H__
#define __IMP_IVS_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#include <imp/imp_common.h>

/**
 * @file
 * IMP IVS module
 */

#define IMP_IVS_DEFAULT_TIMEOUTMS		(-1)
/**
 * @defgroup IMP_IVS
 * @ingroup imp
 * @brief IVS intelligent analysis common API
 *
 * @section concept 1 Related concepts
 * IMP IVS's main goal is to provide users with a number of embedded intelligent analysis algorithm to SDK interface.
 *
 * @subsection IMPIVSInterface 1.1 IMPIVSInterface
 * IMPIVSInterface is the common algorithm interface, the Specific algorithm through the API of this interface and pass it to the IVS IMP to achieve the purpose of running the specific algorithm in SDK.
 *
 * An IVS channel runs an algorithm after the corresponding IMPIVSInterface is registered with the SDK.
 *
 * IMPIVSInterface member parameter is the init member parameter, it is a must to include int (*free_data)(void *data) member, and assigned to IMP_IVS_ReleaseDa in order to avoid a lock (out).
 *
 *
 * @section ivs_usage 2 Using method
 * Motion detection, as an example, reference: sample-move_c.c document.

 * Step.1 Init system,
	call sample_system_init() realized in examples. \n
 * All applications should be initialized only one time.

 * step.2 Init framesource,
	If it already exists, the API returns success and continues.
	if it is not created, call sample_framesource_init(IVS_FS_CHN, &fs_chn_attr)

 * step.3 Create IVS group \n
 * Multiple algorithm can be used to share a channel group, also can partly use the channel group     	reference:  sample_ivs_move_init() function.
 * @code
 * int sample_ivs_move_init(int grp_num)
 * {
 *  	int ret = 0;
 *
 *		ret = IMP_IVS_CreateGroup(grp_num);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_CreateGroup(%d) failed\n", grp_num);
 *			return -1;
 *		}
 *		return 0;
 * }
 * @endcode

 * step.4 Bind IVS group to Framesource group
 * @code
 *	IMPCell framesource_cell = {DEV_ID_FS, IVS_FS_CHN, 0};
 *	IMPCell ivs_cell = {DEV_ID_IVS, 0, 0};
 *	ret = IMP_System_Bind(&framesource_cell, &ivs_cell);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "Bind FrameSource channel%d and ivs0 failed\n", IVS_FS_CHN);
 *		return -1;
 *	}
 * @endcode

 * step.5 Enable Framesource and channel algorithm.
     Advice : ivs index is equal to ivs channel num in order to make it more convenient to use them.
 * @code
 *	IMP_FrameSource_SetFrameDepth(0, 0);
 *	ret = sample_framesource_streamon(IVS_FS_CHN);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "ImpStreamOn failed\n");
 *		return -1;
 *	}
 *	ret = sample_ivs_move_start(0, 0, &inteface);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "sample_ivs_move_start(0, 0) failed\n");
 *		return -1;
 *	}
 * @endcode
 *
 * step.6 Get algorithm result\n
 * Obtain the results and release the results must be strictly corresponding, can not be interrupted in the middle.
 * @code
 *	for (i = 0; i < NR_FRAMES_TO_IVS; i++) {
 *		ret = IMP_IVS_PollingResult(0, IMP_IVS_DEFAULT_TIMEOUTMS);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_PollingResult(%d, %d) failed\n", 0, IMP_IVS_DEFAULT_TIMEOUTMS);
 *			return -1;
 *		}
 *		ret = IMP_IVS_GetResult(0, (void **)&result);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_GetResult(%d) failed\n", 0);
 *			return -1;
 *		}
 *		IMP_LOG_INFO(TAG, "frame[%d], result->ret=%d\n", i, result->ret);
 *
 *		ret = IMP_IVS_ReleaseResult(0, (void *)result);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_ReleaseResult(%d) failed\n", 0);
 *			return -1;
 *		}
 *	}
 * @endcode
 *
 * step.7
 * @code
 * sample_ivs_move_stop(0, inteface);
 *	sample_framesource_streamoff(1);
 *	IMP_System_UnBind(&framesource_cell, &ivs_cell);
 *	sample_ivs_move_exit(0);
 *	sample_framesource_exit(IVS_FS_CHN);
 *	sample_system_exit();
 * @endcode
 * @{
 */

/**
 * IVS common interface
 */

typedef struct IMPIVSInterface IMPIVSInterface;

/**
 * IVS algorithm interface callback table.
 */
struct IMPIVSInterface {
	void  *param;												/**< Algorithm input parameter. param and paramSize must be NULL/0 together or valid together */
	int   paramSize;											/**< Parameter size in bytes */
	IMPPixelFormat pixfmt;										/**< Required input pixel format for the algorithm */
	int  (*init)(IMPIVSInterface *inf);							/**< Algorithm init callback, typically using param and paramSize */
	void (*exit)(IMPIVSInterface *inf);							/**< Algorithm exit callback used to release private resources */
	int  (*preProcessSync)(IMPIVSInterface *inf, IMPFrameInfo *frame);/**< Synchronous preprocess callback, executed in the video-link input thread. It must not block for long or wait for the same video link to advance. The SDK does not add an extra lock to frame, so IMP_IVS_ReleaseData is not needed here. At least one of preProcessSync or processAsync must be implemented. Return >=0 for success, <0 for error */
	int  (*processAsync)(IMPIVSInterface *inf, IMPFrameInfo *frame);/**< Asynchronous processing callback, executed in the IVS processing thread created for this channel. The SDK locks frame before calling it, so the algorithm must call IMP_IVS_ReleaseData(frame->virAddr) as soon as the frame is no longer needed. At least one of preProcessSync or processAsync must be implemented. Return 0 for a new result, 1 for skipped detection without updating the result, and -1 for error */
	int  (*getResult)(IMPIVSInterface *inf, void **result);		/**< Fetch algorithm result, executed synchronously in the user thread calling IMP_IVS_GetResult. Must be implemented if the channel uses IMP_IVS_GetResult */
	int  (*releaseResult)(IMPIVSInterface *inf, void *result);	/**< Release algorithm result, executed synchronously in the user thread calling IMP_IVS_ReleaseResult. Must be implemented if the channel uses IMP_IVS_ReleaseResult */
	int	 (*getParam)(IMPIVSInterface *inf, void *param);		/**< Get algorithm parameters. Implement this if the channel uses IMP_IVS_GetParam */
	int	 (*setParam)(IMPIVSInterface *inf, void *param);		/**< Algorithm-defined parameter-update callback. When parameters are updated through IMP_IVS_SetParam, the API does not call this callback directly; instead it copies the new values into the parameter buffer supplied at channel creation and lets the algorithm consume them later */
	int	 (*flushFrame)(IMPIVSInterface *inf);					/**< Flush every frame cached by processAsync; executed in the user thread calling IMP_IVS_StopRecvPic */
	void *priv;													/**< Private algorithm context for internal use only */
};

/**
 * Create IVS group
 *
 * @fn int IMP_IVS_CreateGroup(int GrpNum);
 *
 * @param[in] GrpNum IVS group number
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark Recreating the same group currently still succeeds; the first successful create also allocates a shared frame cache.
 * @attention Callers must enforce 0 <= GrpNum < NR_MAX_IVS_GROUPS; values
 * equal to or above the boundary are outside the valid input range.
 */
int IMP_IVS_CreateGroup(int GrpNum);

/**
 * Destroy IVS group
 *
 * @fn int IMP_IVS_DestroyGroup(int GrpNum);
 *
 * @param[in] GrpNum IVS group number
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark Destroying an already-destroyed group currently still returns success; destroy also frees the corresponding shared frame cache.
 * @attention Callers must enforce 0 <= GrpNum < NR_MAX_IVS_GROUPS. The
 * current implementation checks GrpNum > NR_MAX_IVS_GROUPS, so it does not
 * safely reject GrpNum == NR_MAX_IVS_GROUPS.
 */
int IMP_IVS_DestroyGroup(int GrpNum);
/**
 * Create IVS channel to one algorithm entity.
 *
 * @fn int IMP_IVS_CreateChn(int ChnNum, IMPIVSInterface *handler);
 *
 * @param[in] ChnNum 	IVS channel number, advice being equal to algorithm index
 *
 * @param[in] handler 	IVS algorithm handler, an entity of one algorithm interface.
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark On success, the API prepares synchronization resources and starts the processing thread. If the algorithm initialization callback exists and returns failure, channel creation fails.
 * @attention A typical IVS sequence is: @ref IMP_IVS_CreateGroup -> @ref IMP_IVS_CreateChn ->
 * @ref IMP_IVS_RegisterChn -> @ref IMP_System_Bind -> @ref IMP_IVS_StartRecvPic ->
 * @ref IMP_IVS_PollingResult / @ref IMP_IVS_GetResult / @ref IMP_IVS_ReleaseResult ->
 * @ref IMP_IVS_StopRecvPic -> @ref IMP_System_UnBind -> @ref IMP_IVS_UnRegisterChn ->
 * @ref IMP_IVS_DestroyChn -> @ref IMP_IVS_DestroyGroup.
 * @attention The algorithm parameter pointer and parameter size must match. At least one of preProcessSync or processAsync must be implemented. If the result path is used, getResult and releaseResult must also be implemented.
 * @attention Callers must enforce 0 <= ChnNum < NR_MAX_IVS_CHANNEL; values
 * equal to or above the boundary are outside the valid input range.
 * @attention The SDK stores only the handler pointer and does not copy the
 * structure. Keep handler and its param buffer valid from successful
 * CreateChn until DestroyChn completes.
 */
int IMP_IVS_CreateChn(int ChnNum, IMPIVSInterface *handler);

/**
 * Destroy IVS channel.
 *
 * @fn int IMP_IVS_DestroyChn(int ChnNum);
 *
 * @param[in] ChnNum ivs channel number
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark The API directly cancels/joins the processing thread and then calls the algorithm exit callback to release algorithm-owned resources.
 * @attention The usual teardown order is @ref IMP_IVS_StopRecvPic, upstream
 * unbind, @ref IMP_IVS_UnRegisterChn, and then channel destruction. Do not destroy
 * a channel while receive/processing threads may still deliver results.
 * @attention Stop receiving pictures and unregister the channel first whenever possible, so the algorithm is not destroyed while it still owns cached frames or result objects.
 * @attention Do not destroy a channel while it still has frames locked by
 * processAsync without IMP_IVS_ReleaseData, or results obtained without
 * IMP_IVS_ReleaseResult.
 * @attention Destroy only channels that were successfully created by
 * @ref IMP_IVS_CreateChn and have not already been destroyed.
 */
int IMP_IVS_DestroyChn(int ChnNum);

/**
 * Register one ivs channel to an ivs group
 *
 * @fn int IMP_IVS_RegisterChn(int GrpNum, int ChnNum);
 *
 * @param[in] GrpNum IVS group number
 *
 * @param[in] ChnNum IVS channel number
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks Registers ChnNum to GrpNum.
 * @remarks The API records the channel's group number, and re-registering an
 * already registered channel replaces the stored group number.
 * @attention Create both the target group and target channel successfully before
 * calling this API. Do not move a running registered channel to another group.
 * @attention Do not re-register a channel after @ref IMP_IVS_StartRecvPic. Stop
 * receiving and unbind first if the group has to change.
 * @attention GrpNum and ChnNum must both be below their corresponding
 * NR_MAX_IVS_* boundary values.
 */
int IMP_IVS_RegisterChn(int GrpNum, int ChnNum);

/**
 * Unregister one ivs channel from its registered ivs group
 *
 * @fn int IMP_IVS_UnRegisterChn(int ChnNum);
 *
 * @param[in] ChnNum IVS channel number
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark The API clears only the stored group_index; it does not stop the algorithm thread or release cached frames.
 * @attention Call @ref IMP_IVS_StopRecvPic and remove the @ref IMP_System_Bind
 * relationship before unregistering. Unregistering alone does not stop upstream
 * frame delivery and does not reclaim unreleased result objects.
 * @attention Callers must enforce 0 <= ChnNum < NR_MAX_IVS_CHANNEL; values
 * equal to or above the boundary are outside the valid input range.
 */
int IMP_IVS_UnRegisterChn(int ChnNum);

/**
 * Channel starts receiving picture(s)
 *
 * @fn int IMP_IVS_StartRecvPic(int ChnNum);
 *
 * @param[in] ChnNum ivs channel number
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks ChnNum starts receiving pictures.
 * @remarks The API only marks the channel as receiving pictures; repeated calls still return success, and it does not additionally verify that the channel has already been registered to a group.
 * @attention Create the group, create the channel, register the channel, and bind
 * the upstream module with @ref IMP_System_Bind before calling this API. Otherwise
 * the channel can be marked as receiving while no valid image input exists.
 * @attention After Start, do not modify handler, algorithm parameter buffers, or
 * bindings. Stop first and release outstanding results before changing them.
 * @attention Callers must enforce 0 <= ChnNum < NR_MAX_IVS_CHANNEL; values
 * equal to or above the boundary are outside the valid input range.
 */
int IMP_IVS_StartRecvPic(int ChnNum);

/**
 * Channel stops receiving picture(s)
 *
 * @fn int IMP_IVS_StopRecvPic(int ChnNum);
 *
 * @param[in] ChnNum ivs channel number
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks ChnNum stops receiving pictures.
 * @remarks If the algorithm implements flushFrame, the API tries to wait for a
 * sync point and call it to release frames cached by processAsync; it waits
 * for about 1 second at most and then returns on timeout.
 * @attention Stop only prevents later input. It does not release result objects that
 * have already been returned through @ref IMP_IVS_GetResult; finish every
 * Get/Release pair before unregistering or destroying the channel.
 * @attention Callers must enforce 0 <= ChnNum < NR_MAX_IVS_CHANNEL; values
 * equal to or above the boundary are outside the valid input range.
 */
int IMP_IVS_StopRecvPic(int ChnNum);

/**
 * Whether the blocking judge can or can not get the result of IVS function
 *
 * @fn int IMP_IVS_PollingResult(int ChnNum, int timeoutMs);
 *
 * @param[in] ChnNum 	ivs channel number
 * @param[in] timeoutMs max wait time, unit: ms; IMP_IVS_DEFAULT_TIMEOUTMS: internal default wait time, 0: no wait, >0: user-defined wait time, <0: the API waits about 10 seconds rather than forever
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark Polling succeeds only when the channel has produced a new result, which corresponds to processAsync returning 0.
 * @remark timeoutMs == 0 tries once; timeoutMs > 0 uses a relative
 * millisecond timeout; timeoutMs < 0 waits about 10 seconds and is not an
 * infinite wait.
 * @attention Start picture receiving for the channel before polling. After this API
 * returns success, normally call @ref IMP_IVS_GetResult to fetch the result.
 * @attention A successful return consumes one result signal. Serialize the
 * Polling/Get/Release flow for the same channel at the caller side.
 * @attention If @ref IMP_IVS_GetResult is not called after a successful poll, that
 * result signal has still been consumed; the next poll waits for a new result.
 */
int IMP_IVS_PollingResult(int ChnNum, int timeoutMs);

/**
 * Get IVS algorithm check result
 *
 * @fn int IMP_IVS_GetResult(int ChnNum, void **result);
 *
 * @param[in] ChnNum 	IVS channel number
 * @param[out] result 	Result pointer produced by the algorithm registered to ChnNum. The caller does not need to allocate storage.
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks According to different functions of IVS binding channel, the output might be different (corresponding results).
 * @attention Call this only after IMP_IVS_PollingResult succeeds, and only when the algorithm implements getResult.
 * @attention result must be a valid output pointer. Result ownership is
 * defined by the algorithm callback; release it with IMP_IVS_ReleaseResult on
 * the same channel after use.
 * @attention Do not release a result on a different channel, and do not continue
 * using an acquired but unreleased result pointer after @ref IMP_IVS_StopRecvPic or
 * @ref IMP_IVS_DestroyChn.
 */
int IMP_IVS_GetResult(int ChnNum, void **result);

/**
 * Release IVS algorithm check result
 *
 * @fn int IMP_IVS_ReleaseResult(int ChnNum, void *result);
 *
 * @param[in] ChnNum IVS channel number
 *
 * @param[in] result the original result pointer returned by IMP_IVS_GetResult
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks According to different functions of IVS binding channel, it might Release different result resource for its output.
 * @attention This must be paired with IMP_IVS_GetResult, and the algorithm must implement releaseResult.
 * @attention Release each result pointer exactly once. After release, caller code
 * must not dereference the pointer again.
 */
int IMP_IVS_ReleaseResult(int ChnNum, void *result);

/**
 * Release IVS function to calculate the resources result
 *
 * @fn int IMP_IVS_ReleaseData(void *virAddr);
 *
 * @param[in] virAddr virtual address of the frame to unlock, usually frame->virAddr
 *
 * @retval 0 success
 * @retval -1 failed
 * @remarks This API must be used to unlock frames passed to processAsync; otherwise the channel can deadlock.
 * @attention Use it only for frame addresses passed to processAsync, not for
 * result pointers returned by IMP_IVS_GetResult. Call it at most once for the
 * same frame->virAddr; if processAsync caches a frame, the algorithm must
 * unlock it when the cache is released.
 */
int IMP_IVS_ReleaseData(void *virAddr);

/**
 * Get the algorithm parameter held by the channel indexed by ChnNum
 *
 * @fn int IMP_IVS_GetParam(int chnNum, void *param);
 *
 * @param[in] chnNum 	IVS channel number
 * @param[out] param 	buffer that receives the algorithm parameters.
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark The API depends on the algorithm's getParam callback; if it is not implemented, the call fails.
 * @attention param must point to a valid caller-provided output buffer; its
 * size and layout are defined by the algorithm callback.
 */
int IMP_IVS_GetParam(int chnNum, void *param);

/**
 * Set the algorithm parameter held by the channel indexed by ChnNum
 *
 * @fn int IMP_IVS_SetParam(int chnNum, void *param);
 *
 * @param[in] chnNum 	IVS channel number
 * @param[in] param 	algorithm parameter pointer.
 *
 * @retval 0 success
 * @retval -1 failed
 *
 * @remark The API copies param into the parameter buffer supplied at channel creation, using the configured parameter size, and marks the update as pending instead of applying it immediately in this API call.
 * @attention param must not be NULL, and its layout must match the parameter buffer supplied when the channel was created.
 * @attention Parameter data is saved only when the channel was created with a
 * non-NULL handler->param buffer and paramSize > 0.
 */
int IMP_IVS_SetParam(int chnNum, void *param);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_IVS_H__ */
