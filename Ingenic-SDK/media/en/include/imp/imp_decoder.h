/*
 * IMP Decoder func header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_DECODER_H__
#define __IMP_DECODER_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP Decoder header file
 */

/**
 * @defgroup IMP_Decoder
 * @ingroup imp
 * @brief Video Decoder modules, only support JPEG decode for now.
 * @{
 */

/**
 * Attribute of Decoder
 */
typedef struct {
	IMPPayloadType		decType;		/**< Input stream payload type, currently only PT_JPEG is supported */
	uint32_t			maxWidth;		/**< Maximum decoded output width used for internal buffer allocation; channel creation aligns it to 16 for JPEG configuration and to 128 for internal frame-buffer allocation */
	uint32_t			maxHeight;		/**< Maximum decoded output height used for internal buffer allocation; channel creation aligns it to 8 for JPEG configuration and aligns maxHeight * 2 to 16 for internal frame-buffer allocation */
	IMPPixelFormat		pixelFormat;	/**< Pixel format of the decoded output frame; the API supports BAYER_BGGR8/BAYER_RGGB8/BAYER_GBRG8/BAYER_GRBG8 */
	uint32_t			nrKeepStream;	/**< Number of internal stream/output buffers kept by the decoder; also limits the number of in-flight queued decode jobs, must be greater than 0 */
	uint32_t			frmRateNum;		/**< Numerator of the internal decode pacing rate; it must not be 0 for this API */
	uint32_t			frmRateDen;		/**< Denominator of the internal decode pacing rate; should be greater than 0, because 0 makes the internal tick thread poll without delay */
} IMPDecoderAttr;

/**
 * Attribute of Decoder Channel
 */
typedef struct {
	IMPDecoderAttr		decAttr;		/**< Decoder attribute */
} IMPDecoderCHNAttr;

/**
 * Attribute of decode frame
 */
typedef struct {
	int					i_payload;		/**< Input stream length in bytes; it must be greater than 0 and must not exceed the channel's internal input buffer size */
	uint8_t				*p_payload;		/**< Pointer to the input stream data; SendStreamTimeout copies it into an internal buffer before returning */
	int64_t				timeStamp;		/**< Input stream timestamp, in us */
} IMPDecoderNal;

/**
 * Attribute of decode stream
 */
typedef struct {
	IMPDecoderNal	decoderNal; /**< decode stream data structure */
} IMPDecoderStream;

/**
 * @fn int IMP_Decoder_CreateChn(int decChn, const IMPDecoderCHNAttr *attr)
 *
 * Create Decoder channel.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] attr Pointer to Decoder Channel attribute
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks The API supports JPEG decoding only; channel creation allocates
 * nrKeepStream internal stream copies and output frame buffers, and starts the
 * worker and tick threads.
 * @remarks The internal stream/output buffer size is ALIGN(maxWidth, 128) * ALIGN(maxHeight * 2, 16) for each kept stream.
 * @remarks pixelFormat must be one of the supported formats, nrKeepStream and
 * frmRateNum must be non-zero, and frmRateDen should be greater than 0.
 * @attention attr must be valid, and the same decoder channel cannot be
 * created again until it has been destroyed. Typical order:
 * IMP_Decoder_CreateChn -> IMP_Decoder_StartRecvPic ->
 * IMP_Decoder_SendStreamTimeout -> IMP_Decoder_PollingFrame ->
 * IMP_Decoder_GetFrame -> IMP_Decoder_ReleaseFrame ->
 * IMP_Decoder_StopRecvPic -> IMP_Decoder_DestroyChn.
 */
int IMP_Decoder_CreateChn(int decChn, const IMPDecoderCHNAttr *attr);

/**
 * @fn int IMP_Decoder_DestroyChn(int decChn)
 *
 * Destroy Decoder channel.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks Destroying the channel stops the internal threads and frees all stream copies and output frame buffers owned by this decoder channel.
 * @attention Stop receiving and release every frame obtained from
 * @ref IMP_Decoder_GetFrame before calling this API. After destruction, any
 * previously returned frame pointer is invalid.
 */
int IMP_Decoder_DestroyChn(int decChn);

/**
 * @fn int IMP_Decoder_StartRecvPic(int decChn)
 *
 * Start receiving pictures on the decoder channel.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks After this call, the internal tick thread starts scheduling decode jobs according to frmRateNum/frmRateDen.
 * @remarks Repeated calls only set the receive flag again and do not flush
 * existing queues.
 *
 * @attention The call fails if the channel has not been created. No system
 * binding is required; feed JPEG streams explicitly with
 * IMP_Decoder_SendStreamTimeout.
 */
int IMP_Decoder_StartRecvPic(int decChn);

/**
 * @fn int IMP_Decoder_StopRecvPic(int decChn)
 *
 * Stop receiving pictures on the decoder channel.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks This only stops new decode scheduling. It does not destroy the
 * channel or proactively flush already queued data. Nodes already in the busy
 * or done queues still need to be fetched and released, or are freed when the
 * channel is destroyed.
 *
 * @attention The call fails if the channel has not been created. Frames already
 * obtained through @ref IMP_Decoder_GetFrame must still be released; stopping
 * receiving is not the same as destroying the channel.
 */
int IMP_Decoder_StopRecvPic(int decChn);

/**
 * @fn int IMP_Decoder_SendStreamTimeout(int decChn, IMPDecoderStream *stream, uint32_t timeoutMsec)
 *
 * Send frame to Decoder channel.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] stream Pointer to the data stream structure to be decoded; must not be NULL.
 * @param[in] timeoutMsec Timeout in milliseconds for waiting for a free input buffer.
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks The API copies stream->decoderNal.p_payload into an internal
 * buffer before returning; after return, the caller may release or reuse the
 * input stream buffer.
 * @remarks A successful return only means the stream has been queued to the
 * internal busy queue; it does not mean decoding has completed. On successful
 * decoding, the output frame inherits stream->decoderNal.timeStamp.
 * @remarks timeoutMsec is a relative wait time for a free input buffer in
 * milliseconds; 0 means do not wait for a free input buffer.
 *
 * @attention The API supports only JPEG streams. Call it after IMP_Decoder_StartRecvPic; otherwise, streams remain queued internally until buffers are exhausted or receiving is restarted. The call fails if the channel has not been created.
 * @attention stream and stream->decoderNal.p_payload must be valid. i_payload must not exceed the internal buffer size computed from maxWidth/maxHeight at channel creation; the implementation does not add a length check before copying.
 */
int IMP_Decoder_SendStreamTimeout(int decChn, IMPDecoderStream *stream, uint32_t timeoutMsec);

/**
 * @fn int IMP_Decoder_PollingFrame(int decChn, uint32_t timeoutMsec)
 *
 * Polling Decoder channel, return when decoding finished or timeout.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] timeoutMsec Wait timeout value(msec).
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks After this call succeeds, the decoded frame can be obtained by
 * @ref IMP_Decoder_GetFrame .
 * @remarks timeoutMsec is a relative wait time for a decoded frame in
 * milliseconds; 0 means do not wait for a decoded frame.
 * @remarks The current implementation consumes one done signal on success.
 * After a successful return, call @ref IMP_Decoder_GetFrame exactly once to
 * fetch the corresponding frame. Serialize polling/getting yourself when using
 * multiple threads.
 *
 * @attention The call fails if the channel has not been created. A successful
 * return consumes one done signal and must be followed by exactly one
 * @ref IMP_Decoder_GetFrame call for the corresponding frame; skipping Get can
 * desynchronize later polling/get operations.
 */
int IMP_Decoder_PollingFrame(int decChn, uint32_t timeoutMsec);

/**
 * @fn int IMP_Decoder_GetFrame(int decChn, IMPFrameInfo **frame)
 *
 * Get the decoded output frame.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[out] frame Pointer to output frame's pointer
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks On success, *frame points to an internal IMPFrameInfo owned by the decoder.
 * @remarks This API does not wait for decoding to complete. Call
 * @ref IMP_Decoder_PollingFrame first and continue only after it succeeds;
 * otherwise an empty done queue makes this API fail.
 * @remarks The returned width and height may be alignment-adjusted output stride/line values rather than the visible JPEG dimensions.
 *
 * @attention frame must be a valid output pointer. The decoder allocates and reuses *frame internally. Do not free this pointer; return it with IMP_Decoder_ReleaseFrame on the same channel when finished.
 */
int IMP_Decoder_GetFrame(int decChn, IMPFrameInfo **frame);

/**
 * @fn int IMP_Decoder_ReleaseFrame(int decChn, IMPFrameInfo *frame)
 *
 * Release the decoded output frame.
 *
 * @param[in] decChn Channel Num. Value range: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] frame Pointer to output frame; must not be NULL.
 *
 * @retval 0 Success
 * @retval OtherValues Failure
 *
 * @remarks This API returns the decoded frame to the decoder channel for reuse
 * and releases one free input/output buffer slot.
 *
 * @attention frame must be the original pointer returned by
 * @ref IMP_Decoder_GetFrame , and it must be released exactly once. Passing
 * NULL or any other pointer is undefined.
 */
int IMP_Decoder_ReleaseFrame(int decChn, IMPFrameInfo *frame);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_DECODER_H__ */
