#ifndef __IMP_DMIC_H
#define __IMP_DMIC_H

#include <stdint.h>
#include "imp_audio.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * DMIC sample rate.
 */
typedef enum {
	DMIC_SAMPLE_RATE_8000 = 8000,	/**< 8 kHz sample rate */
	DMIC_SAMPLE_RATE_16000 = 16000,	/**< 16 kHz sample rate */
	DMIC_SAMPLE_RATE_48000 = 48000,	/**< 48 kHz sample rate */
} IMPDmicSampleRate;

/**
 * DMIC sample bit width.
 */
typedef enum {
	DMIC_BIT_WIDTH_16 = 16,	/**< 16-bit sample width */
	DMIC_BIT_WIDTH_24 = 24,	/**< 24-bit sample width */
} IMPDmicBitWidth;

/**
 * DMIC sound mode.
 */
typedef enum {
	DMIC_SOUND_MODE_MONO = 1,	/**< Mono */
	DMIC_SOUND_MODE_STEREO = 2,	/**< Stereo; not supported */
} IMPDmicSoundMode;

/**
 * DMIC input device attributes.
 */
typedef struct {
	IMPDmicSampleRate samplerate;	/**< Sample rate; the enum currently defines 8/16/48 kHz, and algorithm paths compute frame duration from the actual value */
	IMPDmicBitWidth bitwidth;	/**< Sample width; device enable supports 16/24 bit, while AEC/NS/AGC/HPF algorithm paths support 16-bit samples only */
	IMPDmicSoundMode soundmode;	/**< Sound mode; the API supports DMIC_SOUND_MODE_MONO only */
	int frmNum;					/**< Number of device-side buffered frames; must be greater than 0, and later usrFrmDepth must not exceed it */
	int numPerFrm;				/**< Samples per frame; must be greater than 0; use an integer multiple of 10 ms because AEC/NS/AGC/HPF depend on it */
	int chnCnt;					/**< Number of microphone channels; valid range [1, 4], values above 4 fail, and 0 has no practical capture meaning */
} IMPDmicAttr;

/**
 * DMIC audio frame.
 */
typedef struct {
	IMPDmicBitWidth bitwidth;	/**< Sample width; filled by the SDK on GetFrame */
	IMPDmicSoundMode soundmode;	/**< Sound mode; filled by the SDK on GetFrame */
	uint32_t *virAddr;		/**< Virtual address of frame data; SDK-owned buffer, invalid after Release, and must not be freed by the caller */
	uint32_t phyAddr;		/**< Physical address of frame data; the current software path usually does not depend on it */
	int64_t timeStamp;		/**< Timestamp in us */
	int seq;				/**< Frame sequence number */
	int len;				/**< Frame length in bytes */
} IMPDmicFrame;

/**
 * DMIC channel output frame.
 */
typedef struct {
	IMPDmicFrame rawFrame;	/**< Raw captured frame; always valid when IMP_DMIC_GetFrame succeeds */
	IMPDmicFrame aecFrame;	/**< AEC-processed frame; valid only after IMP_DMIC_EnableAec succeeds */
} IMPDmicChnFrame;

/**
 * DMIC channel parameters.
 */
typedef struct {
	int usrFrmDepth;	/**< User-visible queue depth, valid range [2, frmNum] */
	int Rev;			/**< Reserved; the current implementation does not read it, initialize it to 0 */
} IMPDmicChnParam;

/**
 * Per-microphone enable state.
 */
typedef struct {
	int dmic_id;	/**< Microphone index */
	int dmic_en;	/**< Enable flag: 0 means disabled, non-zero means enabled */
} DmicXInfo;

/**
 * Current SDK limits:
 * 1. Only one DMIC device is exposed (dmicDevId = 0).
 * 2. Only one DMIC channel is exposed (dmicChnId = 0).
 * 3. Callers must enforce dmicDevId == 0 and dmicChnId == 0.
 */

/**
 * @fn int IMP_DMIC_SetUserInfo(int dmicDevId, int aecDmicId, int need_aec)
 * Record user preferences for the DMIC array and AEC.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] aecDmicId Microphone index preferred for AEC; the current valid range is 0~3.
 * @param[in] need_aec Whether AEC is desired: 0 means no, 1 means yes.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark This call only records the preference. It does not enable AEC by itself.
 *
 * @attention Only dmicDevId == 0 is supported currently. aecDmicId must be
 * in [0, 3]. Any non-zero need_aec value is recorded as 1.
 */
int IMP_DMIC_SetUserInfo(int dmicDevId, int aecDmicId, int need_aec);

/**
 * @fn int IMP_DMIC_SetPubAttr(int dmicDevId, IMPDmicAttr *attr)
 * Set DMIC input device attributes.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] attr Pointer to the device attributes.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The call fails when attr->chnCnt is greater than 4.
 * @remark attr->numPerFrm should be an integer multiple of 10 ms; otherwise later AEC/NS/AGC/HPF features may fail to start.
 *
 * @attention attr must not be NULL. Call this API before IMP_DMIC_Enable.
 */
int IMP_DMIC_SetPubAttr(int dmicDevId, IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_GetPubAttr(int dmicDevId, IMPDmicAttr *attr)
 * Get DMIC input device attributes.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[out] attr Output pointer for the device attributes.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention attr must be a valid output pointer. The implementation copies
 * the whole internally saved device attribute object into it.
 * @attention Normally call this after @ref IMP_DMIC_SetPubAttr. If attributes have
 * never been set, the returned value is only the SDK's default or stale internal
 * state, not proof of hardware configuration. Callers must guarantee dmicDevId >= 0.
 */
int IMP_DMIC_GetPubAttr(int dmicDevId, IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_Enable(int dmicDevId)
 * Enable the DMIC input device.
 *
 * @param[in] dmicDevId DMIC device ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark Re-enabling an already enabled device currently returns success.
 *
 * @attention Only dmicDevId == 0 is supported. On PRJ008, the current
 * implementation prints a warning and returns 0 without actually starting DMIC.
 * The API supports DMIC_SOUND_MODE_MONO only, and only 16/24-bit samples.
 */
int IMP_DMIC_Enable(int dmicDevId);

/**
 * @fn int IMP_DMIC_Disable(int dmicDevId)
 * Disable the DMIC input device.
 *
 * @param[in] dmicDevId DMIC device ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark Disabling an already disabled device currently still returns success.
 * @remark The current implementation notifies and joins the record thread,
 * deinitializes the DMIC device, and destroys the device mutex and condition variable.
 *
 * @attention Disable the DMIC channel first and make sure no DMIC frame remains
 * outstanding without Release before disabling the device.
 */
int IMP_DMIC_Disable(int dmicDevId);

/**
 * @fn int IMP_DMIC_EnableChn(int dmicDevId, int dmicChnId)
 * Enable a DMIC input channel.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark Re-enabling an already enabled channel currently returns success.
 *
 * @attention IMP_DMIC_Enable must succeed first. Typical order:
 * IMP_DMIC_SetPubAttr -> IMP_DMIC_Enable -> IMP_DMIC_SetChnParam
 * -> IMP_DMIC_EnableChn -> IMP_DMIC_GetFrame/IMP_DMIC_ReleaseFrame
 * -> IMP_DMIC_DisableChn -> IMP_DMIC_Disable.
 * @attention The caller must enforce 0 <= dmicDevId < MAX_DMIC_DEV and
 * 0 <= dmicChnId <= MAX_DMIC_CHN; the current enable implementation checks
 * only the upper bound.
 * @attention Enabling fails if usrFrmDepth is not configured into the [2, frmNum] range.
 */
int IMP_DMIC_EnableChn(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_DisableChn(int dmicDevId, int dmicChnId)
 * Disable a DMIC input channel.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention Call this API only after both the device and the channel are
 * enabled. Stop frame-get threads and release every frame obtained from
 * IMP_DMIC_GetFrame before disabling the channel.
 * @attention The caller must enforce 0 <= dmicDevId < MAX_DMIC_DEV and
 * 0 <= dmicChnId < MAX_DMIC_CHN.
 */
int IMP_DMIC_DisableChn(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_SetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam)
 * Set DMIC input channel parameters.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] chnParam Channel parameters.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention chnParam must be valid. Call this API before IMP_DMIC_EnableChn.
 * @attention chnParam->usrFrmDepth must stay in the [2, frmNum] range.
 */
int IMP_DMIC_SetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam);

/**
 * @fn int IMP_DMIC_GetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam)
 * Get DMIC input channel parameters.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[out] chnParam Output pointer for the channel parameters.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention chnParam must be a valid output pointer. Call this API after the
 * device is enabled.
 * @attention The output is the channel parameter stored inside the SDK and is
 * trustworthy only after success. Callers must guarantee dmicDevId >= 0 and
 * dmicChnId >= 0.
 */
int IMP_DMIC_GetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam);

/**
 * @fn int IMP_DMIC_GetFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPBlock block)
 * Get a DMIC audio frame.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[out] chnFrm Output audio frame.
 * @param[in] block Blocking or non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark chnFrm->rawFrame is always valid on success. chnFrm->aecFrame
 * becomes valid only after IMP_DMIC_EnableAec succeeds. In BLOCK mode the
 * API waits for the internal audio queue to become readable; in non-blocking
 * mode it fails when no data is available.
 * @attention chnFrm must be a valid output pointer. The returned frame buffers
 * are owned by the SDK and must be returned with IMP_DMIC_ReleaseFrame.
 */
int IMP_DMIC_GetFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPBlock block);

/**
 * @fn int IMP_DMIC_ReleaseFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm)
 * Release a frame previously obtained by IMP_DMIC_GetFrame or IMP_DMIC_GetFrameAndRef.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] chnFrm Frame object to return.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The API returns the internal buffer node recorded in chnFrm to the
 * DMIC channel.
 *
 * @attention Pair this API with the exact chnFrm object returned earlier, and do not alter its address fields.
 * After the call, rawFrame, aecFrame, and any ref pointing to the same
 * batch of data are invalid.
 */
int IMP_DMIC_ReleaseFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm);

/**
 * @fn int IMP_DMIC_EnableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn)
 * Enable reference-frame capture.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] audioAoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark After success, IMP_DMIC_GetFrameAndRef can return both the input frame and the reference frame.
 * @attention Call this API after the device and channel are enabled. Pass the
 * AO reference identifiers expected by the current DMIC configuration.
 * @attention This mode is mutually exclusive with IMP_DMIC_EnableAec.
 */
int IMP_DMIC_EnableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_DMIC_DisableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn)
 * Disable reference-frame capture.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] audioAoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention Use this API as the matching cleanup call for
 * IMP_DMIC_EnableAecRefFrame. The device and channel must still be enabled
 * when it is called.
 * @attention Stop taking new frames with @ref IMP_DMIC_GetFrameAndRef and release
 * every acquired DMIC frame before calling this. audioAoDevId and aoChn are not
 * validated by the current implementation.
 */
int IMP_DMIC_DisableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_DMIC_GetFrameAndRef(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPDmicFrame *ref, IMPBlock block)
 * Get a DMIC input frame together with its reference frame.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[out] chnFrm Input audio frame.
 * @param[out] ref Reference frame.
 * @param[in] block Blocking or non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark In BLOCK mode the API waits for the internal audio queue to become
 * readable; in non-blocking mode it fails when no data is available.
 *
 * @attention chnFrm and ref must be valid output pointers. Call
 * IMP_DMIC_EnableAecRefFrame successfully before using this API.
 * @attention ref matches the same batch of data as chnFrm; once chnFrm is returned by IMP_DMIC_ReleaseFrame, ref becomes invalid too.
 */
int IMP_DMIC_GetFrameAndRef(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPDmicFrame *ref, IMPBlock block);

/**
 * @fn int IMP_DMIC_EnableAec(int dmicDevId, int dmicChnId, int aoDevId, int aoChId)
 * Enable DMIC echo cancellation.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] aoDevId Audio output device ID used as the echo reference.
 * @param[in] aoChId Audio output channel ID used as the echo reference.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark After success, aecFrame returned by IMP_DMIC_GetFrame becomes valid.
 * @attention Call this API after the device and channel are enabled. Pass the
 * AO reference identifiers expected by the current DMIC configuration.
 * @attention numPerFrm must be an integer multiple of 10 ms, and the API supports 16-bit samples only.
 * @attention This mode is mutually exclusive with IMP_DMIC_EnableAecRefFrame.
 */
int IMP_DMIC_EnableAec(int dmicDevId, int dmicChnId, int aoDevId, int aoChId);

/**
 * @fn int IMP_DMIC_DisableAec(int dmicDevId, int dmicChnId)
 * Disable DMIC echo cancellation.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The API releases the AEC handle and disables the internal reference path.
 *
 * @attention Use this API as the matching cleanup call for IMP_DMIC_EnableAec.
 * The device and channel must still be enabled when it is called.
 */
int IMP_DMIC_DisableAec(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_PollingFrame(int dmicDevId, int dmicChnId, unsigned int timeout_ms)
 * Wait until a DMIC frame is ready.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] timeout_ms Requested timeout in ms.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The API does not use timeout_ms; it waits until audio data is ready or an error occurs.
 * @remark The current implementation only waits for the raw DMIC queue to
 * become ready; it does not consume a data node.
 * @attention Once this API returns success, IMP_DMIC_GetFrame can be called to fetch audio data.
 */
int IMP_DMIC_PollingFrame(int dmicDevId, int dmicChnId, unsigned int timeout_ms);

/**
 * @fn int IMP_DMIC_SetVol(int dmicDevId, int dmicChnId, int dmicVol)
 * Set the DMIC input volume.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] dmicVol Input volume.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The valid range is [-30, 120]; out-of-range values are clamped by the API.
 * @remark -30 means mute, 60 corresponds to 0 dB, and each step changes the level by 0.5 dB.
 * @attention This API directly overwrites the current volume; no Get-before-Set
 * sequence is required. It updates the SDK software volume coefficient and does
 * not issue an ioctl to the DMIC device.
 */
int IMP_DMIC_SetVol(int dmicDevId, int dmicChnId, int dmicVol);

/**
 * @fn int IMP_DMIC_GetVol(int dmicDevId, int dmicChnId, int *dmicVol)
 * Get the DMIC input volume.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[out] dmicVol Output pointer for the volume.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention dmicVol must not be NULL. The output is the SDK's internal software
 * volume value and is trustworthy only after success.
 * @attention The current implementation does not require the device/channel to be
 * enabled, but callers must guarantee dmicDevId >= 0 and dmicChnId >= 0. If no
 * volume has been set, the returned value is the internal default.
 */
int IMP_DMIC_GetVol(int dmicDevId, int dmicChnId, int *dmicVol);

/**
 * @fn int IMP_DMIC_SetGain(int dmicDevId, int dmicChnId, int dmicGain)
 * Set the DMIC input gain.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[in] dmicGain Input gain.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The valid range is [0, 31]; out-of-range values are clamped by the API.
 * @attention Call this API after the device is enabled; the current
 * implementation sends the value directly through the device fd with ioctl.
 * The caller must keep device/channel IDs non-negative because the current
 * implementation checks only the upper bound.
 */
int IMP_DMIC_SetGain(int dmicDevId, int dmicChnId, int dmicGain);

/**
 * @fn int IMP_DMIC_GetGain(int dmicDevId, int dmicChnId, int *dmicGain)
 * Get the DMIC input gain.
 *
 * @param[in] dmicDevId DMIC device ID.
 * @param[in] dmicChnId DMIC channel ID.
 * @param[out] dmicGain Output pointer for the gain.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention dmicGain must not be NULL. The output is the gain value stored inside
 * the SDK and is trustworthy only after success.
 * @attention This API does not reread hardware registers; normally use it after
 * @ref IMP_DMIC_SetGain succeeds. Callers must guarantee dmicDevId >= 0 and
 * dmicChnId >= 0.
 */
int IMP_DMIC_GetGain(int dmicDevId, int dmicChnId, int *dmicGain);

/**
 * @fn int IMP_DMIC_EnableNs(IMPDmicAttr *attr, int mode)
 * Enable noise suppression.
 *
 * @param[in] attr Audio attributes.
 * @param[in] mode Noise suppression level; use 0~3.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark attr->numPerFrm must be an integer multiple of 10 ms. The current
 * implementation always acts on dmicDevId=0, dmicChnId=0.
 * @remark When mode is out of range, the API uses level 3. Higher levels suppress more noise but also remove more voice detail.
 * @attention attr must be valid. The AEC path already includes noise
 * suppression, so NS is usually unnecessary when AEC is enabled.
 */
int IMP_DMIC_EnableNs(IMPDmicAttr *attr, int mode);

/**
 * @fn int IMP_DMIC_DisableNs(void)
 * Disable noise suppression.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark This API clears NS state for dmicDevId=0, dmicChnId=0 and can be
 * used as an idempotent cleanup call.
 * @attention Use this API as the cleanup call paired with IMP_DMIC_EnableNs.
 * Do not start and stop NS concurrently on the same DMIC channel.
 */
int IMP_DMIC_DisableNs(void);

/**
 * @fn int IMP_DMIC_EnableAgc(IMPDmicAttr *attr, IMPAudioAgcConfig agcConfig)
 * Enable automatic gain control.
 *
 * @param[in] attr Audio attributes.
 * @param[in] agcConfig AGC configuration.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark attr->numPerFrm must be an integer multiple of 10 ms. The current
 * implementation always acts on dmicDevId=0, dmicChnId=0.
 * @remark Excessive gain can cause clipping or distortion; tune IMPAudioAgcConfig carefully.
 * @attention attr must be valid. The AEC path already includes AGC, so
 * separate AGC is usually unnecessary when AEC is enabled.
 */
int IMP_DMIC_EnableAgc(IMPDmicAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_DMIC_DisableAgc(void)
 * Disable automatic gain control.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The current implementation always disables AGC state for
 * dmicDevId=0, dmicChnId=0.
 * @attention Use this API as the cleanup call paired with IMP_DMIC_EnableAgc.
 * Keep the DMIC device enabled when calling it; otherwise the current internal
 * state reset path returns failure. Do not start and stop AGC concurrently on
 * the same DMIC channel.
 */
int IMP_DMIC_DisableAgc(void);

/**
 * @fn int IMP_DMIC_EnableHpf(IMPDmicAttr *attr)
 * Enable high-pass filtering.
 *
 * @param[in] attr Audio attributes.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark attr->numPerFrm must be an integer multiple of 10 ms. The current
 * implementation always acts on dmicDevId=0, dmicChnId=0.
 * @attention attr must be valid. Set the cutoff frequency first with
 * IMP_DMIC_SetHpfCoFrequency; enabling checks that the cutoff is in
 * [0, attr->samplerate].
 * @attention The AEC path already includes HPF, so separate HPF is usually unnecessary when AEC is enabled.
 */
int IMP_DMIC_EnableHpf(IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_SetHpfCoFrequency(int cofrequency)
 * Set the high-pass filter cutoff frequency.
 *
 * @param[in] cofrequency Cutoff frequency.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention Configure this before IMP_DMIC_EnableHpf. The current
 * implementation only saves the value; calling it after HPF is already enabled
 * does not reinitialize the active filter.
 * @attention The cutoff must be within the sample-rate range later passed to
 * @ref IMP_DMIC_EnableHpf, namely [0, attr->samplerate]; negative values or values
 * above the sample rate make HPF enable fail.
 */
int IMP_DMIC_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_DMIC_DisableHpf(void)
 * Disable high-pass filtering.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remark The current implementation always disables HPF state for
 * dmicDevId=0, dmicChnId=0.
 * @attention Use this API as the cleanup call paired with IMP_DMIC_EnableHpf.
 * Keep the DMIC device enabled when calling it; otherwise the current internal
 * state reset path returns failure. Do not start and stop HPF concurrently on
 * the same DMIC channel.
 */
int IMP_DMIC_DisableHpf(void);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif
