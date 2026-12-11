/*
 * Audio utils header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_AUDIO_H__
#define __IMP_AUDIO_H__

#include <stdint.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP audio input and output header file
 */

/**
 * @defgroup IMP_Audio
 * @ingroup imp
 * @brief Audio module for capture, playback, encoding, decoding, volume, gain, echo cancellation, and automatic gain control.
 *
 * @section audio_summary 1 overview
 * Audio functions include five modules: audio input, audio output, audio echo cancellation, audio encoding, and audio decoding. \n
 * Audio input and output use Device and Channel concepts. A MIC is an input Device and can contain multiple input Channels. \n
 * A speaker is a playback Device and can contain multiple output Channels. \n
 * The audio API supports one Channel per Device. \n
 * Audio echo cancellation is located in the audio input interface, explicit explanation is embodied in the functional description. \n
 * Audio encoding has built-in support for PT_G711A, PT_G711U, PT_G726, and PT_ADPCM. Register a custom encoder before using an additional encoding format. \n
 * Audio decoding has built-in support for PT_G711A, PT_G711U, PT_G726, and PT_ADPCM. Register a custom decoder before using an additional decoding format. \n

 * @section audio_function_description 2
 * The following is a detailed description of each module
 * @subsection audio_in 2.1 Audio input
 * Valid audio input Device IDs are [0, 1]: 0 for digital MIC and 1 for analog MIC. \n
 * Audio input currently supports Channel 0 only. \n
 * Set the audio input volume, volume range: [-30 ~ 120]. - 30 represents mute, 120 represents the amplification of sound to 30dB, step 0.5dB. 60 means that the volume is set to a critical point,\n
 * in that case ,software does not increase or decrease the volume, when the volume value is less than 60, for each drop of 1, the volume is reduced by 0.5dB; when the volume value is greater than 60, for each rise of 1 the volume is increased by 0.5dB.

 * @subsection audio_out 2.2 Audio output
 * Audio output currently supports Device ID 0 only, corresponding to the default SPK. \n
 * Audio output currently supports Channel 0 only. \n
 * Set the audio output volume, volume range: [-30 ~ 120]. - 30 represents mute, 120 represents the amplification of sound to 30dB, step 0.5dB. 60 means that the volume is set to a critical point,\n
 * in that case ,software does not increase or decrease the volume, when the volume value is less than 60, for each drop of 1, the volume is reduced by 0.5dB; when the volume value is greater than 60, for each rise of 1 the volume is increased by 0.5dB.

 * @subsection audio_aec 2.3 Audio echo cancellation(AEC)
 * Audio echo cancellation function belongs to the audio input interface, so to enable echo cancellation, the audio input device and channel must be enabled first. \n
 * Audio echo cancellation currently supports audio sampling rate of 8K and 16K. A frame data sample number is the multiple of 10ms audio data (e.g., 8K sampling rate, the data fed into: 8000 x 2 / 100 = 160byte integer multiple).\n
 * Audio echo cancellation for different devices and different packages will have different sound effects. \n
 * Adaptive support is not available in Audio Echo Cancellation (the AEC is not automatically configured), so for different devices there will be different echo cancellation parameters, \n
 * The parameter file of the Audio echo cancellation is located in the /etc/webrtc_profile.ini configuration file. \n

 * Profile format. Main tunable parameters are Frame_V and delay_ms. \n
 * [Set_Far_Frame] \n
 * Frame_V=0.3 \n
 * [Set_Near_Frame] \n
 * Frame_V=0.1 \n
 * delay_ms=150 \n
 *
 * [Set_Far_Frame] represents the remote(far-end) parameter, the SPK represents the playback data parameters. \n
 * Fram_V is the playback amplitude scale for echo cancellation. \n
 * [Set_Near_Frame] represents the proximal(near-end) parameter, the MIC represents record data parameters. \n
 * Fram_V is the recording amplitude scale for echo cancellation. \n
 * delay_ms compensates for software, hardware, and acoustic path delay between the speaker and microphone. \n
 * The value represents the time offset between playback data and captured data. \n

 * @subsection audio_enc 2.4 Audio encoding
 * Audio encoding has built-in support for PT_G711A, PT_G711U, PT_G726, and PT_ADPCM. Register a custom encoder with IMP_AENC_RegisterEncoder before using another encoding format.

 * @subsection audio_dec 2.5 Audio decoding
 * Audio decoding has built-in support for PT_G711A, PT_G711U, PT_G726, and PT_ADPCM. Register a custom decoder with IMP_ADEC_RegisterDecoder before using another decoding format.
 *
 * @attention Valid AI IDs are Device 0/1 and Channel 0. Valid AO IDs are Device
 * 0 and Channel 0. Callers must keep these IDs within the documented
 * non-negative ranges.
 * @attention Audio-processing algorithms use process-global handles. The
 * current implementation applies AI algorithms to AI Device 1 Channel 0 and AO
 * algorithms to AO Device 0 Channel 0; it does not support independent
 * algorithm instances per channel.
 * @attention Serialize Get/Release, Enable/Disable, algorithm switches, and
 * volume/gain changes per channel at the caller side. The SDK does not provide
 * a full cross-thread mutual-exclusion contract for every audio API.
 * @{
 */

/**
 * Maximum number of audio frames
 */
#define MAX_AUDIO_FRAME_NUM 50

/**
 * Audio internal and external codec selection
 */
#define SELECT_INTERNAL 0
#define SELECT_EXTERNAL 1
#define SELECT_INTERNAL_MIC_EXTERNAL_SPK  2
#define SELECT_INTERNAL_SPK_EXTERNAL_MIC  3

/**
 * Audio stream blocking type
 */
typedef enum {
	BLOCK = 0,				/**< Blocking mode; only this value selects the blocking path */
	NOBLOCK = 1,			/**< Non-blocking mode; callers should pass only BLOCK or NOBLOCK */
} IMPBlock;

/**
 * Audio sampling rate definition.
 */
typedef enum {
	AUDIO_SAMPLE_RATE_8000	= 8000,		/**< 8KHz sampling rate */
	AUDIO_SAMPLE_RATE_12000 = 12000,	/**< 12KHz sampling rate */
	AUDIO_SAMPLE_RATE_16000 = 16000,	/**< 16KHz sampling rate */
	AUDIO_SAMPLE_RATE_24000 = 24000,	/**< 24KHz sampling rate */
	AUDIO_SAMPLE_RATE_32000 = 32000,	/**< 32KHz sampling rate */
	AUDIO_SAMPLE_RATE_44100 = 44100,	/**< 44.1KHz sampling rate */
	AUDIO_SAMPLE_RATE_48000 = 48000,	/**< 48KHz sampling rate */
	AUDIO_SAMPLE_RATE_96000 = 96000,	/**< 96KHz sampling rate */
} IMPAudioSampleRate;

/**
 * Audio sampling precision definition.
 */
typedef enum {
	AUDIO_BIT_WIDTH_16 = 16,		/**< 16bit sampling precision*/
	AUDIO_BIT_WIDTH_24 = 24,		/**< 24bit sampling precision*/
} IMPAudioBitWidth;

/**
 * Audio channel mode definition.
 */
typedef enum {
	AUDIO_SOUND_MODE_MONO	= 1,	/**< Single channel*/
	AUDIO_SOUND_MODE_STEREO = 2,	/**< Double channel*/
} IMPAudioSoundMode;

/**
 * Audio echo cancellation(AEC) channel select.
 */
typedef enum {
	AUDIO_AEC_CHANNEL_FIRST_LEFT = 0,	/**< the first channel or left channel*/
	AUDIO_AEC_CHANNEL_SECOND_RIGHT = 1,	/**< the second channel or right channel*/
	AUDIO_AEC_CHANNEL_THIRD = 2,	/**< the third channel; not supported by the current IMP_AI_SetChnParam path */
	AUDIO_AEC_CHANNEL_FOURTH = 3,	/**< the fourth channel; not supported by the current IMP_AI_SetChnParam path */
} IMPAudioAecChn;

/**
 * Define audio payload type enumeration.
 */
typedef enum {
	PT_PCM		= 0,	/**< PCM audio payload */
	PT_G711A	= 1,	/**< G.711 A-law audio payload */
	PT_G711U	= 2,	/**< G.711 u-law audio payload */
	PT_G726		= 3,	/**< G.726 audio payload */
	PT_AEC		= 4,	/**< AEC audio payload; not registered in the current built-in AENC/ADEC tables */
	PT_ADPCM	= 5,	/**< ADPCM audio payload; supported by the current built-in AENC/ADEC tables */
	PT_MAX		= 6,	/**< Audio payload type boundary value; built-in types are below this value, and custom codec handles are allocated from this value */
} IMPAudioPalyloadType;

/**
 * Define the processing order of audio recording algorithms.
 */
typedef enum {
	AI_MODULE_NS = 0,	/**< Audio input noise suppression module */
	AI_MODULE_AGC,		/**< Audio input automatic gain control module */
	AI_MODULE_HPF,		/**< Audio input high-pass filter module */
	AI_MODULE_BUTT		/**< Audio input algorithm module boundary value; order entries must be below this value */
} AudioAI_Type;

/**
 * Define the processing order of audio playing algorithms.
 */
typedef enum {
	 AO_MODULE_HPF = 0,	/**< Audio output high-pass filter module */
	 AO_MODULE_AGC,		/**< Audio output automatic gain control module */
	 AO_MODULE_NS,		/**< Audio output noise suppression module */
	 AO_MODULE_BUTT		/**< Audio output algorithm module boundary value; order entries must be below this value */
} AudioAO_Type;

/**
 * Define the decoding method.
 */
typedef enum {
	ADEC_MODE_PACK	 = 0,	/**< Pack decoding; the current ADEC implementation does not read this field */
	ADEC_MODE_STREAM = 1,	/**< Stream decoding; the current ADEC implementation does not read this field */
} IMPAudioDecMode;

/**
 * Audio input and output device attribute.
 */
typedef struct {
	IMPAudioSampleRate samplerate;		/**< Audio sampling rate in Hz; must be a valid value from this enum and must not be 0 */
	IMPAudioBitWidth bitwidth;			/**< Audio sampling precision; AI/AO support 16-bit or 24-bit, while audio algorithms support 16-bit only */
	IMPAudioSoundMode soundmode;		/**< Audio channel mode; AI supports MONO/STEREO, AO currently supports MONO only */
	int frmNum;							/**< Number of cached frames, range [2, MAX_AUDIO_FRAME_NUM]; no default is supplied */
	int numPerFrm;						/**< Number of samples per frame; must be positive. A multiple of 10 ms is recommended; if it is below 40 ms and aligned to 10 ms, AI/AO expands it to 40 ms internally. */
	int chnCnt;							/**< Channel count; AI uses 1 for mono and 2 for stereo, AO currently supports 1 only */
} IMPAudioIOAttr;

/**
 * Audio frame structure.
 */
typedef struct {
	IMPAudioBitWidth bitwidth;			/**< Audio sampling precision; filled by SDK for AI output, should match channel attributes for input */
	IMPAudioSoundMode soundmode;		/**< Audio channel mode; filled by SDK for AI output, should match channel attributes for input */
	uint32_t *virAddr;					/**< Audio frame data virtual address; must be non-NULL for input, SDK-owned for AI output and invalid after Release */
	uint32_t phyAddr;					/**< Audio frame data physical address; not normally used by the current AI/AO software path */
	int64_t timeStamp;					/**< Audio frame timestamp in us; filled by SDK for AI output, currently unused for AO/AENC input */
	int seq;							/**< Audio frame sequence; maintained by SDK for AI output, currently unused for AO/AENC input */
	int len;							/**< Audio frame length in bytes; must be positive for input and not exceed the API's period-size limit */
} IMPAudioFrame;

/**
 * Audio channel parameter structure.
 */
typedef struct {
	int usrFrmDepth;					/**< Audio frame buffer depth, range [2, frmNum]; configure before enabling the AI channel */
	IMPAudioAecChn aecChn;				/**< Audio echo cancellation (AEC) channel select; the current AI path accepts only left/right (0/1) */
	int Rev;							/**< Reserved; currently ignored and should be initialized to 0 */
} IMPAudioIChnParam;

/**
 * Audio output channel buffer state structure.
 */
typedef struct {
	int chnTotalNum;				/**< Total output-channel cache blocks, filled by the SDK */
	int chnFreeNum;					/**< Free cache blocks, filled by the SDK */
	int chnBusyNum;					/**< Busy cache blocks, filled by the SDK */
} IMPAudioOChnState;

/**
 * Define audio stream structure.
 */
typedef struct {
	uint8_t *stream;				/**< Data stream pointer; caller-owned for input streams, SDK-owned for AENC/ADEC output streams and invalid after Release */
	uint32_t phyAddr;				/**< Data stream physical address; not filled by the current software AENC/ADEC GetStream paths */
	int len;						/**< Audio stream length in bytes */
	int64_t timeStamp;				/**< Timestamp in us; not filled by the current ADEC GetStream path */
	int seq;						/**< Audio stream serial number; not filled by the current software AENC/ADEC GetStream paths */
} IMPAudioStream;

/**
 * Define audio encoding channel attribute structure.
 */
typedef struct {
	IMPAudioPalyloadType type;				/**< Audio payload data type; built-ins are PT_G711A/PT_G711U/PT_G726/PT_ADPCM, or a custom handle returned by registration; do not pass PT_AEC or an unregistered value */
	int bufSize;							/**< Internal encoded-output buffer count in frames; must be greater than 0, recommended range [2, MAX_AUDIO_FRAME_NUM] */
	uint32_t *value;						/**< Protocol attribute pointer; the current AENC implementation only stores it and does not pass it to built-in or custom callbacks */
} IMPAudioEncChnAttr;

/**
 * Define the encoder attribute structure.
 */
typedef struct {
	IMPAudioPalyloadType type;		/**< Encoding protocol type; the current registration path does not use this field, the returned handle is the actual type */
	int maxFrmLen;					/**< Maximum code stream length; not used by the current registration/encoding path */
	char name[16];					/**< Encoder name; up to 15 bytes plus the terminating NUL, stored only by the current implementation */
	int (*openEncoder)(void *encoderAttr, void
			*encoder);				/**< Open-encoder callback; may be NULL, called synchronously during channel creation with both arguments NULL */
	int (*encoderFrm)(void *encoder, IMPAudioFrame
			*data, unsigned char *outbuf,int *outLen);	/**< Encode-one-frame callback; must be valid, called synchronously in the IMP_AENC_SendFrame caller thread with encoder set to NULL */
	int (*closeEncoder)(void *encoder);					/**< Close-encoder callback; may be NULL, called synchronously during channel destruction with encoder set to NULL */
} IMPAudioEncEncoder;

/**
 * Define the decoded channel attribute structure.
 */
typedef struct {
	IMPAudioPalyloadType type;			/**< Audio decoding protocol type; built-ins are PT_G711A/PT_G711U/PT_G726/PT_ADPCM, or a custom handle returned by registration; do not pass PT_AEC or an unregistered value */
	int bufSize;						/**< Internal decoded-output buffer count in frames; must be greater than 0, recommended range [2, MAX_AUDIO_FRAME_NUM] */
	IMPAudioDecMode mode;				/**< Decoding mode; the current ADEC implementation stores it but does not use it, so PACK and STREAM have no behavioral difference */
	void *value;						/**< Specific protocol attribute pointer; the current ADEC implementation only stores it and does not pass it to built-in or custom callbacks */
} IMPAudioDecChnAttr;

/**
 * Define decoder attribute structure.
 */
typedef struct {
	IMPAudioPalyloadType type;		/**< Audio decoding protocol type; the current registration path does not use this field, the returned handle is the actual type */
	char name[16];					/**< Audio decoder name; up to 15 bytes plus the terminating NUL, stored only by the current implementation */
	int (*openDecoder)(void *decoderAttr, void
			*decoder);				/**< Open-decoder callback; may be NULL, called synchronously during channel creation with both arguments NULL */
	int (*decodeFrm)(void *decoder, unsigned char
			*inbuf,int inLen, unsigned short *outbuf,int
			*outLen,int *chns);				/**< Decode-one-frame callback; must be valid, called synchronously in the IMP_ADEC_SendStream caller thread with decoder and chns set to NULL */
	int (*getFrmInfo)(void *decoder, void *info);		/**< Get decoded-frame information callback; not called by the current ADEC implementation */
	int (*closeDecoder)(void *decoder);					/**< Close-decoder callback; may be NULL, called synchronously during channel destruction with decoder set to NULL */
} IMPAudioDecDecoder;

/**
 * Define AGC gain structure.
 */
typedef struct {
	int TargetLevelDbfs;	/**< Gain level, the value of [0, 31], this refers to the target volume level, the unit is dB, is negative value. The smaller the value, the greater the volume.*/
	int CompressionGaindB;	/**< Set the maximum gain value, [0, 90], 0 represents no gain, the greater the value, the higher the gain.*/
} IMPAudioAgcConfig;

/**
 * Defines level of noise suppression.
 */
enum Level_ns {
	NS_LOW,			/**< Low level noise suppression*/
	NS_MODERATE,	/**< Medium level noise suppression*/
	NS_HIGH,		/**< High level noise suppression*/
	NS_VERYHIGH		/**< Maximum level noise suppression*/
};

/**
 * Define DRC/EQ structure.
 **/
typedef struct {
   int threshold_low;		/**< Lower DRC threshold */
   int threshold_high;		/**< Upper DRC threshold; it should normally be greater than threshold_low */
   float ratio;			/**< DRC compression ratio; the API requires a value in the 0~1 range */
   int eq_type;			/**< EQ interpolation type: 0 for linear-frequency, 1 for Mel-HTK */
   int freq_low;			/**< Start frequency of the EQ band, in Hz */
   int freq_high;			/**< End frequency of the EQ band, in Hz; must be greater than freq_low */
   int size;				/**< Number of gain samples in EqTable; it should normally be greater than 1 */
   float* EqTable;			/**< EQ gain table in dB; when EQ is enabled it must remain valid until EnableDrcAndEq returns */
} IMPAudioDrcEqConfig;

/**
 * @fn int IMP_AI_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * Set audio input device attribute.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] attr Audio device attribute pointer; must not be NULL. Initialize every field explicitly; all-zero defaults are not valid.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Sample code
 * @code
 * int devID = 1;
 * IMPAudioIOAttr attr;
 * attr.samplerate = AUDIO_SAMPLE_RATE_8000;
 * attr.bitwidth = AUDIO_BIT_WIDTH_16;
 * attr.soundmode = AUDIO_SOUND_MODE_MONO;
 * attr.frmNum = 20;
 * attr.numPerFrm = 400;
 * attr.chnCnt = 1;
 * ret = IMP_AI_SetPubAttr(devID, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "Set Audio in %d attr err: %d\n", devID, ret);
 *		return ret;
 * }
 * @endcode

 * @remarks The AI path requires chnCnt to be 2 when soundmode is AUDIO_SOUND_MODE_STEREO; otherwise chnCnt must be 1.
 * @remarks Set overwrites the whole device attribute and does not require a prior Get. Preserve old fields in caller code if only part of the attribute is changed.
 * @remarks A multiple of 10 ms is recommended for numPerFrm. If it is below 40 ms and aligned to 10 ms, the internal processing size is expanded to 40 ms, while IMP_AI_GetPubAttr still returns the user-configured value.
 *
 * @attention A typical AI sequence is: @ref IMP_AI_SetPubAttr -> @ref IMP_AI_Enable ->
 * @ref IMP_AI_SetChnParam -> @ref IMP_AI_EnableChn -> @ref IMP_AI_PollingFrame /
 * @ref IMP_AI_GetFrame -> @ref IMP_AI_ReleaseFrame -> @ref IMP_AI_DisableChn ->
 * @ref IMP_AI_Disable .
 * @attention Call this API before @ref IMP_AI_Enable ; do not modify the public
 * device attribute after the device has been enabled.
 * @attention attr must not be NULL, and audioDevId must be within the
 * current valid range.
 */
int IMP_AI_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * Get the attribute of the audio input device.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[out] attr Audio device attribute pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The returned numPerFrm is the user-configured value passed to
 * @ref IMP_AI_SetPubAttr , not the internally expanded processing size.
 *
 * @attention attr must be a valid non-NULL output pointer.
 */
int IMP_AI_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_Enable(int audioDevId)
 *
 * Enable the audio input device.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API initializes the capture device and starts
 * the internal capture worker thread.
 * @remarks Repeated calls after a successful enable return success without
 * reinitializing the device.
 *
 * @attention Call @ref IMP_AI_SetPubAttr before enabling the device.
 * @attention Configure and enable AI channels only after this call succeeds; device
 * enablement does not mean any channel can already return frames.
 * @attention The API supports only 16-bit and 24-bit sample
 * widths.
 * @attention audioDevId must be within the current valid range.
 */
int IMP_AI_Enable(int audioDevId);

/**
 * @fn int IMP_AI_Disable(int audioDevId)
 *
 * Disable the audio input device.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API stops the capture worker and releases
 * device-side resources owned by the AI device.
 * @remarks Repeated calls after the device is already disabled return success.
 *
 * @attention Pair this call with @ref IMP_AI_Enable .
 * @attention Before disabling the device, stop caller-owned frame retrieval threads
 * and release every frame obtained through @ref IMP_AI_GetFrame ,
 * @ref IMP_AI_GetFrameAndRef , or @ref IMP_AI_GetFrameAndRaw ; then disable the
 * channel and device.
 * @attention Before the system enters sleep, disable AI first if the device is
 * active.
 * @attention The current implementation only checks audioDevId > MAX_AI_DEV;
 * callers must guarantee audioDevId >= 0.
 */
int IMP_AI_Disable(int audioDevId);

/**
 * @fn int IMP_AI_EnableChn(int audioDevId, int aiChn)
 *
 * Enable an audio input channel.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Channel frame buffers are allocated according to the current device
 * frame size and usrFrmDepth.
 * @remarks When user-sized frame output is enabled, the SDK also prepares
 * temporary staging buffers so @ref IMP_AI_GetFrame can return the configured
 * user frame granularity.
 *
 * @attention Call @ref IMP_AI_Enable first to enable the AI device. The return
 * value of this API does not replace the required call-order check; the channel
 * is usable only after the device and channel have both been enabled in order.
 * @attention Configure channel parameters before enabling the channel;
 * usrFrmDepth must be in the [2, frmNum] range.
 * @attention If raw-frame output will be used, call
 * @ref IMP_AI_EnableGetRaw before enabling the channel so the required buffers
 * are allocated together.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee both audioDevId and aiChn are within the current valid ranges.
 */
int IMP_AI_EnableChn(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_DisableChn(int audioDevId, int aiChn)
 *
 * Disable an audio input channel.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API releases the channel frame buffers,
 * temporary staging buffers, and raw-frame helper state owned by the channel.
 *
 * @attention Pair this call with @ref IMP_AI_EnableChn .
 * @attention Before disabling the channel, stop caller-owned frame retrieval threads
 * and release every outstanding AI frame from this channel. The stop path waits for
 * internal references to drain, so missing release calls can stall teardown or leave
 * resources in an invalid state.
 * @attention After the channel is disabled, frame pointers previously obtained
 * from it must no longer be used.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee audioDevId >= 0 and aiChn >= 0.
 */
int IMP_AI_DisableChn(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_PollingFrame(int audioDevId, int aiChn, unsigned int timeout_ms)
 *
 * Wait for an AI frame to become available.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] timeout_ms Polling timeout in milliseconds.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This call waits for frame readiness only; it does not remove a frame
 * from the channel queue. The timeout is a relative wait time.
 * @remarks The timeout is also reused by later blocking waits inside frame-read
 * helper APIs.
 *
 * @attention After this function succeeds, call @ref IMP_AI_GetFrame or another
 * frame-retrieval API to obtain the data.
 */
int IMP_AI_PollingFrame(int audioDevId, int aiChn, unsigned int timeout_ms);

/**
 * @fn int IMP_AI_GetFrame(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPBlock block)
 *
 * Get one processed audio frame.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] frm Audio frame structure pointer; must not be NULL.
 * @param[in] block Blocking / non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks In BLOCK mode, the call waits until a frame is available. In
 * non-blocking mode, it returns failure when no frame is ready.
 * @remarks In user-sized frame mode, the SDK repacks data to the
 * user-configured numPerFrm size. For 24-bit capture, samples are returned as
 * packed 3-byte PCM data.
 *
 * @attention The returned buffer is owned by the SDK. Do not free it or retain
 * it after release.
 * @attention After every successful call, release the frame with
 * @ref IMP_AI_ReleaseFrame .
 * @attention Do not call multiple frame retrieval APIs concurrently on the same
 * AI channel; the current implementation uses channel staging state to remember
 * the node to release.
 */
int IMP_AI_GetFrame(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPBlock block);

/**
 * @fn int IMP_AI_ReleaseFrame(int audioDevId, int aiChn, IMPAudioFrame *frm)
 *
 * Release a frame previously obtained from AI.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] frm Audio frame structure pointer; must be the original structure
 * returned by the matching successful frame retrieval API.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This returns the underlying SDK-owned frame buffer to the channel so
 * it can be reused.
 *
 * @attention Call this exactly once for each successful
 * @ref IMP_AI_GetFrame , @ref IMP_AI_GetFrameAndRaw , or
 * @ref IMP_AI_GetFrameAndRef acquisition.
 * @attention The SDK buffer referenced by frm->virAddr becomes invalid immediately after release.
 */
int IMP_AI_ReleaseFrame(int audioDevId, int aiChn, IMPAudioFrame *frm);

/**
 * @fn int IMP_AI_SetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)
 *
 * Set audio input channel parameters.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn audio input channel number; currently only 0 is supported.
 * @param[in] chnParam audio channel parameter pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * int chnID = 0;
 * IMPAudioIChnParam chnParam;
 * chnParam.usrFrmDepth = 20;
 * ret = IMP_AI_SetChnParam(devID, chnID, &chnParam);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "set ai %d channel %d attr err: %d\n", devID, chnID, ret);
 *		return ret;
 * }
 * @endcode
 *
 * @remarks The AI path requires the device to be enabled first, usrFrmDepth to be in [2, frmNum], and aecChn to use only left/right (0/1).
 * @remarks Set overwrites the channel parameters and does not require a prior Get. The current Get API returns only usrFrmDepth, so it cannot preserve the full previous parameter set.
 *
 * @attention Call this API after enabling the AI device and before IMP_AI_EnableChn.
 * @attention chnParam must not be NULL.
 */
int IMP_AI_SetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam);

/**
 * @fn int IMP_AI_GetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)
 *
 * Set audio input channel parameters
 *
 * @param[in] audioDevId audio device number; current valid range is [0, 1].
 * @param[in] aiChn audio input channel number; currently only 0 is supported.
 * @param[out] chnParam audio channel parameters; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API fills only usrFrmDepth; aecChn and Rev are not returned by this API.
 *
 * @attention chnParam must be a valid output pointer; the current implementation writes to it directly.
 */
int IMP_AI_GetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam);

/**
 * @fn int IMP_AI_EnableAec(int AiDevId, int aiChn, int AoDevId, int aoChn)
 *
 * Enable audio echo cancellation feature of the specified audio input and audio output.
 *
 * @param[in] AiDevId Audio input device number used for echo cancellation; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number used for echo cancellation; currently only 0 is supported.
 * @param[in] AoDevId Audio output device number used as the echo reference; pass 0.
 * @param[in] aoChn Audio output channel number used as the echo reference; pass 0.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The Audio echo cancellation for different devices and different packages will have different sound effects.
 * @remarks Adaptive support is not available in Audio Echo Cancellation (the AEC is not automatically configured), so for different devices there will be different echo cancellation parameters, \n
 * @remarks Only use the functional effect is not really good.
 * @remarks The parameter file of the Audio echo cancellation is located in the /etc/webrtc_profile.ini configuration file. \n

 * @remarks Profile format. Main tunable parameters are Frame_V and delay_ms. \n
 * @remarks [Set_Far_Frame] \n
 * @remarks Frame_V=0.3 \n
 * @remarks [Set_Near_Frame] \n
 * @remarks Frame_V=0.1 \n
 * @remarks delay_ms=150 \n
 *
 * @remarks [Set_Far_Frame] represents the remote(far-end) parameter, the SPK represents the playback data parameters. \n
 * @remarks Fram_V is the playback amplitude scale for echo cancellation. \n
 * @remarks [Set_Near_Frame] represents the proximal(near-end) parameter, the MIC represents record data parameters. \n
 * @remarks Fram_V is the recording amplitude scale for echo cancellation. \n
 * @remarks delay_ms compensates for software, hardware, and acoustic path delay between the speaker and microphone. \n
 * @remarks The value represents the time offset between playback data and captured data. \n
 *
 * @attention The API validates AiDevId and aiChn and requires the AI device/channel to be enabled; enable the AO reference path before using it for echo cancellation. \n
 * When the audio input channel is closed, AEC is also disabled. Enable AEC again before reuse.
 * @attention Only 16-bit AI audio is supported and the AI frame length must be
 * an integer multiple of 10 ms. Built-in AEC and reference-frame retrieval are
 * mutually exclusive on the same AI channel.
 */
int IMP_AI_EnableAec(int AiDevId, int aiChn, int AoDevId, int aoChn);

/**
 * @fn int IMP_AI_Set_WebrtcProfileIni_Path(char *path)
 *
 * Set the directory that contains webrtc_profile.ini.
 *
 * @param[in] path Directory path that holds the profile file; NULL keeps the default path.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The filename is fixed to webrtc_profile.ini; callers provide only
 * the parent directory and the SDK appends the filename automatically.
 * @remarks The selected profile path is used by AEC and the profile-driven
 * audio algorithm enable APIs.
 *
 * @attention Call this before @ref IMP_AI_EnableAec ,
 * @ref IMP_AI_EnableAlgo , or @ref IMP_AO_EnableAlgo when a non-default profile
 * location is required.
 * @attention Non-NULL path must refer to an existing directory and must fit,
 * together with the fixed filename, into the internal 128-byte buffer.
 */
int IMP_AI_Set_WebrtcProfileIni_Path(char *path);


/**
 * @fn int IMP_AI_DisableAec(int aiDevId, int aiChn)
 *
 * Disable built-in AEC for the specified AI channel.
 *
 * @param[in] aiDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API releases the internal AEC handle together
 * with the playback reference buffers allocated for echo cancellation.
 *
 * @attention Pair this call with @ref IMP_AI_EnableAec .
 * @attention The AI device and channel must still be enabled when disabling AEC.
 */
int IMP_AI_DisableAec(int aiDevId, int aiChn);

/**
 * @fn int IMP_AI_EnableNs(IMPAudioIOAttr *attr, int mode)
 *
 * Enable specified audio input noise suppression.
 *
 * @param[in] attr Audio attributes used to initialize noise suppression; must not be NULL.
 * @param[in] mode Noise suppression level 0 ~ 3, see Level_ns; out-of-range values are clamped to 3 by the current implementation.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The mode parameter of noise suppression represents the noise suppression level (range [0 ~ 3]), the higher the level, the cleaner the noise suppression.
 * @remarks Stronger noise suppression removes more noise and can reduce speech detail; choose the level according to the target audio quality.
 * @remarks The current implementation always operates on the AI Device 1 Channel 0 algorithm state.
 *
 * @attention Audio echo cancellation contains the noise suppression function, if the audio echo cancellation is enabled, it is not required to enable the noise suppression.
 * @attention Only 16-bit audio is supported. The frame length must be an integer multiple of 10 ms. Supported sample rates are 8 kHz, 16 kHz, 32 kHz, and 48 kHz.
 * @attention attr must not be NULL.
 */
int IMP_AI_EnableNs(IMPAudioIOAttr *attr, int mode);

/**
 * @fn int IMP_AI_DisableNs(void)
 *
 * Disable AI noise suppression.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API releases the internal NS processing state
 * and any temporary floating-point work buffers allocated for it.
 *
 * @attention Pair this call with @ref IMP_AI_EnableNs .
 */
int IMP_AI_DisableNs(void);

/**
 * @fn int IMP_AI_EnableHs(void)
 *
 * Enable AI howling suppression.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API enables the howling-suppression module on
 * the default AI processing path.
 * @remarks The current implementation uses the AI Device 1 Channel 0 attributes and algorithm state.
 *
 * @attention Only 16-bit AI audio is supported.
 * @attention The configured AI frame length must be an integer multiple of
 * 10 ms.
 */
int IMP_AI_EnableHs(void);

/**
 * @fn int IMP_AI_DisableHs(void)
 *
 * Disable AI howling suppression.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API releases the internal howling-suppression
 * handle and clears the enable state.
 *
 * @attention Pair this call with @ref IMP_AI_EnableHs .
 */
int IMP_AI_DisableHs(void);

/**
 * @fn int IMP_AI_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig)
 *
 * Enable automatic gain of audio input.
 *
 * @param[in] attr Audio attributes used to initialize automatic gain; must not be NULL.
 * @param[in] agcConfig Automatic gain parameter configuration, configuration magnification.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Note the configuration of the AGC. agcConfig amplification's main parameters have their own configuration, check the specific gain IMPAudioAgcConfig instructions.
 * @remarks AGC amplifies audio. Invalid gain parameters can cause clipping or audible distortion.
 * @remarks The current implementation always operates on the AI Device 1 Channel 0 algorithm state.
 *
 * @attention Audio echo cancellation contains the AGC function, which means it is not required to perform automatic gain if the echo cancellation is enabled.
 * @attention Only 16-bit audio is supported. The frame length must be an integer multiple of 10 ms. Supported sample rates are 8 kHz, 16 kHz, 32 kHz, and 48 kHz.
 * @attention attr must not be NULL.
 */
int IMP_AI_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_AI_DisableAgc(void)
 *
 * Disable AI automatic gain control.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API frees the AGC handle and clears the AI
 * AGC enable state.
 *
 * @attention Pair this call with @ref IMP_AI_EnableAgc .
 */
int IMP_AI_DisableAgc(void);

/**
 * @fn int IMP_AO_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig)
 *
 * Enable audio output automatic gain feature.
 *
 * @param[in] attr Audio attributes used to initialize automatic gain; must not be NULL.
 * @param[in] agcConfig automatic gain parameter configuration, configuration magnification.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks agcConfig amplification's main parameters have their own configuration, check the specific gain IMPAudioAgcConfig instructions.
 * @remarks AGC amplifies audio. Invalid gain parameters can cause clipping or audible distortion.
 * @remarks The current implementation always operates on the AO Device 0 Channel 0 algorithm state.
 *
 * @attention Audio echo cancellation contains the AGC function, which means it is not required to perform automatic gain if the echo cancellation is enabled.
 * @attention Only 16-bit audio is supported. The frame length must be an integer multiple of 10 ms. Supported sample rates are 8 kHz, 16 kHz, 32 kHz, and 48 kHz.
 * @attention attr must not be NULL.
 */
int IMP_AO_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_AO_DisableAgc(void)
 *
 * Disable AO automatic gain control.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API frees the AO-side AGC handle and clears
 * the AO AGC enable state.
 *
 * @attention Pair this call with @ref IMP_AO_EnableAgc .
 */
int IMP_AO_DisableAgc(void);

/**
 * @fn int IMP_AI_EnableHpf(IMPAudioIOAttr *attr)
 *
 * Enable AI high-pass filtering.
 *
 * @param[in] attr Audio attributes used to initialize the filter; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API creates the filter with the cutoff value
 * previously configured through @ref IMP_AI_SetHpfCoFrequency .
 * @remarks The current implementation always operates on the AI Device 1 Channel 0 algorithm state; the cutoff range is [0, samplerate].
 *
 * @attention Only 16-bit AI audio is supported.
 * @attention The configured AI frame length must be an integer multiple of
 * 10 ms.
 * @attention attr must not be NULL.
 */
int IMP_AI_EnableHpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_SetHpfCoFrequency(int cofrequency)
 *
 * Set the AI high-pass filter cutoff frequency.
 *
 * @param[in] cofrequency High-pass cutoff frequency in Hz.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The configured value is consumed when the HPF module is enabled.
 * @remarks The value is stored in AI Device 1 Channel 0 state; the range is checked by @ref IMP_AI_EnableHpf .
 *
 * @attention Set the cutoff before calling @ref IMP_AI_EnableHpf .
 */
int IMP_AI_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AI_DisableHpf(void)
 *
 * Disable AI high-pass filtering.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API clears the AI HPF enable state and drops
 * the associated processing entry points.
 *
 * @attention Pair this call with @ref IMP_AI_EnableHpf .
 */
int IMP_AI_DisableHpf(void);

/**
 * @fn int IMP_AO_EnableHpf(IMPAudioIOAttr *attr)
 *
 * Enable AO high-pass filtering.
 *
 * @param[in] attr Audio attributes used to initialize the filter; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API creates the filter with the cutoff value
 * previously configured through @ref IMP_AO_SetHpfCoFrequency .
 * @remarks The current implementation always operates on the AO Device 0 Channel 0 algorithm state; the cutoff range is [0, samplerate].
 *
 * @attention Only 16-bit AO audio is supported.
 * @attention The configured AO frame length must be an integer multiple of
 * 10 ms.
 * @attention attr must not be NULL.
 */
int IMP_AO_EnableHpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_SetHpfCoFrequency(int cofrequency)
 *
 * Set the AO high-pass filter cutoff frequency.
 *
 * @param[in] cofrequency High-pass cutoff frequency in Hz.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The configured value is consumed when the HPF module is enabled.
 * @remarks The value is stored in AO Device 0 Channel 0 state; the range is checked by @ref IMP_AO_EnableHpf .
 *
 * @attention Set the cutoff before calling @ref IMP_AO_EnableHpf .
 */
int IMP_AO_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AO_DisableHpf(void)
 *
 * Disable AO high-pass filtering.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API clears the AO HPF enable state and drops
 * the associated processing entry points.
 *
 * @attention Pair this call with @ref IMP_AO_EnableHpf .
 */
int IMP_AO_DisableHpf(void);

/**
 * @fn int IMP_AO_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * Set audio output device attributes.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] attr Audio output device attribute pointer; must not be NULL. Initialize every field explicitly; all-zero defaults are not valid.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The AO path supports AUDIO_SOUND_MODE_MONO
 * only.
 * @remarks Set overwrites the whole device attribute block. A prior Get is not required; callers that want partial modification must preserve old values themselves.
 * @remarks A multiple of 10 ms is recommended for numPerFrm. If it is below
 * 40 ms and aligned to 10 ms, the internal processing size is expanded to
 * 40 ms.
 *
 * @attention Call this function before @ref IMP_AO_Enable .
 * @attention attr must not be NULL.
 */
int IMP_AO_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * Get audio output device attributes.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[out] attr Audio output device attribute pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The returned numPerFrm is the user-configured value passed to
 * @ref IMP_AO_SetPubAttr , not the internally expanded processing size.
 *
 * @attention attr must be a valid output pointer; the current implementation writes through it directly.
 */
int IMP_AO_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_Enable(int audioDevId)
 *
 * Enable the audio output device.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API initializes the playback device.
 * @remarks Repeated calls after a successful enable return success without
 * reinitializing the device.
 *
 * @attention Call @ref IMP_AO_SetPubAttr before enabling the device.
 */
int IMP_AO_Enable(int audioDevId);

/**
 * @fn int IMP_AO_Disable(int audioDevId)
 *
 * Disable the audio output device.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API deinitializes the playback device and may
 * also release shared audio-process resources when no capture path still uses
 * them.
 * @remarks Repeated calls after the device is already disabled return success.
 *
 * @attention Pair this call with @ref IMP_AO_Enable. Stop sender threads and
 * disable all AO channels first; otherwise channel buffer and playback-state
 * teardown order is ambiguous.
 */
int IMP_AO_Disable(int audioDevId);

/**
 * @fn int IMP_AO_EnableChn(int audioDevId, int aoChn)
 *
 * Enable an audio output channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API allocates the temporary playback buffer
 * used to assemble one device frame before it is queued for output.
 * @remarks For 24-bit playback, an extra staging buffer is allocated to expand
 * packed 3-byte samples into the internal layout.
 *
 * @attention Call @ref IMP_AO_Enable first to enable the AO device. The return
 * value of this API does not replace the required call-order check. Typical order:
 * IMP_AO_SetPubAttr -> IMP_AO_Enable -> IMP_AO_EnableChn ->
 * IMP_AO_SendFrame.
 */
int IMP_AO_EnableChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_DisableChn(int audioDevId, int aoChn)
 *
 * Disable an audio output channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API stops the channel and releases the
 * temporary playback buffers and per-channel processing helpers.
 *
 * @attention Pair this call with @ref IMP_AO_EnableChn. Stop sending new frames
 * to this channel first; call @ref IMP_AO_ClearChnBuf first when queued but
 * unplayed data should be dropped.
 */
int IMP_AO_DisableChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_SendFrame(int audioDevId, int aoChn, IMPAudioFrame *data, IMPBlock block)
 *
 * Send one audio frame to AO.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in,out] data Audio frame structure pointer; must not be NULL. virAddr must point to at least len bytes of PCM data.
 * @param[in] block Blocking / non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Frames smaller than one device period are accumulated internally
 * until a complete playback period is ready.
 * @remarks For 24-bit playback, the input must be packed 3-byte PCM data; the
 * SDK expands it to the internal 4-byte processing layout before queuing.
 * @remarks Input data is copied during this call; after return, the caller may reuse or free the input buffer.
 *
 * @attention Enable both the AO device and channel before calling this API.
 * @attention In blocking mode, each wait for an empty AO buffer uses an internal timeout of about 5 seconds; timeout may return failure.
 * @attention The current 24-bit path modifies data->virAddr and data->len; pass a structure copy if the original values must be preserved.
 */
int IMP_AO_SendFrame(int audioDevId, int aoChn, IMPAudioFrame *data, IMPBlock block);

/**
 * @fn int IMP_AO_PauseChn(int audioDevId, int aoChn)
 *
 * Pause an audio output channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API requests pause and then waits for the AO
 * worker to acknowledge it.
 *
 * @attention The wait is finite; the API polls for pause
 * completion for about 3 seconds before giving up.
 */
int IMP_AO_PauseChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_ResumeChn(int audioDevId, int aoChn)
 *
 * Resume an audio output channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This clears the AO pause state and allows queued playback to
 * continue.
 *
 * @attention Use this to resume a channel that was paused by
 * @ref IMP_AO_PauseChn .
 */
int IMP_AO_ResumeChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_ClearChnBuf(int audioDevId, int aoChn)
 *
 * Clear the cached audio data of an AO channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API clears both the SDK software queue and
 * the underlying device buffer.
 * @remarks The channel status counters are reset to a fully free-buffer state.
 *
 * @attention Pending audio data in the channel is discarded.
 */
int IMP_AO_ClearChnBuf(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_QueryChnStat(int audioDevId, int aoChn, IMPAudioOChnState *status)
 *
 * Query AO channel buffer status.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[out] status Cache state structure pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The returned structure is a snapshot copied from the channel's
 * cached status counters.
 *
 * @attention status must be a valid output pointer; the current implementation writes through it directly.
 */
int IMP_AO_QueryChnStat(int audioDevId, int aoChn, IMPAudioOChnState *status);

/**
 * @fn int IMP_AENC_CreateChn(int AeChn, IMPAudioEncChnAttr *attr)
 *
 * Create audio encode channel.
 *
 * @param[in] AeChn Channel number; currently usable range is [0, 4].
 * @param[in] attr Audio encode channel attribute pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * int AeChn = 0;
 * IMPAudioEncChnAttr attr;
 * attr.type = PT_G711A;
 * attr.bufSize = 20;
 * ret = IMP_AENC_CreateChn(AeChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "Audio encode create channel failed\n");
 *		return ret;
 * }
 * @endcode
 *
 * @remarks The current implementation copies only attr->type,
 * attr->bufSize, and attr->value.
 * @remarks attr->bufSize is used as the internal buffer-node count and must
 * be positive; the recommended range is [2, MAX_AUDIO_FRAME_NUM].
 *
 * @attention The current SDK has built-in support for PT_G711A, PT_G711U,
 * PT_G726, and PT_ADPCM encoding. Register a custom encoder with
 * @ref IMP_AENC_RegisterEncoder before using another format.
 * @attention The valid AENC channel range is 0 <= AeChn < 5, and every AENC
 * API call must follow that range.
 * @attention Pass only a built-in registered type or a handle returned
 * successfully by @ref IMP_AENC_RegisterEncoder as attr->type.
 */
 int IMP_AENC_CreateChn(int AeChn, IMPAudioEncChnAttr *attr);

/**
 * @fn int IMP_AENC_DestroyChn(int AeChn)
 *
 * Destroy an audio encode channel.
 *
 * @param[in] AeChn Channel number; currently usable range is [0, 4].
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API closes the encoder callback instance,
 * disables the channel, frees the encoded-stream buffer queue, and destroys the
 * channel mutex.
 *
 * @attention Pair this call with @ref IMP_AENC_CreateChn .
 */
int IMP_AENC_DestroyChn(int AeChn);

/**
 * @fn int IMP_AENC_SendFrame(int aeChn, IMPAudioFrame *frm)
 *
 * Send one PCM frame to an audio encode channel.
 *
 * @param[in] aeChn Channel number; currently usable range is [0, 4].
 * @param[in] frm Audio frame structure pointer; must not be NULL.
 * frm->virAddr must point to at least frm->len bytes of PCM data.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API waits until an empty encoded-stream
 * buffer is available, encodes the frame into that buffer, and then queues the
 * result for stream retrieval.
 * @remarks There is no timeout parameter. The input frame is read only during
 * this call; after return, the caller may reuse or free frm and its data
 * buffer.
 *
 * @attention The encode channel must already be created and enabled.
 */
int IMP_AENC_SendFrame(int aeChn, IMPAudioFrame *frm);

/**
 * @fn int IMP_AENC_PollingStream(int AeChn, unsigned int timeout_ms)
 *
 * Wait for an encoded audio stream to become available.
 *
 * @param[in] AeChn Audio encode channel number; currently usable range is [0, 4].
 * @param[in] timeout_ms Polling timeout in milliseconds. The implementation
 * checks every 20 ms; 0 means one immediate check and returns timeout failure
 * if no data is ready.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API checks for ready encoded output every
 * 20 ms until data arrives or the timeout expires.
 * @remarks A successful return only reports that data is ready; it does not
 * consume the buffer node.
 *
 * @attention After success, call @ref IMP_AENC_GetStream to fetch the stream.
 */
int IMP_AENC_PollingStream(int AeChn, unsigned int timeout_ms);

/**
 * @fn int IMP_AENC_GetStream(int aeChn, IMPAudioStream *stream ,IMPBlock block)
 *
 * Get one encoded audio stream buffer.
 *
 * @param[in] aeChn Channel number; currently usable range is [0, 4].
 * @param[out] stream Encoded audio stream descriptor; must not be NULL.
 * @param[in] block Blocking / non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks In BLOCK mode, the call loops until encoded output is available.
 * On success, it fills the stream pointer, length, and a retrieval timestamp.
 * @remarks In NOBLOCK mode, the current implementation also returns 0 when
 * no data is ready, but does not fill valid stream contents. For a
 * non-blocking flow, call @ref IMP_AENC_PollingStream first and continue only
 * after it succeeds.
 * @remarks stream->stream points to an SDK-owned encoded buffer and remains
 * valid until Release; copy it if it must be retained.
 *
 * @attention Call @ref IMP_AENC_ReleaseStream only when this API has filled
 * stream->stream with a valid SDK buffer. In NOBLOCK mode, a 0 return with no
 * data must not be released with an unfilled stream object.
 */
int IMP_AENC_GetStream(int aeChn, IMPAudioStream *stream ,IMPBlock block);

/**
 * @fn int IMP_AENC_ReleaseStream(int aeChn,IMPAudioStream *stream)
 *
 * Release a stream buffer obtained from an audio encode channel.
 *
 * @param[in] aeChn Channel number; currently usable range is [0, 4].
 * @param[in] stream Encoded audio stream descriptor; must not be NULL and must
 * come from a previous successful @ref IMP_AENC_GetStream call.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API derives the SDK buffer node from stream->stream and
 * returns the underlying buffer node to the
 * encoder channel's empty-queue pool.
 *
 * @attention Call this exactly once for each successful
 * @ref IMP_AENC_GetStream . Do not modify, replace, or copy stream->stream
 * and then use the changed value for Release; do not access it after Release.
 */
int IMP_AENC_ReleaseStream(int aeChn,IMPAudioStream *stream);

/**
 * @fn int IMP_AENC_RegisterEncoder(int *handle, IMPAudioEncEncoder *encoder)
 *
 * Register encoder
 *
 * @param[out] handle Encoder type handle allocated by the SDK; must not be NULL.
 * @param[in] encoder Encoder attribute structure; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * int handle_g711a = 0;
 * IMPAudioEncEncoder my_encoder;
 * my_encoder.maxFrmLen = 1024;
 * snprintf(my_encoder.name, sizeof(my_encoder.name), "%s", "MY_G711A");
 * my_encoder.openEncoder = NULL; // Encoder callback function
 * my_encoder.encoderFrm = MY_G711A_Encode_Frm; // Encoder callback function
 * my_encoder.closeEncoder = NULL; // Encoder callback function
 *
 * ret = IMP_AENC_RegisterEncoder(&handle_g711a, &my_encoder);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "IMP_AENC_RegisterEncoder failed\n");
 *		return ret;
 * }
 *
 * // use encoder
 * int AeChn = 0;
 * IMPAudioEncChnAttr attr;
 * attr.type = handle_g711a; // The encoder type is equal to the value of the handle_g711a returned by the successfully registered.
 * attr.bufSize = 20;
 * ret = IMP_AENC_CreateChn(AeChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "imp audio encode create channel failed\n");
 *		return ret;
 * }
 * @endcode
 *
 * @remarks The current implementation supports up to 5 additional custom
 * encoders and copies the encoder structure into the SDK's internal table.
 *
 * @attention After registration, the caller may release or reuse the
 * encoder structure itself, but the callback function code must remain valid
 * until unregistration. Use the returned handle as IMPAudioEncChnAttr::type
 * when creating an AENC channel.
 * @attention Custom handles are in [PT_MAX, PT_MAX + 5). encoder->encoderFrm
 * must be valid; a channel created with no encode callback will not produce
 * valid encoded data when frames are sent.
 */
 int IMP_AENC_RegisterEncoder(int *handle, IMPAudioEncEncoder *encoder);

/**
 * @fn int IMP_AENC_UnRegisterEncoder(int *handle)
 *
 * Unregister a custom audio encoder.
 *
 * @param[in] handle Registration handle returned by @ref IMP_AENC_RegisterEncoder;
 * must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks After unregistration, the handle can no longer be used as the
 * encoder type of newly created AENC channels.
 *
 * @attention Destroy any AENC channel that uses this custom encoder before
 * calling this API.
 * @attention Pass only the original handle returned successfully by
 * @ref IMP_AENC_RegisterEncoder.
 */
 int IMP_AENC_UnRegisterEncoder(int *handle);

/**
 * @fn int IMP_ADEC_CreateChn(int AdChn, IMPAudioDecChnAttr *attr)
 *
 * Create an audio decode channel.
 *
 * @param[in] AdChn Channel number; currently usable range is [0, 4].
 * @param[in] attr Channel attribute pointer; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * int adChn = 0;
 * IMPAudioDecChnAttr attr;
 * attr.type = PT_G711A;
 * attr.bufSize = 20;
 * attr.mode = ADEC_MODE_PACK;
 * ret = IMP_ADEC_CreateChn(adChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "imp audio decoder create channel failed\n");
 *		return ret;
 * }
 * @endcode
 *
 * @remarks The current implementation copies only attr->type,
 * attr->bufSize, and attr->value; attr->mode does not affect current
 * decode behavior.
 * @remarks attr->bufSize is used as the internal buffer-node count and must
 * be positive; the recommended range is [2, MAX_AUDIO_FRAME_NUM].
 *
 * @attention attr->type must identify a built-in decoder or a custom
 * decoder registered by @ref IMP_ADEC_RegisterDecoder. A channel cannot be
 * created again until it has been destroyed.
 * @attention The valid ADEC channel range is 0 <= AdChn < 5, and every ADEC
 * API call must follow that range.
 * @attention Pass only a built-in registered type or a handle returned
 * successfully by @ref IMP_ADEC_RegisterDecoder as attr->type.
 */
 int IMP_ADEC_CreateChn(int AdChn, IMPAudioDecChnAttr *attr);

/**
 * @fn int IMP_ADEC_DestroyChn(int AdChn)
 *
 * Destroy an audio decode channel.
 *
 * @param[in] AdChn Channel number; currently usable range is [0, 4].
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API releases the channel's software decode queue and related
 * channel resources.
 *
 * @attention Release all decoded buffers obtained from
 * @ref IMP_ADEC_GetStream before destroying the channel.
 */
 int IMP_ADEC_DestroyChn(int AdChn);

/**
 * @fn int IMP_ADEC_SendStream(int AdChn, IMPAudioStream *stream, IMPBlock block)
 *
 * Send audio stream to audio decoding channel.
 *
 * @param[in] AdChn Channel number; currently usable range is [0, 4].
 * @param[in] stream Encoded audio stream; must not be NULL. stream->stream
 * must point to at least stream->len bytes of encoded data.
 * @param[in] block Blocking / non blocking identifier; currently ignored by
 * the implementation.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * while(1) {
 *		// Get the data that needs to be decoded
 *		ret = fread(buf_g711, 1, IMP_AUDIO_BUF_SIZE/2, file_g711);
 *		if(ret < IMP_AUDIO_BUF_SIZE/2)
 *			break;
 *
 *		// Send decoding stream
 *		IMPAudioStream stream_in;
 *		stream_in.stream = (uint8_t *)buf_g711;
 *		stream_in.len = ret;
 *		ret = IMP_ADEC_SendStream(adChn, &stream_in, BLOCK);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio encode send frame failed\n");
 *			return ret;
 *		}
 *
 *		// Get decoded data
 *		IMPAudioStream stream_out;
 *		ret = IMP_ADEC_GetStream(adChn, &stream_out, BLOCK);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio decoder get stream failed\n");
 *			return ret;
 *		}
 *
 *		// Use decoded data
 *		fwrite(stream_out.stream, 1, stream_out.len, file_pcm);
 *
 *		// Release decoded data
 *		ret = IMP_ADEC_ReleaseStream(adChn, &stream_out);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio decoder release stream failed\n");
 *			return ret;
 *		}
 * }
 * @endcode
 *
 * @remarks The current implementation always waits until an internal free
 * decoded-output buffer is available and has no timeout parameter. The input
 * stream is read only during this call; after return, the caller may reuse or
 * free the input buffer.
 *
 * @attention The channel keeps decoded PCM in an internal queue. Drain it with
 * @ref IMP_ADEC_GetStream and @ref IMP_ADEC_ReleaseStream promptly, otherwise
 * this call may wait for free queue space before returning.
 */
 int IMP_ADEC_SendStream(int AdChn, IMPAudioStream *stream, IMPBlock block);

/**
 * @fn int IMP_ADEC_PollingStream(int AdChn, unsigned int timeout_ms)
 *
 * Polling decode audio stream cache.
 *
 * @param[in] AdChn Audio decode input channel number; currently usable range is [0, 4].
 * @param[in] timeout_ms Polling timeout in milliseconds. The implementation
 * checks every 20 ms; 0 means one immediate check and returns timeout failure
 * if no data is ready.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Use this API when a timeout-based wait for decoded PCM is required to
 * become available.
 * @remarks A successful return only reports that data is ready; it does not
 * consume the buffer node.
 *
 * @attention Call this API before @ref IMP_ADEC_GetStream when using a
 * non-blocking workflow.
 */
int IMP_ADEC_PollingStream(int AdChn, unsigned int timeout_ms);

/**
 * @fn int IMP_ADEC_GetStream(int adChn, IMPAudioStream *stream ,IMPBlock block)
 *
 * Get the decoded stream.
 *
 * @param[in] adChn Channel number; currently usable range is [0, 4].
 * @param[out] stream Receives the decoded PCM buffer; must not be NULL.
 * @param[in] block Blocking / non blocking identifier.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks stream->stream points to an SDK-owned buffer. Copy the data if it
 * must remain valid after @ref IMP_ADEC_ReleaseStream.
 * @remarks The returned stream contains decoded PCM payload and length only.
 * @remarks In NOBLOCK mode, the current implementation also returns 0 when
 * no data is ready, but does not fill valid stream contents. For a
 * non-blocking flow, call @ref IMP_ADEC_PollingStream first and continue only
 * after it succeeds.
 *
 * @attention Call @ref IMP_ADEC_ReleaseStream only when this API has filled
 * stream->stream with a valid SDK buffer. In NOBLOCK mode, a 0 return with no
 * data must not be released with an unfilled stream object.
 */
int IMP_ADEC_GetStream(int adChn, IMPAudioStream *stream ,IMPBlock block);

/**
 * @fn int IMP_ADEC_ReleaseStream(int adChn,IMPAudioStream *stream)
 *
 * Release of the stream from the audio decoding channel.
 *
 * @param[in] adChn Channel number; currently usable range is [0, 4].
 * @param[in] stream Stream previously obtained from
 * @ref IMP_ADEC_GetStream; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API derives the SDK buffer node from stream->stream and
 * returns the SDK-owned decoded buffer to the channel queue for reuse.
 *
 * @attention Do not modify, replace, or copy stream->stream and then use the
 * changed value for Release; do not access it after this call returns.
 */
int IMP_ADEC_ReleaseStream(int adChn,IMPAudioStream *stream);

/**
 * @fn int IMP_ADEC_ClearChnBuf(int AdChn)
 *
 * Clears the current audio data cache in the audio decode channel.
 *
 * @param[in] AdChn Channel number; currently usable range is [0, 4].
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API clears decoded PCM frames currently buffered in the
 * channel's software queue.
 *
 * @attention Call this API only after all outstanding buffers returned by
 * @ref IMP_ADEC_GetStream have been released.
 */
 int IMP_ADEC_ClearChnBuf(int AdChn);

/**
 * @fn int IMP_ADEC_RegisterDecoder(int *handle, IMPAudioDecDecoder *decoder)
 *
 * Register a custom audio decoder.
 *
 * @param[out] handle Receives the decoder type handle assigned by the SDK; must not be NULL.
 * @param[in] decoder Decoder callback description; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks sample code
 * @code
 * int handle_g711a = 0;
 * IMPAudioDecDecoder my_decoder;
 * snprintf(my_decoder.name, sizeof(my_decoder.name), "%s", "MY_G711A");
 * my_decoder.openDecoder = NULL; // Decoder callback function
 * my_decoder.decodeFrm = MY_G711A_Decode_Frm; // Decoder callback function
 * my_decoder.getFrmInfo = NULL; // Decoder callback function
 * my_decoder.closeDecoder = NULL; // Decoder callback function
 *
 * // Register decoder
 * ret = IMP_ADEC_RegisterDecoder(&handle_g711a, &my_decoder);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "IMP_ADEC_RegisterDecoder failed\n");
 *		return ret;
 * }
 *
 * // use decoder
 * int adChn = 0;
 * IMPAudioDecChnAttr attr;
 * attr.type = handle_g711a; // The encoder type is equal to the value of the handle_g711a returned by the successfully registered.
 * attr.bufSize = 20;
 * attr.mode = ADEC_MODE_PACK;
 * // create decode channel
 * ret = IMP_ADEC_CreateChn(adChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "imp audio decoder create channel failed\n");
 *		return ret;
 * }
 * @endcode
 *
 * @remarks The current implementation supports up to 5 additional custom
 * decoders and copies the decoder structure into the SDK's internal table.
 *
 * @attention After registration, the caller may release or reuse the
 * decoder structure itself, but the callback function code must remain valid
 * until unregistration. Use the returned handle as IMPAudioDecChnAttr::type when
 * creating an ADEC channel. Destroy channels that use this decoder before
 * calling @ref IMP_ADEC_UnRegisterDecoder.
 * @attention Custom handles are in [PT_MAX, PT_MAX + 5). decoder->decodeFrm
 * must be valid; a channel created with no decode callback will not produce
 * valid PCM data when streams are sent.
 */
 int IMP_ADEC_RegisterDecoder(int *handle, IMPAudioDecDecoder *decoder);

/**
 * @fn int IMP_ADEC_UnRegisterDecoder(int *handle)
 *
 * Unregister a custom audio decoder.
 *
 * @param[in] handle Registration handle returned by
 * @ref IMP_ADEC_RegisterDecoder; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks After unregistration, the handle can no longer be used as the
 * decoder type of newly created ADEC channels.
 *
 * @attention Destroy any ADEC channel that uses this custom decoder before
 * calling this API.
 * @attention Pass only the original handle returned successfully by
 * @ref IMP_ADEC_RegisterDecoder.
 */
 int IMP_ADEC_UnRegisterDecoder(int *handle);

/**
 * ACODEC configuration.
 */
/**
 * @fn int IMP_AI_SetVol(int audioDevId, int aiChn, int aiVol)
 *
 * Set audio input volume.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] aiVol audio input volume
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks volume in the range of [-30 ~ 120]. - 30 represents mute, 120 is to amplify the sound of to 30dB, step 0.5dB.
 * @remarks 60 is to set the volume to a critical point. In this case, the software does not increase or decrease the volume, when the volume value is less than 60, for each drop of 1, the volume is decreased by 0.5dB; when the volume value is greater than 60, for each rise of 1, the volume is increased by 0.5dB.
 *
 * sample code
 * @code
 * int volume = 60;
 * ret = IMP_AI_SetVol(devID, chnID, volume);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "Audio Record set volume failed\n");
 *		return ret;
 * }
 * @endcode
 * @attention If the input of the aiVol exceeds the range of [-30 ~ 120]. when it is less than -30 it will take -30 as value, more than 120 it will be considered as 120.
 */
 int IMP_AI_SetVol(int audioDevId, int aiChn, int aiVol);

/**
 * @fn int IMP_AI_GetVol(int audioDevId, int aiChn, int *vol)
 *
 * Get the volume of the audio input.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] vol Receives the logical input volume value.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the logical volume configured by
 * @ref IMP_AI_SetVol. Temporary mute state does not change the stored volume
 * value.
 *
 * @attention vol must be a valid output pointer.
 */
 int IMP_AI_GetVol(int audioDevId, int aiChn, int *vol);

/**
 * @fn int IMP_AI_SetVolMute(int audioDevId, int aiChn, int mute)
 *
 * Set audio input mute.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] mute Audio input mute flag. 0 disables mute and 1 enables
 * mute.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Mute takes effect immediately. When mute is cleared, the channel
 * restores the volume configured by @ref IMP_AI_SetVol.
 *
 * @attention mute only accepts 0 or 1.
 */
 int IMP_AI_SetVolMute(int audioDevId, int aiChn, int mute);

/**
 * @fn int IMP_AO_SetVol(int audioDevId, int aoChn, int aoVol)
 *
 * Set audio output channel volume.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] aoVol audio output volume
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks volume in the range of [-30 ~ 120]. - 30 represents mute, 120 is to amplify the sound of to 30dB, step 0.5dB.
 * @remarks 60 is to set the volume to a critical point. In this case, the software does not increase or decrease the volume, when the volume value is less than 60, for each drop of 1, the volume is decreased by 0.5dB; when the volume value is greater than 60, for each rise of 1, the volume is increased by 0.5dB.
 *
 * @attention If aoVol exceeds the range [-30 ~ 120], values below -30 are clamped to -30 and values above 120 are clamped to 120.
 */
 int IMP_AO_SetVol(int audioDevId, int aoChn, int aoVol);

/**
 * @fn int IMP_AO_GetVol(int audioDevId, int aoChn, int *vol)
 *
 * Get audio output channel volume.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[out] vol Receives the logical output volume value.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the logical volume configured by
 * @ref IMP_AO_SetVol. Temporary mute state does not change the stored volume
 * value.
 *
 * @attention The AO device and channel must already be enabled, and vol must
 * be a valid output pointer.
 */
 int IMP_AO_GetVol(int audioDevId, int aoChn, int *vol);

/**
 * @fn int IMP_AO_SetVolMute(int audioDevId, int aoChn, int mute)
 *
 * Set audio output mute.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] mute Audio output mute flag. 0 disables mute and 1 enables
 * mute.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Mute takes effect immediately. When mute is cleared, the channel
 * restores the volume configured by @ref IMP_AO_SetVol.
 *
 * @attention The AO device and channel must already be enabled. mute only
 * accepts 0 or 1.
 */
 int IMP_AO_SetVolMute(int audioDevId, int aoChn, int mute);

/**
 * @fn int IMP_AI_SetGain(int audioDevId, int aiChn, int aiGain)
 *
 * Set audio input gain.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] aiGain Audio input analog gain. Range [0, 31], corresponding
 * to [-18 dB, 28.5 dB] in 1.5 dB steps.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The SDK stores the clamped gain value as the current AI analog gain
 * setting.
 *
 * @attention Values below 0 are clamped to 0, and values above 31 are
 * clamped to 31.
 *
 */
 int IMP_AI_SetGain(int audioDevId, int aiChn, int aiGain);

/**
 * @fn int IMP_AI_GetGain(int audioDevId, int aiChn, int *aiGain)
 *
 * Get AI analog gain value.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] aiGain Receives the current AI analog gain value.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the last gain value accepted by
 * @ref IMP_AI_SetGain.
 *
 * @attention aiGain must be a valid output pointer; the current implementation writes through it directly.
 */
 int IMP_AI_GetGain(int audioDevId, int aiChn, int *aiGain);

/**
 * @fn int IMP_AI_SetDigitalGain(int audioDevId, int aiChn, int dgain)
 *
 * Set audio input digital gain.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] dgain Audio channel input digital gain.
 *
 * The range is [0, 255], corresponding to [-97 dB, 30 dB] in 0.5 dB
 * steps.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The SDK stores the clamped value as the current AI digital gain
 * setting.
 *
 * @attention Values below 0 are clamped to 0, and values above 255 are
 * clamped to 255.
 */
  int IMP_AI_SetDigitalGain(int audioDevId, int aiChn, int dgain);

/**
 * @fn int IMP_AI_GetDigitalGain(int audioDevId, int aiChn, int *dgain)
 *
 * Get audio input digital gain.
 *
 * @param[in] audioDevId Audio input device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] dgain Receives the current AI digital gain value.
 *
 * The range is [0, 255], corresponding to [-97 dB, 30 dB] in 0.5 dB
 * steps.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the last digital gain value accepted by
 * @ref IMP_AI_SetDigitalGain.
 *
 * @attention dgain must be a valid output pointer; the current implementation writes through it directly.
 */
  int IMP_AI_GetDigitalGain(int audioDevId, int aiChn, int *dgain);

/**
 * @fn int IMP_AO_SetGain(int audioDevId, int aoChn, int aoGain)
 *
 * Set audio output gain.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] aoGain Audio output analog gain. Range [0, 31], corresponding
 * to [-39 dB, 6 dB] in 1.5 dB steps.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The SDK stores the clamped gain value as the current AO analog gain
 * setting.
 *
 * @attention The AO device and channel must already be enabled. Values below
 * 0 are clamped to 0, and values above 31 are clamped to 31.
 *
 */
 int IMP_AO_SetGain(int audioDevId, int aoChn, int aoGain);

/**
 * @fn int IMP_AO_GetGain(int audioDevId, int aoChn, int *aoGain)
 *
 * Get audio output gain.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[out] aoGain Receives the current AO analog gain value.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the last gain value accepted by
 * @ref IMP_AO_SetGain.
 *
 * @attention The AO device and channel must already be enabled, and aoGain
 * must be a valid output pointer; the current implementation writes through it directly.
 */
 int IMP_AO_GetGain(int audioDevId, int aoChn, int *aoGain);

/**
 * @fn int IMP_AO_SetDigitalGain(int audioDevId, int aoChn, int dgain)
 *
 * Set the audio output digital gain.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] dgain Audio output digital gain, range [0 ~ 0xFF], corresponding
 * to [-120dB ~ 7dB], step size 0.5dB.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The SDK stores the clamped value as the current AO digital gain
 * setting.
 *
 * @attention The AO device and channel must already be enabled. Values below
 * 0 are clamped to 0, and values above 255 are clamped to 255.
 */
int IMP_AO_SetDigitalGain(int audioDevId, int aoChn, int dgain);

/**
 * @fn int IMP_AO_GetDigitalGain(int audioDevId, int aoChn, int *dgain)
 *
 * Get the audio output digital gain.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[out] dgain Audio output digital gain, range [0 ~ 0xFF], corresponding
 * to [-120dB ~ 7dB], step size 0.5dB.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the last digital gain value accepted by
 * @ref IMP_AO_SetDigitalGain.
 *
 * @attention The AO device and channel must already be enabled, and dgain
 * must be a valid output pointer; the current implementation writes through it directly.
 */
int IMP_AO_GetDigitalGain(int audioDevId, int aoChn, int *dgain);

/**
 * @fn int IMP_AO_Soft_Mute(int audioDevId, int aoChn)
 *
 * Output soft mute control.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API starts an asynchronous fade-out from the current playback
 * volume to silence.
 *
 * @attention The AO device and channel must already be enabled. Audio may
 * continue briefly while the mute ramp is in progress.
 */
 int IMP_AO_Soft_Mute(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_Soft_UNMute(int audioDevId, int aoChn)
 *
 * Output soft unmute control.
 *
 * @param[in] audioDevId Audio output device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API starts an asynchronous fade-in from silence to the
 * configured playback volume.
 *
 * @attention The AO device and channel must already be enabled. Volume is
 * restored gradually rather than immediately.
 */
 int IMP_AO_Soft_UNMute(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_GetFrameAndRef(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *ref, IMPBlock block)
 *
 * Get one AI frame together with its playback reference frame.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] frm Processed capture frame; must not be NULL.
 * @param[out] ref Playback reference frame; must not be NULL.
 * @param[in] block Blocking / non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This API returns the capture frame and the matched reference frame
 * with aligned timestamps.
 * @remarks In user-sized frame mode, both outputs are repacked to the
 * user-configured frame size before return.
 *
 * @attention Call @ref IMP_AI_EnableAecRefFrame before using this API.
 * @attention Release the acquired frame with @ref IMP_AI_ReleaseFrame when it is
 * no longer needed. ref->virAddr is tied to the lifetime of that captured frame.
 */
int IMP_AI_GetFrameAndRef(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *ref, IMPBlock block);

/**
 * @fn int IMP_AI_EnableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
 *
 * Enable reference-frame retrieval for AI.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] audioAoDevId Audio output device number; pass 0.
 * @param[in] aoChn Audio output channel number; pass 0.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This prepares the playback reference path used by
 * @ref IMP_AI_GetFrameAndRef .
 *
 * @attention Enable the AI device and channel first.
 * @attention Built-in AEC and external reference-frame retrieval cannot be
 * enabled on the same AI channel at the same time.
 */
int IMP_AI_EnableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_AI_DisableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
 *
 * Disable reference-frame retrieval for AI.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] audioAoDevId Audio output device number; pass 0.
 * @param[in] aoChn Audio output channel number; pass 0.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API turns off the reference path and releases
 * the reference-frame buffers allocated for that AI channel.
 *
 * @attention Pair this call with @ref IMP_AI_EnableAecRefFrame .
 */
int IMP_AI_DisableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_AO_CacheSwitch(int audioDevId, int aoChn, int cache_en)
 *
 * Switch the AO software caching behavior.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] cache_en Cache switch value; callers should pass only 0 or 1.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API stores the switch value in the channel
 * state so the playback path can decide whether to use its cache mechanism.
 *
 * @attention This API only changes subsequent AO behavior; it does not flush
 * data that is already queued.
 */
int IMP_AO_CacheSwitch(int audioDevId, int aoChn, int cache_en);

/**
 * @fn int IMP_AO_FlushChnBuf(int audioDevId, int aoChn)
 *
 * Flush the remaining audio in an AO channel.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API pads the unfinished device frame with
 * silence if needed, queues it, waits for queued buffers to drain, and then
 * asks the device to flush playback.
 * @remarks Waiting for a free buffer and waiting for the queue to drain both use an internal timeout of about 5 seconds; after timeout, later flush steps may still run.
 *
 * @attention Use this when the last buffered audio must finish playing before
 * the channel is stopped or reused.
 */
int IMP_AO_FlushChnBuf(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_EnableAlgo(int audioDevId, int aiChn)
 *
 * Enable the profile-driven AI algorithm set.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API reads AI NS/AGC/HPF options from
 * webrtc_profile.ini and enables the corresponding modules that are marked as
 * active there.
 * @remarks If a profile option is missing or one module fails to enable, the
 * corresponding algorithm module may remain disabled. Production applications
 * should provide a complete profile and verify the actual audio effect.
 *
 * @attention Call this after the AI public attributes have been set and the target
 * AI channel is in a valid configured state. Algorithm instances are created from
 * the current device attributes; later sample-rate, bit-width, or frame-size changes
 * do not rebuild them automatically.
 * @attention Only 16-bit AI audio is supported.
 * @attention Configure the profile path first with
 * @ref IMP_AI_Set_WebrtcProfileIni_Path when the default profile location is not
 * used.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee audioDevId >= 0 and aiChn >= 0. Profile read failures or individual
 * module enable failures may still lead to a final return value of 0, so inspect
 * logs and verify the actual audio effect.
 */
int IMP_AI_EnableAlgo(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_DisableAlgo(int audioDevId, int aiChn)
 *
 * Disable the profile-driven AI algorithm set.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API disables any AI NS, AGC, and HPF modules
 * that were enabled for the channel.
 *
 * @attention Pair this call with @ref IMP_AI_EnableAlgo .
 * @attention This only releases AI NS/AGC/HPF modules that are marked enabled for
 * the channel; it does not stop the AI device or AI channel.
 * @attention Call this before disabling the AI channel. The current implementation
 * only checks ID upper bounds, so callers must guarantee audioDevId >= 0 and
 * aiChn >= 0.
 */
int IMP_AI_DisableAlgo(int audioDevId, int aiChn);

/**
 * @fn int IMP_AO_EnableAlgo(int audioDevId, int aoChn)
 *
 * Enable the profile-driven AO algorithm set.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API reads AO NS/AGC/HPF options from
 * webrtc_profile.ini and enables the corresponding modules that are marked as
 * active there.
 * @remarks If a profile option is missing or one module fails to enable, the
 * corresponding algorithm module may remain disabled. Production applications
 * should provide a complete profile and verify the actual audio effect.
 *
 * @attention Call this after the AO public attributes have been set and the target
 * AO channel is in a valid configured state. Algorithm instances are created from
 * the current device attributes; later sample-rate, bit-width, or frame-size changes
 * do not rebuild them automatically.
 * @attention Only 16-bit AO audio is supported.
 * @attention Configure the profile path first with
 * @ref IMP_AI_Set_WebrtcProfileIni_Path when the default profile location is not
 * used.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee audioDevId >= 0 and aoChn >= 0. Profile read failures or individual
 * module enable failures may still lead to a final return value of 0, so inspect
 * logs and verify the actual audio effect.
 */
int IMP_AO_EnableAlgo(int audioDevId, int aoChn);
/**
 * @fn int IMP_AO_DisableAlgo(int audioDevId, int aoChn)
 *
 * Disable the profile-driven AO algorithm set.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API disables any AO AGC, HPF, and NS modules
 * that were enabled for the channel.
 *
 * @attention Pair this call with @ref IMP_AO_EnableAlgo .
 * @attention This only releases AO AGC/HPF/NS modules that are marked enabled for
 * the channel; it does not stop the AO device or AO channel.
 * @attention Call this before disabling the AO channel. The current implementation
 * only checks ID upper bounds, so callers must guarantee audioDevId >= 0 and
 * aoChn >= 0.
 */
int IMP_AO_DisableAlgo(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_SetAlgoOrder(int audioDevId, int aiChn ,AudioAI_Type order[])
 *
 * Change the processing order of AI algorithms.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] order Array that lists the AI modules in processing order.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API copies AI_MODULE_BUTT entries from the
 * caller-provided array and uses them as the channel's custom processing order.
 *
 * @attention order must point to an array with at least AI_MODULE_BUTT valid items, and each item should be below AI_MODULE_BUTT.
 */
int IMP_AI_SetAlgoOrder(int audioDevId, int aiChn ,AudioAI_Type order[]);

/**
 * @fn int IMP_AI_GetAlgoOrder(int audioDevId, int aiChn, AudioAI_Type order[])
 *
 * Get the processing order of AI algorithms.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] order Destination array for the current processing order.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks If no custom order has been set, the API returns
 * the default order NS -> AGC -> HPF.
 *
 * @attention order must point to an array with room for AI_MODULE_BUTT
 * items; the current implementation writes through it directly.
 */
int IMP_AI_GetAlgoOrder(int audioDevId, int aiChn, AudioAI_Type order[]);


/**
 * @fn int IMP_AO_SetAlgoOrder(int audioDevId, int aoChn ,AudioAO_Type order[])
 *
 * Change the processing order of AO algorithms.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[in] order Array that lists the AO modules in processing order.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API copies AO_MODULE_BUTT entries from the
 * caller-provided array and uses them as the channel's custom processing order.
 *
 * @attention order must point to an array with at least AO_MODULE_BUTT valid items, and each item should be below AO_MODULE_BUTT.
 */
int IMP_AO_SetAlgoOrder(int audioDevId, int aoChn ,AudioAO_Type order[]);

/**
 * @fn int IMP_AO_GetAlgoOrder(int audioDevId, int aoChn, AudioAO_Type order[])
 *
 * Get the processing order of AO algorithms.
 *
 * @param[in] audioDevId Audio device number; currently only 0 is supported.
 * @param[in] aoChn Audio output channel number; currently only 0 is supported.
 * @param[out] order Destination array for the current processing order.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks If no custom order has been set, the API returns
 * the default order HPF -> AGC -> NS.
 *
 * @attention order must point to an array with room for AO_MODULE_BUTT
 * items; the current implementation writes through it directly.
 */
int IMP_AO_GetAlgoOrder(int audioDevId, int aoChn, AudioAO_Type order[]);


/**
 * @fn int IMP_AI_EnableGetRaw(int audioDevId, int aiChn)
 *
 * Request raw-frame output together with AI capture.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This marks the channel so raw data buffers are prepared for
 * @ref IMP_AI_GetFrameAndRaw .
 *
 * @attention Call this before @ref IMP_AI_EnableChn so the required raw-buffer
 * resources are allocated when the channel starts. Calling it after the channel has
 * already been enabled only sets the flag; it does not allocate the buffers that
 * were missed during channel startup.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee audioDevId >= 0 and aiChn >= 0.
 */
int IMP_AI_EnableGetRaw(int audioDevId, int aiChn);


/**
 * @fn int IMP_AI_DisableGetRaw(int audioDevId, int aiChn)
 *
 * Stop raw-frame output for AI capture.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This clears the channel's raw-output enable state.
 *
 * @attention If the channel is already enabled, disabling raw output affects
 * later raw retrieval only; it does not retroactively change data already read.
 * Frames already obtained through @ref IMP_AI_GetFrameAndRaw still have to be
 * released as required.
 * @attention The current implementation only checks ID upper bounds; callers must
 * guarantee audioDevId >= 0 and aiChn >= 0.
 */
int IMP_AI_DisableGetRaw(int audioDevId, int aiChn);


/**
 * @fn int IMP_AI_GetFrameAndRaw(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *raw_frm, IMPBlock block)
 *
 * Get one processed AI frame together with its raw frame.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[out] frm Processed audio frame; must not be NULL.
 * @param[out] raw_frm Raw audio frame; must not be NULL.
 * @param[in] block Blocking / non-blocking mode.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The processed frame follows the same user-sized repacking behavior
 * as @ref IMP_AI_GetFrame .
 * @remarks Raw output is available only when raw capture was enabled for the
 * channel in advance.
 *
 * @attention Call @ref IMP_AI_EnableGetRaw before enabling the AI channel.
 * @attention Release the acquired frame with @ref IMP_AI_ReleaseFrame when it is
 * no longer needed. raw_frm->virAddr is tied to the lifetime of that captured frame.
 */
int IMP_AI_GetFrameAndRaw(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *raw_frm, IMPBlock block);


/**
 * @fn int IMP_AI_EnableLpf(IMPAudioIOAttr *attr)
 *
 * Enable AI low-pass filtering.
 *
 * @param[in] attr Audio attributes used to initialize the filter; must not be NULL.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API creates the filter with the cutoff value
 * previously configured through @ref IMP_AI_SetLpfCoFrequency .
 * @remarks The current implementation always operates on the AI Device 1 Channel 0 algorithm state; the cutoff range is [0, samplerate].
 *
 * @attention Only 16-bit AI audio is supported.
 * @attention The configured AI frame length must be an integer multiple of
 * 10 ms.
 * @attention attr must not be NULL.
 */
int IMP_AI_EnableLpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_SetLpfCoFrequency(int cofrequency)
 *
 * Set the AI low-pass filter cutoff frequency.
 *
 * @param[in] cofrequency Low-pass cutoff frequency in Hz.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The configured value is consumed when the LPF module is enabled.
 * @remarks The value is stored in AI Device 1 Channel 0 state; the range is checked by @ref IMP_AI_EnableLpf .
 *
 * @attention Set the cutoff before calling @ref IMP_AI_EnableLpf .
 */
int IMP_AI_SetLpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AI_DisableLpf(void)
 *
 * Disable AI low-pass filtering.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API clears the AI LPF enable state and drops
 * the associated processing entry points.
 *
 * @attention Pair this call with @ref IMP_AI_EnableLpf .
 */
int IMP_AI_DisableLpf(void);

/**
 * @fn int IMP_AI_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable)
 *
 * Enable AI dynamic-range compression and equalization.
 *
 * @param[in] attr Audio attributes used to initialize the module; must not be NULL.
 * @param[in] drcEqConfig DRC/EQ configuration structure; must not be NULL.
 * @param[in] drc_enable DRC enable flag: 1 enable, 0 disable.
 * @param[in] eq_enable EQ enable flag: 1 enable, 0 disable.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API creates one combined DRC/EQ processing
 * instance and applies the caller-provided configuration to it.
 * @remarks The current implementation always operates on the AI Device 1 Channel 0 algorithm state. The configuration is read during the Enable call; after return, the caller may release the structures and tables.
 *
 * @attention Only 16-bit AI audio is supported.
 * @attention Only 8 kHz and 16 kHz sample rates are supported.
 * @attention The configured AI frame length must be an integer multiple of
 * 10 ms.
 * @attention drc_enable and eq_enable should be 0 or 1 only. When EQ is enabled, EqTable must contain at least size float entries.
 * @attention attr and drcEqConfig must not be NULL.
 */
int IMP_AI_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable);

/**
 * @fn int IMP_AI_DisableDrcAndEq(void)
 *
 * Disable AI dynamic-range compression and equalization.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API frees the combined DRC/EQ handle and its
 * temporary work buffers.
 *
 * @attention Pair this call with @ref IMP_AI_EnableDrcAndEq .
 */
int IMP_AI_DisableDrcAndEq(void);

/**
 * @fn int IMP_Audio_Select_Codec(int audioDevId, int aiChn, int codec);
 *
 * Select the audio codec route.
 *
 * @param[in] audioDevId Audio device number; current valid range is [0, 1].
 * @param[in] aiChn Audio input channel number; currently only 0 is supported.
 * @param[in] codec codec selection mode:
 * - SELECT_EXTERNAL: external codec for both capture and playback
 * - SELECT_INTERNAL: on-chip codec for both capture and playback
 * - SELECT_INTERNAL_MIC_EXTERNAL_SPK: on-chip codec for capture and external codec for playback
 * - SELECT_INTERNAL_SPK_EXTERNAL_MIC: on-chip codec for playback and external codec for capture
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API requires the AI device and the target
 * channel to be enabled first.
 * @remarks On PRJ007 platforms, the mixed modes
 * SELECT_INTERNAL_MIC_EXTERNAL_SPK and SELECT_INTERNAL_SPK_EXTERNAL_MIC
 * are not supported; use SELECT_INTERNAL or SELECT_EXTERNAL.
 *
 * @attention Call this function after IMP_AI_Enable, IMP_AI_EnableChn, and
 * IMP_AI_SetGain.
 * @attention Dynamic switching is not supported while capture, playback, or
 * frame retrieval is in progress.
 * @attention If this function is not called, the default route is the on-chip
 * codec.
 */
int IMP_Audio_Select_Codec(int audioDevId, int aiChn, int codec);

/**
 * @fn int IMP_AO_EnableNs(IMPAudioIOAttr *attr, int mode)
 *
 * Enable specified audio output noise suppression.
 *
 * @param[in] attr Audio attributes used to initialize noise suppression; must not be NULL.
 * @param[in] mode Noise suppression level 0 ~ 3, see Level_ns; out-of-range values are clamped to 3 by the current implementation.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The mode parameter of noise suppression represents the noise suppression level (range [0 ~ 3]), the higher the level, the cleaner the noise suppression.
 * @remarks Stronger noise suppression removes more noise and can reduce speech detail; choose the level according to the target audio quality.
 * @remarks The current implementation always operates on the AO Device 0 Channel 0 algorithm state.
 *
 * @attention Audio echo cancellation contains the noise suppression function, if the audio echo cancellation is enabled, it is not required to enable the noise suppression.
 * @attention Only 16-bit audio is supported. The frame length must be an integer multiple of 10 ms. Supported sample rates are 8 kHz, 16 kHz, 32 kHz, and 48 kHz.
 * @attention attr must not be NULL.
 */
int IMP_AO_EnableNs(IMPAudioIOAttr *attr, int mode);

/**
 * @fn int IMP_AO_DisableNs(void)
 *
 * Disable AO noise suppression.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API releases the AO-side NS processing state
 * and its temporary floating-point work buffers.
 *
 * @attention Pair this call with @ref IMP_AO_EnableNs .
 */
int IMP_AO_DisableNs(void);

/**
 * @fn int IMP_AO_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable)
 *
 * Enable AO dynamic-range compression and equalization.
 *
 * @param[in] attr Audio attributes used to initialize the module; must not be NULL.
 * @param[in] drcEqConfig DRC/EQ configuration structure; must not be NULL.
 * @param[in] drc_enable DRC enable flag: 1 enable, 0 disable.
 * @param[in] eq_enable EQ enable flag: 1 enable, 0 disable.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API creates one combined DRC/EQ processing
 * instance and applies the caller-provided configuration to it.
 * @remarks The current implementation always operates on the AO Device 0 Channel 0 algorithm state. The configuration is read during the Enable call; after return, the caller may release the structures and tables.
 *
 * @attention Only 16-bit AO audio is supported.
 * @attention Only 8 kHz and 16 kHz sample rates are supported.
 * @attention The configured AO frame length must be an integer multiple of
 * 10 ms.
 * @attention drc_enable and eq_enable should be 0 or 1 only. When EQ is enabled, EqTable must contain at least size float entries.
 * @attention attr and drcEqConfig must not be NULL.
 */
int IMP_AO_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable);

/**
 * @fn int IMP_AO_DisableDrcAndEq(void)
 *
 * Disable AO dynamic-range compression and equalization.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The API frees the combined DRC/EQ handle and its
 * temporary work buffers.
 *
 * @attention Pair this call with @ref IMP_AO_EnableDrcAndEq .
 */
int IMP_AO_DisableDrcAndEq(void);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_AUDIO_H__ */
