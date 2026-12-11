/*
 * IMP FrameSource header file.
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_FRAMESOURCE_H__
#define __IMP_FRAMESOURCE_H__

#include "imp_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * The header file of FrameSource
 */

/**
 * @defgroup IMP_FrameSource
 * @ingroup imp
 * @brief FrameSource provides IMP video frames and configures resolution, crop, scale, pixel format, frame rate, and back-end noise reduction.
 *
 * FrameSource manages video data flow and provides frames to downstream modules.
 *
 * FrameSource data flow is shown below:
 * @image html framesource.png
 * FrameSource has three outputs that can be used for encoding:
 * *Channel 0: Ultra-clear video stream
 * *Channel 1: High-clear video stream or IVS input
 * *Channel 2: Standard-clear video stream or JPEG snapshot input
 *
 * See the sample programs for usage examples.
 * @{
 */

/**
* Define return value
*/
enum
{
	IMP_OK_FS_ALL 					= 0x0 , 		/* Normal operation */
	/* FrameSource */
	IMP_ERR_FS_CHNID 				= 0x80010001,	/* The channel ID exceeds the legal range */
	IMP_ERR_FS_PARAM 				= 0x80010002,	/* Parameter out of legal range */
	IMP_ERR_FS_EXIST 				= 0x80010004,	/* Attempt to apply for or create an existing device, channel or resource */
	IMP_ERR_FS_UNEXIST 				= 0x80010008,	/* Attempt to use or destroy non-existent equipment, channels or resources */
	IMP_ERR_FS_NULL_PTR 			= 0x80010010,	/* Null pointer in function parameter */
	IMP_ERR_FS_NOT_CONFIG 			= 0x80010020,	/* Not configured before use */
	IMP_ERR_FS_NOT_SUPPORT 			= 0x80010040,	/* Unsupported parameters or functions */
	IMP_ERR_FS_PERM 				= 0x80010080,	/* operation not permitted */
	IMP_ERR_FS_NOMEM 				= 0x80010100,	/* Failed to allocate memory */
	IMP_ERR_FS_NOBUF 				= 0x80010200,	/* Failed to allocate buffer */
	IMP_ERR_FS_BUF_EMPTY 			= 0x80010400,	/* No data in buffer */
	IMP_ERR_FS_BUF_FULL 			= 0x80010800,	/* The buffer is full */
	IMP_ERR_FS_SYS_NOTREADY			= 0x80011000,	/* The system is not initialized or the corresponding module is not loaded */
	IMP_ERR_FS_OVERTIME				= 0x80012000,	/* Wait timeout */
	IMP_ERR_FS_RESOURCE_REQUEST		= 0x80014000,	/* Resource request failed */
};

/**
* The structure of cropping operation
*/
typedef struct {
	int enable;		/**< Crop enable: 0 disables, non-zero enables; keep the remaining fields 0 when disabled */
	int left;		/**< Crop-window top-left X coordinate in pixels; use a non-negative value when enabled */
	int top;		/**< Crop-window top-left Y coordinate in pixels; use a non-negative value when enabled */
	int width;		/**< Crop-window width in pixels; must be positive and within the input width when enabled */
	int height;		/**< Crop-window height in pixels; must be positive and within the input height when enabled */
} IMPFSChnCrop;

/**
* The structure of scaling operation
*/
typedef struct {
	int enable;		/**< Scale enable: 0 disables, non-zero enables; keep the remaining fields 0 when disabled */
	int outwidth;		/**< Scaled output width in pixels; must be positive when enabled */
	int outheight;		/**< Scaled output height in pixels; must be positive when enabled */
} IMPFSChnScaler;

/**
 * FrameSource channel type.
 */
typedef enum {
	FS_PHY_CHANNEL,			/**< physics frame channel */
	FS_EXT_CHANNEL,			/**< virtual frame channel */
	FS_INJ_CHANNEL,         /**< injection frame channel */
} IMPFSChnType;
/** @attention Channel 0 must use FS_PHY_CHANNEL; support for other channel types also depends on the create API and the active pipeline. */

/**
* Channel FIFO Type
*/
typedef enum {
	FIFO_CACHE_PRIORITY = 0,	/**< Cache data before output */
	FIFO_DATA_PRIORITY,			/**< FIFO output data first, then caches */
} IMPFSChnFifoType;
/** @attention IMPFSChnFifoAttr::type must use only the values defined above. */

/**
* The structure of FIFO Channel's attributes
*/
typedef struct {
	int maxdepth;				/**< FIFO maximum depth in frames, range [0, NR_MAX_FRAME_DELAY] */
	IMPFSChnFifoType type;		/**< Channel FIFO type; pass only values defined by IMPFSChnFifoType */
} IMPFSChnFifoAttr;

/**
  * I2DAttr
 */
 typedef struct i2dattr{
     int i2d_enable;            /**< master I2D switch; other fields are ignored when disabled */
     int flip_enable;           /**< vertical flip enable; mutually exclusive with mirr_enable and rotate_enable; 0 disables, non-zero enables */
     int mirr_enable;           /**< horizontal mirror enable; mutually exclusive with flip_enable and rotate_enable; 0 disables, non-zero enables */
     int rotate_enable;         /**< rotation enable; mutually exclusive with flip_enable and mirr_enable; 0 disables, non-zero enables */
     int rotate_angle;          /**< rotation angle; 0/90/180/270 take effect, and other values are treated as 0 by the API */
 }IMPFSI2DAttr;


/**
 * The structure of frame channel's attributes
 */
typedef struct {
    IMPFSI2DAttr i2dattr;       /**< I2D rotate/flip attributes; only one mode can be enabled at a time */
	int picWidth;				/**< output image width in pixels; CreateChn requires 16-byte alignment, SetChnAttr requires at least 8-byte alignment for non-RAW formats */
	int picHeight;				/**< output image height in pixels; should be positive, and some returned frame heights may be padded to a 16-line boundary */
	IMPPixelFormat pixFmt;		/**< output image format; physical channels do not support PIX_FMT_HSV/PIX_FMT_BGRA, and RAW dimensions may be returned by the driver */
	IMPFSChnCrop crop;			/**< back-end crop attributes in pixels; the SDK mainly passes these values to the driver, so callers must keep the window valid */
	IMPFSChnScaler scaler;			/**< scaling attributes in pixels; the SDK mainly passes these values to the driver, so callers must keep the size valid */
	int outFrmRateNum;			/**< output frame-rate numerator; use it with the denominator to form a valid frame rate, currently mainly cached/passed through */
	int outFrmRateDen;			/**< output frame-rate denominator; should be greater than 0, currently mainly cached/passed through */
	int nrVBs;				/**< number of video buffers; must be greater than 0, and must match reserved cmdline buffers when zeratul configuration is present */
	IMPFSChnType type;			/**< frame channel type; channel 0 must be FS_PHY_CHANNEL */
	IMPFSChnCrop fcrop;			/**< front-end crop attributes, applied before crop/scaler, in pixels; currently mainly passed to the driver */
	int mirr_enable;			/**< frame-format mirror attribute, different from I2D mirror; 0 disables, non-zero enables */
} IMPFSChnAttr;
/** @attention For a new IMPFSChnAttr, zero-initialize the structure first, then explicitly fill size, format, frame rate, buffer count, and channel type. SetChnAttr overwrites the SDK-side cached attribute as a whole; use Get-modify-Set for partial updates. */

/**
 * FrameSource YUV frame width/height alignment granularity.
 */
typedef enum {
	FRAME_ALIGN_8BYTE,	/**< Align to 8 bytes */
	FRAME_ALIGN_16BYTE,	/**< Align to 16 bytes */
	FRAME_ALIGN_32BYTE,	/**< Align to 32 bytes */
} FSChannelYuvAlign;
/** @attention w/h should use only the values defined above. */

/**
 * YUV width/height alignment granularity.
 */
struct yuvaliparm{
	FSChannelYuvAlign w;	/**< Alignment granularity for frame width; pass only values defined by FSChannelYuvAlign */
	FSChannelYuvAlign h;	/**< Alignment granularity for frame height; pass only values defined by FSChannelYuvAlign */
};

/**
 * Custom YUV frame alignment configuration.
 */
typedef struct {
	int32_t enable;		/**< 0 keeps the SDK default alignment path; non-zero applies the custom width/height alignment in param */
	struct yuvaliparm param;	/**< Custom width/height alignment settings */
} IMPFrameAlign;
/** @attention IMP_FrameSource_SetYuvAlign copies this structure as a whole into the SDK cache. Zero-initialize new configurations and fill param only when enable != 0. */

/**
 * Online shared-buffer configuration for sub-streams.
 */
typedef struct {
	int enable;			/**< 0 disables substream online-share mode; non-zero enables it */
	int max_width;		/**< Maximum width of the channel group; channels in the same group must match */
	int sub_mem_line;	/**< Shared-buffer line count; must be aligned to 16 and at least group max height + 2 */
} IMPFSSubStreamAttr;
/** @attention This is valid only for sub-stream channels where chnNum % 3 != 0; the channel must already be created and not yet enabled when the API is called. */

/**
* @fn int IMP_FrameSource_GetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr)
*
* get I2d attr
*
* @param[in] chnNum Channel ID whose cached I2D attributes are queried
* @param[out] pI2dAttr Destination buffer for the current I2D configuration
*
* @retval 0
* @retval Non-zero Failure, error code returned.
*
* @remark The returned I2D attributes follow the mutual-exclusion rule:
* only one of flip, mirror, or rotate can be enabled at a time. The API does not perform extra
* validation for rotate_angle at set time; values other than 0/90/180/270 are treated as 0 when executed.
*
* @attention Call this after IMP_System_Init; it reads the SDK-side cached channel attributes rather than forcing a hardware refresh.
*/
int IMP_FrameSource_GetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr);

/**
* @fn int IMP_FrameSource_SetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr)
*
* set I2d attr
*
* @param[in] chnNum Channel ID whose I2D behavior is configured
* @param[in] pI2dAttr Requested I2D configuration for flip, mirror, or rotate
*
* @retval 0
* @retval Non-zero Failure, error code returned.
*
* @remark Configure I2D attributes for flip, mirror, or rotate.
* Only one of flip_enable, mirr_enable, and rotate_enable should be enabled at a
* time. Use 0/90/180/270 for rotate_angle; other values are treated as 0 when
* executed. The other fields are ignored when i2d_enable is 0.
*
* @attention Set this before enabling the channel if the first produced frames must already use the new transform.
*/
int IMP_FrameSource_SetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr);

/**
 * @fn int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * Create a frame channel
 *
 * @param[in] chnNum Id of frame channel
 * @param[in] chnAttr  the pointer of the frame channel's attribute
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Create a channel that provides frames to downstream modules. Configurable attributes include width, height, pixel format, output frame rate, buffer count, crop, and scale.
 * @remark Channel 0 must use FS_PHY_CHANNEL; other valid channel types depend on the selected channel and pipeline mode.
 * @attention Call this only after IMP_System_Init succeeds. The current
 * implementation directly accesses global FrameSource state and does not
 * guarantee a recoverable error when the system has not been initialized.
 * @attention chnAttr must be valid, and picWidth must be 16-byte aligned.
 * Later updates through @ref IMP_FrameSource_SetChnAttr require at least 8-byte
 * alignment for picWidth. Channel 0 must be configured as FS_PHY_CHANNEL.
 * Create the channel before enabling it or binding it into a running pipeline. A
 * typical order is IMP_FrameSource_CreateChn -> optional
 * IMP_FrameSource_SetChnAttr/IMP_FrameSource_SetChnAttr_Expand/IMP_FrameSource_SetFrameDepth ->
 * IMP_System_Bind -> IMP_FrameSource_EnableChn.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS. This API
 * checks both negative values and the upper bound, but some other APIs in this
 * header currently check only the upper bound.
 */

int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_DestroyChn(int chnNum)
 *
 * Destroy the selected frame channel.
 *
 * @param[in] chnNum Id of frame channel
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark the function will free some resources of the frame channel.
 *
 * @attention If the channel has been enabled with IMP_FrameSource_EnableChn, disable it with IMP_FrameSource_DisableChn before calling this API.
 * Also make sure every frame returned by IMP_FrameSource_GetFrame or
 * IMP_FrameSource_GetFrameEx has been released.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS; the current
 * implementation checks only the upper bound, so a negative channel ID can cause
 * invalid array access.
 */
int IMP_FrameSource_DestroyChn(int chnNum);

/**
 * @fn int IMP_FrameSource_EnableChn(int chnNum)
 *
 * Enable the selected frame channel.
 *
 * @param[in] chnNum Id of frame channel
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Apply the previously configured channel format, buffer layout, and optional FIFO settings, then start frame delivery to downstream modules.
 *
 * @attention Before calling the function, the frame channel must already exist and the upstream sensor/ISP path should be ready to output frames.
 * Runtime resources are created from the attributes configured earlier by APIs
 * such as SetChnAttr, SetChnFifoAttr, SetPool, and SetChnAttr_Expand.
 * @attention Prefer enabling the FrameSource channel after IMP_System_Bind has
 * been completed, so the running data path does not need to be changed after
 * startup. The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS; the current
 * implementation checks only the upper bound.
 */
int IMP_FrameSource_EnableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_DisableChn(int chnNum)
 *
 * Disable the selected frame channel.
 *
 * @param[in] chnNum Id of frame channel
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Stop frame streaming, flush pending buffers, and release the runtime resources allocated by IMP_FrameSource_EnableChn.
 *
 * @attention Call this only for a running channel. Any frame obtained from
 * IMP_FrameSource_GetFrame or IMP_FrameSource_GetFrameEx must be released by
 * the matching Release API before disabling the channel; do not use old frame
 * pointers after the channel is disabled.
 * @attention After disabling the channel, call IMP_System_UnBind and
 * IMP_FrameSource_DestroyChn. The caller must enforce
 * 0 <= chnNum < NR_MAX_FS_CHNS; the current implementation checks only the
 * upper bound.
 */
int IMP_FrameSource_DisableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_SetIvdcMemLine(int ivdc_mem_line)
 *
 * Set the size of ivdc_mem_line for single sensor ivdc mode, this parameter affects memory usage
 *
 * @param[in] ivdc_mem_line The larger the parameter value, the more memory is used, and the more stable the encoding becomes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Configure the line count used by the single-sensor IVDC direct path. A larger value consumes more memory but leaves more buffering headroom for the encoder.
 *
 * @attention Call this after IMP_System_Init and before channel 0 IMP_FrameSource_EnableChn; the current implementation returns an error once channel 0 is running.
 * @attention Only single-sensor IVDC direct mode is supported (the current implementation requires direct_mode == 1); valid ivdc_mem_line range is 0~6480.
 */
int IMP_FrameSource_SetIvdcMemLine(int ivdc_mem_line);

/**
 * @fn int IMP_FrameSource_GetChnAttr(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * Obtains the frame channel attribute.
 *
 * @param[in] chnNum Id of frame channel
 *
 * @param[out] chnAttr Pointer of the channel's attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The returned attribute block contains the SDK-side channel configuration, including output size, pixel format, frame rate, buffer count, crop, scale, and I2D settings.
 *
 * @attention chnAttr must not be NULL. After a channel is enabled, some fields may already reflect driver-normalized values such as the actual format or dimensions accepted by the pipeline.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetChnAttr(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr)
 *
 * Sets the frame channel attribute.
 *
 * @param[in] chnNum Id of frame channel
 *
 * @param[in] chnAttr Pointer of the channel's attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Update the SDK-side channel configuration, including output size, pixel format, frame rate, buffer count, crop, scale, and I2D settings.
 *
 * @attention chnAttr must not be NULL. For non-RAW formats, picWidth must be
 * at least 8-byte aligned, and channel 0 must remain FS_PHY_CHANNEL. Apply this
 * before IMP_FrameSource_EnableChn; the API overwrites the SDK-side channel
 * attribute as a whole, so use Get-modify-Set when only one field should change.
 * Runtime changes may still be normalized by the driver when streaming starts.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_SetFrameDepthCopyType(int chnNum, int b_nocopy_depth)
 *
 * Set whether to copy mode to obtain images
 *
 * @param[in] chnNum  Id of frame channel
 * @param[in] b_nocopy_depth  Copy mode or not
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark b_nocopy_depth equal to 0 keeps copy-out depth buffers, while a non-zero value enables the no-copy depth path. When no-copy depth is enabled and a non-zero depth is later requested, the SDK expands the effective depth to the channel buffer count.
 *
 * @attention Switch this mode only while the current frame depth is 0. To return from no-copy mode to copy mode, first set the frame depth back to 0.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetFrameDepthCopyType(int chnNum, int b_nocopy_depth);

/**
 * @fn IMP_FrameSource_SetFrameDepth(int chnNum, int depth)
 *
 * Sets the maximum space(depth) for the images
 *
 * @param[in] chnNum  Id of frame channel
 * @param[in] depth  the maximum space(depth) for the images of the Frame channel.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark
 *
 * 1. This interface sets the frame-cache depth of a channel. A positive depth allows the caller to access that number of cached video frames.
 *
 * 2. A depth of 0 disables channel frame caching; this is also the default value.
 *
 * 3. The system replaces the oldest cached frame first, so later acquisitions receive the newest available frames.
 *
 * 4. If no free cache slot is available, the system stops caching new frames until cached frames are released.
 *
 * 5. The cache keeps the most recent frames; slow acquisition may result in non-consecutive frames.
 *
 * 6. The call position is not otherwise restricted, but the depth can be configured only once for a channel.
 *
 * @attention A positive depth must be set after IMP_FrameSource_EnableChn.
 * depth == 0 disables and frees the depth cache. The current implementation
 * supports only 0 -> positive or positive -> 0 transitions; it does not directly
 * change one positive depth to another positive depth.
 * @attention The caller must enforce 0 <= depth <= NR_MAX_FS_DEPTH and
 * 0 <= chnNum < NR_MAX_FS_CHNS; values outside these ranges are invalid input.
 */
int IMP_FrameSource_SetFrameDepth(int chnNum, int depth);

/**
 * @fn IMP_FrameSource_GetFrameDepth(int chnNum, int *depth);
 *
 * Obtains the depth of Frame FIFO.
 *
 * @param[in] chnNum  Id of frame channel
 * @param[out] depth  Pointer of the depth value.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Read back the currently active frame-cache depth for this channel.
 *
 * @attention depth must not be NULL. If no-copy depth is enabled, the reported non-zero value may match the channel buffer count selected internally by the SDK.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetFrameDepth(int chnNum, int *depth);

/**
 * @fn IMP_FrameSource_GetFrame(int chnNum, IMPFrameInfo **frame);
 *
 * Obtained image.
 *
 * @param[in] chnNum  Id of frame channel
 * @param[out] frame  Pointer of the frame information.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark
 *
 * 1. This interface returns video image information for the specified channel, including width, height, pixel format, timestamp, and the start address of the image data.
 *
 * 2.The returned frame points to an SDK-owned buffer and must be released by calling IMP_FrameSource_ReleaseFrame with the same chnNum.
 *
 * 3.phyAddr, virAddr, direct_phyAddr, pool, and priv inside IMPFrameInfo are valid only before release; priv is internal metadata and must not be accessed by applications.
 *
 * 4.IMPFrameInfo::timeStamp is in us.
 *
 * 5.This interface is valid only after the channel has been enabled.
 *
 * 6.Multiple frames can be acquired before release, but pairing acquire/release calls is recommended.
 *
 * 7.The default timeout of this interface is 2 s. It times out if no frame is received within 2 s.
 *
 * 8.When the channel uses no-copy depth and YUV alignment is disabled, the API may round frame->height up to a 16-line boundary before returning it.
 *
 * @attention Call IMP_FrameSource_SetFrameDepth(chnNum, depth) with a positive
 * depth before acquiring frames; otherwise this API cannot provide a valid frame.
 * frame must be a valid output pointer. Pair every successful
 * call with @ref IMP_FrameSource_ReleaseFrame using the same channel.
 */
int IMP_FrameSource_GetFrame(int chnNum, IMPFrameInfo **frame);

/**
 * @fn IMP_FrameSource_GetTimedFrame(int chnNum, IMPFrameTimestamp *framets, int block, void *framedata, IMPFrameInfo *frame);
 *
 * Obtained image with specified time.
 *
 * @param[in] chnNum  Id of frame channel
 * @param[in] framets Time info. framets->ts is the target timestamp in us; framets->minus and framets->plus are reserved and are not used for frame matching, so set them to 0.
 * @param[in] block block info
 * @param[in] framedata Memory pointer used to store the copied image
 * @param[in] frame Image info
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark
 *
 * 1. This interface selects the frame closest to framets->ts from the internal cache, copies the image data into framedata, and returns a metadata copy in frame.
 *
 * 2. When block is non-zero, the API waits for at most 5 s. When block is 0 and no suitable frame is available, it fails immediately.
 *
 * 3. The frame returned by this interface must not be released with IMP_FrameSource_ReleaseFrame.
 *
 * 4.This interface is valid only after the channel has been enabled.
 *
 * 5.Before this interface, IMP_FrameSource_SetMaxDelay and IMP_FrameSource_SetDelay should be used; in practice this prepares the internal fifo_frame_maxcnt.
 *
 * 6.For NV12/NV21 images, the API copies the Y and UV payloads as width*height and width*height/2, then rewrites frame->size to width*height*3/2 before returning.
 *
 * @attention framets, framedata, and frame must be valid. The caller is
 * responsible for providing a destination buffer large enough for the copied
 * frame payload.
 */
int IMP_FrameSource_GetTimedFrame(int chnNum, IMPFrameTimestamp *framets, int block, void *framedata, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_ReleaseFrame(int chnNum, IMPFrameInfo *frame);
 *
 * Release the frame
 *
 * @param[in] chnNum  ID of frame channel
 * @param[in] frame   Pointer of frame information.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark This API returns a frame buffer obtained from
 * @ref IMP_FrameSource_GetFrame back to the channel.
 *
 * @attention Only release the exact pointer returned by IMP_FrameSource_GetFrame and only once.
 * Do not call this interface for frames returned by IMP_FrameSource_GetTimedFrame, and passing pointers from any other source is undefined.
 */
int IMP_FrameSource_ReleaseFrame(int chnNum, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_SnapFrame(int chnNum, IMPPixelFormat fmt, int width, int height, void *framedata, IMPFrameInfo *frame);
 *
 * Get frames
 *
 * @param[in] chnNum  ID of frame channel
 * @param[in] fmt     format of image
 * @param[in] width   width of image
 * @param[in] height  height of image
 * @param[in] framedata Caller-provided image buffer.
 * @param[in] frame     Frame information pointer.
 *
 * @retval 0          Success
 * @retval others     Failure, error code returned
 *
 * @remark
 *
 * 1. This interface captures one video frame. Supported formats are NV12 and YUYV422, and the requested resolution must match the FrameSource resolution.
 *
 * 2. This interface does not require IMP_FrameSource_SetFrameDepth.
 *
 * 3.This interface will be valid only after the channel has been enabled.
 *
 *
 * @attention framedata and frame must be valid. The caller is responsible
 * for providing a destination buffer large enough for the requested frame.
 */
int IMP_FrameSource_SnapFrame(int chnNum, IMPPixelFormat fmt, int width, int height, void *framedata, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_SetMaxDelay(int chnNum, int maxcnt);
 *
 * Set max frame delay
 *
 * @param[in] chnNum ID of frame channel
 * @param[in] maxcnt max frame delay
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Configure the maximum FIFO depth used by the delayed-frame helpers. This value is the upper bound for IMP_FrameSource_SetDelay.
 *
 * @attention Call this between IMP_FrameSource_CreateChn and IMP_FrameSource_EnableChn; maxcnt must be in [0, NR_MAX_FRAME_DELAY].
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetMaxDelay(int chnNum, int maxcnt);

/**
 * @fn IMP_FrameSource_GetMaxDelay(int chnNum, int *maxcnt);
 *
 * Get max frame delay
 *
 * @param[in] chnNum ID of frame channel
 * @param[out] maxcnt max frame delay
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Read back the configured maximum delayed-frame FIFO depth.
 *
 * @attention Create the frame channel before calling this API; maxcnt must not be NULL.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetMaxDelay(int chnNum, int *maxcnt);

/**
 * @fn IMP_FrameSource_SetDelay(int chnNum, int cnt);
 *
 * Set frame delay
 *
 * @param[in] chnNum ID of frame channel
 * @param[in] cnt frame delay
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Configure the target frame delay, in frames, used by the delayed-frame path. The requested value must not exceed the maximum set by IMP_FrameSource_SetMaxDelay.
 *
 * @attention If needed, call this after IMP_FrameSource_SetMaxDelay. cnt must be
 * in [0, NR_MAX_FRAME_DELAY] and must not exceed the current maxcnt.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetDelay(int chnNum, int cnt);

/**
 * @fn IMP_FrameSource_GetDelay(int chnNum, int *cnt);
 *
 * Get frame delay
 *
 * @param[in] chnNum ID of frame channel
 * @param[out] cnt frame delay
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Read back the currently configured delayed-frame count.
 *
 * @attention Use this after the channel has been created; cnt must not be NULL.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetDelay(int chnNum, int *cnt);

/**
 * @fn IMP_FrameSource_SetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);
 *
 * set channel's largest cache FIFO attribute
 *
 * @param[in] chnNum  	  ID of the frame channel
 * @param[in] attr	  	  FIFO attributes, including maximum depth in frames and FIFO type.
 *
 * @retval 0              means success
 * @retval other values   means failure, error code returned
 *
 * @remark This convenience API configures both FIFO depth and FIFO behavior. The API also initializes the delay count to attr->maxdepth.
 *
 * @attention Call it after IMP_FrameSource_CreateChn and before IMP_FrameSource_EnableChn.
 * attr must not be NULL, and attr->maxdepth must be in [0, NR_MAX_FRAME_DELAY].
 * @attention attr->type must be either FIFO_CACHE_PRIORITY or FIFO_DATA_PRIORITY.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);

/**
 * @fn IMP_FrameSource_GetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);
 *
 * Get channel maximum caches FIFO attribute
 *
 * @param[in] chnNum 	  Channel ID
 * @param[out] attr	      FIFO attribute.
 *
 * @retval 0     success
 * @retval non-0 failure, error code returned
 *
 * @remark Return the cached FIFO policy and the maximum FIFO depth for the selected channel.
 *
 * @attention Call it after IMP_FrameSource_CreateChn; attr must not be NULL.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);

/**
 * @fn IMP_FrameSource_GetFrameEx(int chnNum,IMPFrameInfo **frame);
 *
 * Get channel frame
 *
 * @param[in] chnNum 	  Channel ID
 * @param[out] frame	  frame info
 *
 * @retval 0     success
 * @retval non-0 failure, error code returned
 *
 * @remark Multi-process frame-acquire helper. In the main process it returns an SDK-owned metadata copy that still references the locked underlying buffer; in a secondary process it maps the shared frame into the caller and returns a local metadata copy.
 * @remark When YUV alignment is disabled, the returned height may be rounded up to a 16-line boundary before it is reported to the caller.
 *
 * @attention Use it only for a running channel and pair every successful call with IMP_FrameSource_ReleaseFrameEx on the same channel.
 */
int IMP_FrameSource_GetFrameEx(int chnNum,IMPFrameInfo **frame);

/**
 * @fn IMP_FrameSource_ReleaseFrameEx(int chnNum,IMPFrameInfo *pframe);
 *
 * release frame info
 *
 * @param[in] chnNum 	  Channel ID
 * @param[out] pframe	  frame info
 *
 * @retval 0     success
 * @retval non-0 failure, error code returned
 *
 * @remark Release a frame previously obtained from IMP_FrameSource_GetFrameEx. In the main process this decrements the internal VBM reference count; in a secondary process it notifies the main process over IPC.
 *
 * @attention Pass the exact pointer returned by IMP_FrameSource_GetFrameEx, and do not mix frames from other channels.
 */
int IMP_FrameSource_ReleaseFrameEx(int chnNum,IMPFrameInfo *pframe);

/**
 * @brief IMP_FrameSource_SetPool(int chnNum, int poolID);
 *
 * Bind the channel to a memory pool.
 *
 * @param[in] chnNum		Channel ID.
 * @param[in] poolID		Pool ID.
 *
 * @retval 0				Success
 * @retval other values		Failure, error code returned
 *
 * @remarks Bind the channel to an existing MemPool so its later buffer allocations come from that pool instead of the default rmem path, which helps reduce rmem fragmentation.
 * @remarks The binding is one-time for each channel in the current process. Rebinding the same channel returns an error.
 *
 * @attention Call this before the channel allocates runtime buffers, typically before IMP_FrameSource_EnableChn or IMP_FrameSource_ExternInject_EnableChn.
 * chnNum must satisfy 0 <= chnNum < 32; chnNum == 32 or larger values
 * are outside the supported range.
 */
int IMP_FrameSource_SetPool(int chnNum, int poolID);

/**
 * @brief IMP_FrameSource_GetPool(int chnNum);
 *
 * Get pool ID by channel ID.
 *
 * @param[in] chnNum		Channel ID.
 *
 * @retval  >=0 && < 32     Success, bound pool ID returned
 * @retval other values		Failure, error code returned
 *
 * @remarks Return the pool bound by IMP_FrameSource_SetPool. If no pool has been bound yet, this API reports an error.
 *
 * @attention This is mainly useful for diagnostics or for code that needs to verify an earlier binding.
 * chnNum must satisfy 0 <= chnNum < 32; chnNum == 32 or larger values
 * are outside the supported range.
 */
int IMP_FrameSource_GetPool(int chnNum);
/**
 * @fn int IMP_FrameSource_ExternInject_CreateChn(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * Create ExternInject Chn
 *
 * @param[in] chnNum Channel ID
 * @param[in] chnAttr Channel info point
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Create simulation channels, import external NV12 data, and provide data sources for backend modules. \n
 * The channel supports width, height, pixel format, output frame rate, and buffer count settings; cropping and scaling are not supported.\n
 *
 * @attention The API requires the injected width to be 16-byte aligned, and channel 0 must be configured as FS_PHY_CHANNEL.
 * The current implementation creates external-injection free/used FIFOs from chnAttr->nrVBs, so nrVBs must be greater than 0.
 */
int IMP_FrameSource_ExternInject_CreateChn(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_ExternInject_DestroyChn(int chnNum)
 *
 * Destroy external imported video source channel
 *
 * @param[in] chnNum Channel ID
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Destruction channel
 *
 * @attention If IMP_FrameSource_ExternInject_EnableChn has been called, call IMP_FrameSource_ExternInject_DisableChn before this function.
 */
int IMP_FrameSource_ExternInject_DestroyChn(int chnNum);

/**
 * @fn int IMP_FrameSource_ExternInject_EnableChn(int chnNum)
 *
 * Enabling channels
 *
 * @param[in] chnNum Channel ID
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Allocate the external-injection buffer pool and the idle/used FIFOs according to the channel attributes, then allow backend modules to consume queued frames.
 *
 * @attention Before using this function, it is necessary to ensure that the enabled channel has been created.
 */
int IMP_FrameSource_ExternInject_EnableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_ExternInject_DisableChn(int chnNum)
 *
 * Disabling channels
 *
 * @param[in] chnNum Channel ID
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Stop the external-injection path, flush pending frames, and destroy the runtime FIFOs and buffer pool created by IMP_FrameSource_ExternInject_EnableChn.
 *
 * @attention Queue or discard any buffer previously dequeued before disabling the channel.
 */
int IMP_FrameSource_ExternInject_DisableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_DequeueBuffer(int chnNum, IMPFrameInfo **frame)
 *
 * Obtain channel idle buffer frame
 *
 * @param[in] chnNum Channel ID.
 *
 * @param[out] frame Frame info of channel idle buffer
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Obtain an idle SDK-owned buffer from an external-injection channel so the caller can fill it with video data before queueing it back.
 *
 * @attention This helper is only for external-injection channels and is not available when the channel is in direct mode. On success it returns an SDK-owned idle buffer pointer; the caller only fills the frame payload, must not free it, and must return it through IMP_FrameSource_QueueBuffer.
 */
int IMP_FrameSource_DequeueBuffer(int chnNum, IMPFrameInfo **frame);

/**
 * @fn int IMP_FrameSource_QueueBuffer(int chnNum, const IMPFrameInfo *frame)
 *
 * Add frame information of external video data to FrameSource
 *
 * @param[in] chnNum Channel ID.
 *
 * @param[in] frame External video frame information.
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark IMP_FrameSource_DequeueBuffer takes an idle buffer from FrameSource, the caller fills it with actual frame content, and IMP_FrameSource_QueueBuffer submits it back so the next IVS/OSD/Encoder stage can consume it.
 *
 * @attention DequeueBuffer and QueueBuffer must be paired, and the submitted frame must be one of the buffers previously returned by IMP_FrameSource_DequeueBuffer. frame must not be NULL.
 */
int IMP_FrameSource_QueueBuffer(int chnNum, const IMPFrameInfo *frame);

/**
 * @brief IMP_FrameSource_SetYuvAlign(int chnNum,IMPFrameAlign *param)
 *
 * Set the YUV-frame alignment policy.
 *
 * @param[in] chnNum   Channel ID.
 * @param[in] param    Alignment configuration. When enable is 0, the SDK
 * keeps its default alignment behavior. When enable is non-zero, the width
 * and height alignment requests in param.w / param.h are applied.
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark The API only caches this configuration here and
 * applies it later in the lower-level channel workflow.
 * @remark Once custom alignment is enabled, the SDK no longer relies on its
 * default height-padding path, so treat the returned frame size as the actual
 * aligned result.
 *
 * @attention param must be valid. Set this before enabling the channel if
 * the first returned frames must use the custom alignment. The implementation
 * checks both negative and upper-bound channel IDs, but callers should still
 * enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_SetYuvAlign(int chnNum,IMPFrameAlign *param);

/**
 * @brief int IMP_FrameSource_PM_Suspend(int chnNum)
 *
 * Suspend the created Framesource channel, and cache it while waiting for completion.
 *
 * @param[in] chnNum Channel ID of the running FrameSource channel to suspend
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Suspend the channel, flush buffered data, and stop its runtime worker thread. The channel transitions from the running state to the sleep state without destroying its static configuration.
 *
 * @attention Call this before the system enters suspend, and only after the channel has been enabled successfully.
 */
int IMP_FrameSource_PM_Suspend(int chnNum);

/**
 * @brief int IMP_FrameSource_PM_Resume(int chnNum)
 *
 * Resume the suspended Framesource channel.
 *
 * @param[in] chnNum Channel ID previously suspended by IMP_FrameSource_PM_Suspend
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Resume the suspended channel, restart its runtime worker thread, and re-enter the running state. In one-shot/AOV flows, the last resumed channel may also trigger the first recovery tick.
 *
 * @attention Call this after wake-up and only for a channel previously suspended by IMP_FrameSource_PM_Suspend.
 */
int IMP_FrameSource_PM_Resume(int chnNum);

/**
 * @brief int IMP_FrameSource_GetDirectMode(int *direct_mode)
 *
 * Get the current FrameSource direct-mode setting.
 *
 * @param[out] direct_mode Destination pointer for the current direct-mode value.
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Return the global FrameSource direct-mode configuration selected by the current SDK instance.
 *
 * @attention Call this after IMP_System_Init; direct_mode must not be NULL.
 */
int IMP_FrameSource_GetDirectMode(int *direct_mode);

/**
 * Multi-channel frame joint attributes.
 */
typedef struct {
	uint8_t position[12][12];	/**< Joint-layout map. Fill the whole table with 0xff first, then place channel IDs compactly from the top-left corner without skipping cells or rows. position[0][0] is the output channel */
	int16_t width;				/**< Total output width returned after successful joint creation */
	int16_t height;				/**< Total output height returned after successful joint creation */
	int32_t handler;			/**< Joint handle returned by the SDK; use it for later query or destroy operations */
}IMPFSJointAttr;

/**
 * @brief int IMP_FrameSource_CreateJoint(IMPFSJointAttr *joint_attr)
 *
 * Create FrameSource joint.
 *
 * @param[in,out] joint_attr Joint attribute pointer. Provide position[12][12];
 * on success the API returns handler, width, and height.
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @code
 * int ret = 0;
 * IMPFSJointAttr attr;
 * memset(&attr, 0xff, sizeof(IMPFSJointAttr));
 * //proper usage
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 0xff, 0xff},
 * {4,    0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * }
 *
 * //Incorrect usage(block spacer), Channel 4 is lost and will not be joint.
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 4,    0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * }
 *
 * //Incorrect usage(line spacer),Channel 4 is lost and will not be joint.
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * {4,    0xff, 0xff, 0xff},
 * }
 * @endcode
 *
 * @attention After calling IMP_FrameSource_CreateChn, and before calling IMP_FrameSource_EnableChn.
 * @attention joint_attr must not be NULL. Fill channel IDs compactly from the
 * top-left corner and use 0xff to terminate empty cells; skipped cells or rows
 * are not supported.
 * @attention In direct mode, extra limits apply: channel 0 cannot be joined in
 * single-direct mode. Jointing in dual-direct mode is supported only on PRJ009
 * and PRJ010; channel 0 must be above channel 3 in a vertical join.
 */
int IMP_FrameSource_CreateJoint(IMPFSJointAttr *joint_attr);

/**
 * @brief int IMP_FrameSource_GetJointByHandler(IMPFSJointAttr *joint_attr)
 *
 * Obtain the concatenation information of FrameSource through the handle.
 *
 * @param[in,out] joint_attr Joint attribute pointer. Provide handler; on
 * success the API returns position[12][12].
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @attention joint_attr must not be NULL, and joint_attr->handler must be a
 * handle returned by @ref IMP_FrameSource_CreateJoint .
 * @attention This API overwrites the whole *joint_attr and fills unused
 * position cells with 0xff; preserve caller-owned input fields first if needed.
 * @attention Call it only while FrameSource is initialized and the joint still
 * exists.
 */
int IMP_FrameSource_GetJointByHandler(IMPFSJointAttr *joint_attr);

/**
 * @brief int IMP_FrameSource_DestroyJoint(int32_t handler)
 *
 * Destroy FrameSource joint.
 *
 * @param[in] handler joint handler
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @attention handler must be a handle returned by @ref IMP_FrameSource_CreateJoint. The handle becomes invalid after destroy and must not be destroyed twice.
 * @attention Stop and destroy channels or frame-get flows that depend on this joint
 * output before destroying it, and make sure no thread continues using the joint
 * handler. The current implementation frees the joint resources and clears
 * joint_handler in the participating channels.
 */
int IMP_FrameSource_DestroyJoint(int32_t handler);

/**
 * FrameSource channel LDC enable mode.
 */
typedef enum {
	IMPFS_LDC_DISABLE,		/**< LDC mode disable*/
	IMPFS_LDC_ENABLE,		/**< LDC mode enable */
	IMPFS_LDC_BUTT,         /**< Boundary value; valid parameters must be less than this value */
} IMPFSLDCOpsMode;          /**< LDC mode enable */

/**
 * FrameSource channel LDC LUT block size.
 */
typedef enum {
	IMPFS_LUT_BLOCKSIZE_8x8   =  8,  /**<The block size for calculating the LUT table is 8*8. */
	IMPFS_LUT_BLOCKSIZE_16x16 = 16,  /**<The block size for calculating the LUT table is 16*16. */
	IMPFS_LUT_BLOCKSIZE_32x32 = 32,  /**<The block size for calculating the LUT table is 32*32. */
	IMPFS_LUT_BLOCKSIZE_64x64 = 64,  /**<The block size for calculating the LUT table is 64*64. */
	IMPFS_LUT_BLOCKSIZE_BUTT,        /**< Boundary value; valid parameters must be less than this value */
} IMPFSLDCLutBlockSize;

/**
 * FrameSource channel LDC and I2D processing priority.
 */
typedef enum {
	IMPFS_LDC_Priority = 0, /**< LDC priority processing */
	IMPFS_I2D_Priority,     /**< I2D priority processing */
} IMPFSLDCModePriority;     /**< The same channel configures the priority settings for LDC and I2D. Currently, no settings are supported. The default is LDC priority. */
/** @attention The current FrameSource implementation does not branch on priority; it uses the default LDC-priority path. */

/**
 * FrameSource channel LDC attributes.
 */
typedef struct {
	IMPFSLDCOpsMode       enable;    /**< LDC mode enable */
	IMPFSLDCModePriority  priority;  /**< Currently, setting is not supported. The default is LDC priority. */
	IMPFSLDCLutBlockSize  size;      /**< LUT block size; use only the 8/16/32/64 enum values */
	char lut_name[128];              /**< Absolute path of the LUT table; it should be NUL-terminated, and the SDK copies a fixed 128 bytes */
}IMPFSChnLdcAttr;

/**
 * @brief int IMP_FrameSource_SetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr)
 *
 * The extended interface for setting channel properties is mainly used to configure the relevant attributes of the ldc module.
 *
 * @param[in] chnNum    channel number
 * @param[in] ldc_attr  ldc attribute
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark This API records the ldc_attr configuration; it is consumed later
 * when the channel is created or enabled.
 *
 * @attention ldc_attr must not be NULL. Configure this after
 * IMP_ISP_LDC_OfflineInit and before IMP_FrameSource_EnableChn. Use
 * CreateChn -> SetChnAttr_Expand -> EnableChn in real code; do not call it
 * before IMP_FrameSource_CreateChn, because later channel creation may
 * overwrite related state.
 * @attention enable must be less than IMPFS_LDC_BUTT; size should be one
 * of the 8/16/32/64 LUT block sizes; lut_name must be NUL-terminated and
 * point to a valid LUT file.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 * @attention Configure FrameSource-side LDC/distortion correction through this
 * API and IMP_FrameSource_UpdateChnLut; use public IMP_ISP_LDC_* interfaces
 * for online/offline LDC initialization.
 */
int IMP_FrameSource_SetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr);

/**
 * @brief int IMP_FrameSource_GetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr)
 *
 * Obtain the extended interface for channel attributes, which is mainly used to obtain the relevant attributes of the ldc module.
 *
 * @param[in] chnNum     channel number
 * @param[out] ldc_attr  ldc attribute
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @attention ldc_attr must not be NULL. Call this after
 * IMP_FrameSource_SetChnAttr_Expand.
 * @attention The caller must enforce 0 <= chnNum < NR_MAX_FS_CHNS.
 */
int IMP_FrameSource_GetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr);

/**
 * @brief int IMP_FrameSource_UpdateChnLut(int chnNum, char lut_name[128])
 *
 * Update the LUT table of the specified channel using the LDC function.
 *
 * @param[in] chnNum     channel number
 * @param[in] lut_name  The absolute path of the LUT table
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @attention Ensure that LDC is enabled for the channel and the LDC job has
 * been created; lut_name should point to a valid LUT file path.
 * @attention lut_name must point to at least 128 readable bytes or be passed as a
 * 128-byte array. The current implementation copies exactly 128 bytes and does not
 * check string termination. Callers must also guarantee chnNum >= 0.
 * @attention This is the FrameSource-side LDC LUT update API. Use it together
 * with IMP_FrameSource_SetChnAttr_Expand and the IMP_ISP_LDC_*
 * initialization flow.
 */
int IMP_FrameSource_UpdateChnLut(int chnNum, char lut_name[128]);

/**
 * @brief int IMP_FrameSource_SetSubStreamOnlineMode(int chnNum, IMPFSSubStreamAttr *pSubStreamAttr)
 *
 * Enable the SubStreamOnline feature
 *
 * @param[in] chnNum       channel number
 * @param[in] pSubStreamAttr SubStreamOnline attribute pointer. It must not be
 * NULL and contains the enable switch, group width, and shared-buffer line count.
 *
 * @retval 0 success
 * @retval non-0 failure, error code returned
 *
 * @remark Grouping rules:
 *         - Group 1 (chnNum % 3 == 1): channels 1, 4, 7, 10...
 *         - Group 2 (chnNum % 3 == 2): channels 2, 5, 8, 11...
 *         Channels in the same group share memory.
 *
 * @attention All channels in the same group must have the same resolution.
 * @attention Channels where chnNum % 3 == 0 are main-stream channels and do
 * not support this feature.
 * @attention pSubStreamAttr->max_width must equal the channel width in that group.
 * @attention pSubStreamAttr->sub_mem_line must be 16-aligned and >= max height
 * + 2 in group; smaller values increase the risk of video-stream anomalies.
 * @attention This feature supports single- or multi-camera scenarios where channels in the same group share one memory block.
 * @attention Call it after IMP_FrameSource_CreateChn and before IMP_FrameSource_EnableChn.
 */
int IMP_FrameSource_SetSubStreamOnlineMode(int chnNum, IMPFSSubStreamAttr *pSubStreamAttr);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __IMP_FRAMESOURCE_H__ */
