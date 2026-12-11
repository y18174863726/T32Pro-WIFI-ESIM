/*
 * Voxa audio algorithm header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_VOXA_H__
#define __IMP_VOXA_H__

#include <stdint.h>

#if defined(__GNUC__) && (__GNUC__ >= 4)
#define IMP_VOXA_API __attribute__((visibility("default")))
#else
#define IMP_VOXA_API
#endif

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP Voxa audio algorithm header file
 */

/**
 * @defgroup IMP_Voxa
 * @ingroup imp
 * @brief Voxa audio algorithm module, including duplex, record and playback pipelines.
 *
 * @section voxa_summary 1 Summary
 * Voxa APIs are independent from Audio 1.0 algorithm APIs. Applications still need to initialize and enable
 * the base AI, AO or DMIC device/channel through the audio APIs before configuring and enabling Voxa. \n
 * Input paths use the common IMP_AI_VOXA_* APIs and select AMIC or DMIC through inputType. Duplex is used for echo
 * cancellation with a reference signal, Record is used for capture enhancement without a reference signal, and AO
 * playback uses the IMP_AO_VOXA_* APIs. AMIC and DMIC share the same Duplex and Record profile attributes. \n
 * The current Voxa format capability is 8 kHz or 16 kHz, one channel, 16-bit. SDK audio frames must contain an integer
 * multiple of 10 ms; the adapter invokes the algorithm in 10 ms subframes. Concurrent Voxa pipelines must use the
 * same audio format. \n
 * pipeline_order is the ordered module list supported by the pipeline. active_order is the ordered enabled subset
 * of pipeline_order. Pipeline attributes must be configured before the corresponding Voxa pipeline is enabled.
 * @{
 */

/**
 * Maximum Voxa module count in one pipeline
 */
#define IMP_VOXA_MAX_MODULES 16

/**
 * Maximum Voxa EQ point count
 */
#define IMP_VOXA_EQ_MAX_POINTS 16

/**
 * Voxa AEC band suppression parameter count
 */
#define IMP_VOXA_AEC_BAND_NUM 4

/**
 * Maximum Voxa path string length
 */
#define IMP_VOXA_PATH_MAX 256

/**
 * Voxa module type definition.
 */
typedef enum {
	IMP_VOXA_MODULE_HPF = 1,		/**< High pass filter */
	IMP_VOXA_MODULE_HDR,		/**< HDR capture dynamic range control */
	IMP_VOXA_MODULE_FPN,		/**< Fixed pattern noise suppression */
	IMP_VOXA_MODULE_AEC,		/**< Acoustic echo cancellation */
	IMP_VOXA_MODULE_ANR,		/**< Automatic noise reduction */
	IMP_VOXA_MODULE_AGC,		/**< Automatic gain control */
	IMP_VOXA_MODULE_PNR,		/**< Periodic noise reduction */
	IMP_VOXA_MODULE_VAD,		/**< Voice activity detection */
	IMP_VOXA_MODULE_DRC,		/**< Dynamic range control */
	IMP_VOXA_MODULE_EQ,		/**< Equalizer */
	IMP_VOXA_MODULE_HS,		/**< Howling suppression */
	IMP_VOXA_MODULE_BUTT,
} IMPVoxaModuleType;

/**
 * Voxa audio input source type definition.
 */
typedef enum {
	IMP_VOXA_INPUT_AMIC = 0,	/**< AI/analog microphone input */
	IMP_VOXA_INPUT_DMIC,		/**< Digital microphone input */
	IMP_VOXA_INPUT_BUTT,
} IMPVoxaInputType;

/**
 * Voxa AEC delay mode definition.
 */
typedef enum {
	IMP_VOXA_AEC_DELAY_AUTO = 0,	/**< Automatic delay estimation */
	IMP_VOXA_AEC_DELAY_FIXED,	/**< Fixed delay */
	IMP_VOXA_AEC_DELAY_EXTERNAL,	/**< External delay */
} IMPVoxaAecDelayMode;

/**
 * Voxa EQ type definition.
 */
typedef enum {
	IMP_VOXA_EQ_TYPE_LINEAR = 0,	/**< Linear frequency scale */
	IMP_VOXA_EQ_TYPE_MEL_HTK,	/**< Mel HTK frequency scale */
} IMPVoxaEqType;

/**
 * Voxa pipeline attributes.
 */
typedef struct {
	int with_vad;								/**< Enable VAD sidechain. AO playback pipeline must set this to 0 */
	uint32_t output_chn_cnt;					/**< Output channel count; 0 follows input chnCnt, otherwise must not exceed input channels */
	uint32_t vi_chn_cnt;						/**< Duplex VI channel count; 0 follows input chnCnt, otherwise must not exceed input channels */
	uint32_t pipeline_module_count;				/**< Valid module count in pipeline_order */
	uint32_t active_module_count;				/**< Valid module count in active_order; 0 means enable all */
	IMPVoxaModuleType pipeline_order[IMP_VOXA_MAX_MODULES];	/**< Pipeline module order */
	IMPVoxaModuleType active_order[IMP_VOXA_MAX_MODULES];	/**< Enabled module order, must be an ordered subset of pipeline_order */
} IMPVoxaPipelineAttr;

/**
 * Voxa HPF module attributes.
 */
typedef struct {
	int enable;			/**< Enable module */
	int cutoff_hz;		/**< Cutoff frequency in Hz */
	int mode;			/**< Currently only 0 is supported */
	int reserved;			/**< Reserved field, preserve as-is */
} IMPVoxaHpfAttr;

/**
 * Voxa HDR module attributes.
 */
typedef struct {
	int enable;				/**< Enable module */
	int min_level;			/**< Minimum level */
	int max_level;			/**< Maximum level */
	int start_level;		/**< Start level */
	int target_level_dbfs;	/**< Target level in dBFS */
	int update_interval_ms;	/**< Update interval in ms */
	int max_step_up;		/**< Maximum step up */
	int max_step_down;		/**< Maximum step down */
	int clipping_threshold;	/**< Clipping threshold */
	int mode;			/**< Currently only 0 is supported */
	int reserved;			/**< Reserved field, preserve as-is */
} IMPVoxaHdrAttr;

/**
 * Voxa FPN module attributes.
 */
typedef struct {
	int enable;									/**< Enable module */
	int policy_level;							/**< Suppression policy level */
	int notch_enabled;							/**< Enable notch processing */
	float notch_min_freq_hz;					/**< Minimum notch frequency in Hz */
	int notch_passes;							/**< Notch processing passes */
	int low_mid_preserve_enabled;				/**< Enable low-mid frequency preservation */
	float low_mid_preserve_mix;					/**< Low-mid preservation mix ratio */
	char profile_bin_path[IMP_VOXA_PATH_MAX];	/**< FPN profile bin path */
	int mode;								/**< Currently only 0 is supported */
	int reserved;							/**< Reserved field, preserve as-is */
} IMPVoxaFpnAttr;

/**
 * Voxa AEC module attributes.
 */
typedef struct {
	int enable;										/**< Enable module */
	IMPVoxaAecDelayMode delay_mode;			/**< Delay mode */
	int fixed_delay_ms;							/**< Fixed delay in ms */
	int delay_headroom_ms;						/**< Delay headroom in ms */
	int auto_initial_delay_ms;					/**< Initial delay for auto mode in ms */
	int stable_delay_estimation_interval_ms;		/**< Stable delay estimation interval in ms */
	int warm_start_delay_enabled;				/**< Enable warm-start delay */
	int delay_search_min_ms;						/**< Minimum auto delay search range in ms */
	int delay_search_max_ms;						/**< Maximum auto delay search range in ms */
	int startup_echo_suppression_level;			/**< Startup echo suppression level */
	int filter_length_blocks;					/**< Filter length in blocks */
	int filter_convergence_speed;				/**< Filter convergence speed */
	int echo_suppression_level;					/**< Echo suppression level */
	int double_talk_detection_sensitivity;		/**< Double-talk detection sensitivity */
	int nearend_protection_level;				/**< Near-end protection level */
	int nearend_hold_ms;							/**< Near-end hold time in ms */
	int band_suppression_level[IMP_VOXA_AEC_BAND_NUM];	/**< Per-band suppression levels */
	int mode;									/**< Currently only 0 is supported */
	int reserved;								/**< Reserved field, preserve as-is */
} IMPVoxaAecAttr;

/**
 * Voxa ANR module attributes.
 */
typedef struct {
	int enable;							/**< Enable module */
	int max_suppression_db;				/**< Maximum noise reduction in dB */
	int over_suppression_level;			/**< Over-suppression level */
	int speech_protection_level;		/**< Speech protection level */
	int speech_trigger_threshold;		/**< Speech trigger threshold */
	int noise_trigger_threshold;		/**< Noise trigger threshold */
	int noise_update_speed;				/**< Noise update speed */
	int snr_smoothing;					/**< SNR smoothing factor */
	int speech_prob_smoothing;			/**< Speech probability smoothing factor */
	int low_freq_suppression_enabled;	/**< Enable low-frequency suppression */
	int low_freq_suppression_db;		/**< Low-frequency suppression in dB */
	int mode;							/**< Currently only 0 is supported */
	int reserved;							/**< Reserved field, preserve as-is */
} IMPVoxaAnrAttr;

/**
 * Voxa AGC module attributes.
 */
typedef struct {
	int enable;					/**< Enable module */
	int target_level_dbfs;		/**< Target level in dBFS */
	int max_gain_db;			/**< Maximum gain in dB */
	int min_gain_db;			/**< Minimum gain in dB */
	int gain_up_speed;			/**< Gain increase speed */
	int gain_down_speed;		/**< Gain decrease speed */
	int decay_ms;				/**< Decay time in ms */
	int vad_control_enabled;	/**< Enable VAD-based control */
	int vad_threshold;			/**< VAD control threshold */
	int noise_max_gain_db;		/**< Maximum gain for noise segments in dB */
	int mode;					/**< Currently only 0 is supported */
	int reserved;					/**< Reserved field, preserve as-is */
} IMPVoxaAgcAttr;

/**
 * Voxa VAD module attributes.
 */
typedef struct {
	int enable;			/**< Enable the created VAD sidechain */
	int sensitivity;		/**< VAD sensitivity */
	int frame_size_ms;		/**< VAD frame size in ms */
	int mode;			/**< Currently only 0 is supported */
	int reserved;			/**< Reserved field, preserve as-is */
} IMPVoxaVadAttr;

/**
 * Voxa VAD runtime result.
 */
typedef struct {
	int valid;			/**< 0 until a valid result is available */
	float probability;		/**< Smoothed speech probability, 0.0 to 1.0 */
} IMPVoxaVadResult;

/**
 * Voxa duplex VI frame.
 */
typedef struct {
	uint32_t size;			/**< Structure size. Set to sizeof(IMPVoxaViFrame) before calling */
	int16_t *data;			/**< Caller-provided receive buffer */
	uint32_t capacity_bytes;	/**< Capacity of the caller buffer in bytes */
	uint32_t data_bytes;		/**< Actual VI payload size in bytes */
	uint32_t channel_count;	/**< Actual VI channel count */
} IMPVoxaViFrame;

/**
 * Voxa PNR module attributes.
 */
typedef struct {
	int enable;						/**< Enable module */
	int suppression_level;			/**< Suppression level */
	int vad_control_enabled;		/**< Use VAD probability for speech protection */
	int speech_protection_level;	/**< Speech protection level */
	int harmonic_protection_level;	/**< Harmonic protection level */
	int artifact_smooth_level;		/**< Artifact smoothing level */
	int low_freq_protection_level;	/**< Low-frequency protection level */
	int mode;						/**< Currently only 0 is supported */
	int reserved;					/**< Reserved field, preserve as-is */
} IMPVoxaPnrAttr;

/**
 * Voxa DRC module attributes.
 */
typedef struct {
	int enable;			/**< Enable module */
	int threshold_low;	/**< Low threshold */
	int threshold_high;	/**< High threshold */
	float ratio;		/**< Compression ratio */
	int mode;			/**< Currently only 0 is supported */
	int reserved;			/**< Reserved field, preserve as-is */
} IMPVoxaDrcAttr;

/**
 * Voxa EQ module attributes.
 */
typedef struct {
	int enable;								/**< Enable module */
	IMPVoxaEqType type;					/**< EQ frequency scale type */
	int freq_low_hz;						/**< Lowest frequency in Hz */
	int freq_high_hz;						/**< Highest frequency in Hz */
	int gain_count;							/**< Valid gain count in gain_db */
	float gain_db[IMP_VOXA_EQ_MAX_POINTS];	/**< EQ gain array in dB */
	int mode;							/**< Currently only 0 is supported */
	int reserved;						/**< Reserved field, preserve as-is */
} IMPVoxaEqAttr;

/**
 * Voxa HS module attributes.
 */
typedef struct {
	int enable;						/**< Enable module */
	float notch_q;					/**< Notch Q value */
	float papr_threshold_db;		/**< PAPR threshold in dB */
	float ptpr_threshold_db;		/**< PTPR threshold in dB */
	float pnpr_threshold_db;		/**< PNPR threshold in dB */
	int suppression_hold_frames;	/**< Suppression hold frame count */
	int mode;						/**< Currently only 0 is supported */
	int reserved;						/**< Reserved field, preserve as-is */
} IMPVoxaHsAttr;

/**
 * Voxa duplex pipeline module attribute union.
 */
typedef struct {
	uint32_t size;					/**< Structure size, must be set to sizeof(IMPVoxaDuplexModuleAttr) */
	IMPVoxaModuleType type;		/**< Duplex module type to read or write */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF module attributes */
		IMPVoxaHdrAttr hdr;		/**< HDR module attributes */
		IMPVoxaAecAttr aec;		/**< AEC module attributes */
		IMPVoxaAnrAttr anr;		/**< ANR module attributes */
		IMPVoxaAgcAttr agc;		/**< AGC module attributes */
		IMPVoxaVadAttr vad;		/**< VAD module attributes */
		IMPVoxaPnrAttr pnr;		/**< PNR module attributes */
		IMPVoxaEqAttr eq;		/**< EQ module attributes */
		IMPVoxaHsAttr hs;		/**< HS module attributes */
	} value;						/**< Duplex module attribute value */
} IMPVoxaDuplexModuleAttr;

/**
 * Voxa record pipeline module attribute union.
 */
typedef struct {
	uint32_t size;					/**< Structure size, must be set to sizeof(IMPVoxaRecordModuleAttr) */
	IMPVoxaModuleType type;		/**< Record module type to read or write */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF module attributes */
		IMPVoxaHdrAttr hdr;		/**< HDR module attributes */
		IMPVoxaFpnAttr fpn;		/**< FPN module attributes */
		IMPVoxaAnrAttr anr;		/**< ANR module attributes */
		IMPVoxaAgcAttr agc;		/**< AGC module attributes */
		IMPVoxaVadAttr vad;		/**< VAD module attributes */
		IMPVoxaPnrAttr pnr;		/**< PNR module attributes */
		IMPVoxaDrcAttr drc;		/**< DRC module attributes */
		IMPVoxaEqAttr eq;		/**< EQ module attributes */
		IMPVoxaHsAttr hs;		/**< HS module attributes */
	} value;						/**< Record module attribute value */
} IMPVoxaRecordModuleAttr;

/**
 * Voxa playback pipeline module attribute union.
 */
typedef struct {
	uint32_t size;					/**< Structure size, must be set to sizeof(IMPVoxaPlaybackModuleAttr) */
	IMPVoxaModuleType type;		/**< Playback module type to read or write */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF module attributes */
		IMPVoxaAnrAttr anr;		/**< ANR module attributes */
		IMPVoxaAgcAttr agc;		/**< AGC module attributes */
		IMPVoxaEqAttr eq;		/**< EQ module attributes */
	} value;						/**< Playback module attribute value */
} IMPVoxaPlaybackModuleAttr;

/**
 * Voxa runtime metrics.
 */
typedef struct {
	int valid;					/**< Whether AEC metrics are valid, only valid for duplex pipeline */
	float erl_db;				/**< Echo Return Loss in dB, only valid for duplex pipeline */
	float erle_db;				/**< Echo Return Loss Enhancement in dB, only valid for duplex pipeline */
	int delay_ms;				/**< Estimated delay in ms, only valid for duplex pipeline */
	int delay_stable;			/**< Whether delay estimation is stable, only valid for duplex pipeline */
	float input_level_dbfs;		/**< Input level in dBFS */
	float output_level_dbfs;		/**< Output level in dBFS */
	int input_clipped;			/**< Whether input is clipped */
	int output_clipped;			/**< Whether output is clipped */
	int agc_gain_valid;			/**< Whether AGC gain is valid */
	float agc_gain_db;			/**< AGC gain in dB */
	uint32_t frame_count;		/**< Processed frame count */
} IMPVoxaMetrics;

/**
 * @fn int IMP_VOXA_SetProfileBinPath(const char *path)
 *
 * Set Voxa profile bin path.
 *
 * @param[in] path Profile bin path. String length must be less than IMP_VOXA_PATH_MAX.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks This API only changes the profile bin path used by later Voxa initialization or reload.
 *
 * @attention When the tuning tool owns Voxa configuration, this API returns failure and the tuning tool configuration wins.
 */
IMP_VOXA_API int IMP_VOXA_SetProfileBinPath(const char *path);

/**
 * @fn int IMP_AI_VOXA_SetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr)
 *
 * Set input duplex Voxa pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] attr input duplex pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks active_order must be an ordered subset of pipeline_order.
 *
 * @attention Call this API before IMP_AI_VOXA_EnableDuplex. Pipeline attributes cannot be changed after enable.
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr)
 *
 * Get input duplex Voxa pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[out] attr input duplex pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The returned attributes come from the current profile.
 *
 * @attention attr must not be NULL.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_EnableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn, int aoDevId, int aoChn)
 *
 * Enable input duplex Voxa processing.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] aoDevId Audio output device ID used as echo reference.
 * @param[in] aoChn Audio output channel ID used as echo reference.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks This API is used by intercom scenarios that need an AEC reference signal.
 *
 * @attention Enable the selected input and AO devices/channels before calling this API. For DMIC input, call
 * IMP_DMIC_SetUserInfo(inputDevId, aecDmicId, 1) before IMP_DMIC_Enable to enable the reference path. Call
 * IMP_AI_VOXA_DisableDuplex before disabling base channels.
 */
IMP_VOXA_API int IMP_AI_VOXA_EnableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn, int aoDevId, int aoChn);

/**
 * @fn int IMP_AI_VOXA_DisableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * Disable input duplex Voxa processing.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks After disable, audio data on this input channel no longer passes through the Voxa duplex pipeline.
 *
 * @attention Call this API before disabling the base input or AO channel.
 */
IMP_VOXA_API int IMP_AI_VOXA_DisableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_SetDuplexExternalDelay(IMPVoxaInputType inputType, int inputDevId, int inputChn, int extDelayMs)
 *
 * Set the external AEC delay of an input duplex pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] extDelayMs External delay in the range 0 to 500 ms.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Update once per complete SDK audio frame. All 10 ms algorithm subframes split from the same SDK frame use the same delay value.
 *
 * @attention Call after IMP_AI_VOXA_EnableDuplex succeeds and only when AEC delay_mode is IMP_VOXA_AEC_DELAY_EXTERNAL. The new value is used by subsequent audio frames.
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexExternalDelay(IMPVoxaInputType inputType, int inputDevId, int inputChn, int extDelayMs);

/**
 * @fn int IMP_AI_VOXA_GetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaDuplexModuleAttr *attr)
 *
 * Get attributes of a module in the input duplex pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in,out] attr Module attribute structure. Set size and type before calling. The matching value field is filled on return.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The requested module must be supported by the input duplex pipeline.
 *
 * @attention attr->size must be no less than sizeof(IMPVoxaDuplexModuleAttr).
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaDuplexModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_SetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaDuplexModuleAttr *attr)
 *
 * Set attributes of a module in the input duplex pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] attr Module attribute structure. Set size, type and the matching value field before calling.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Normal module parameters and VAD parameters can be updated at runtime after the VAD sidechain has been created. Get the module before modifying selected fields and calling Set. If the algorithm rejects the attributes, the module keeps its last successful value. `with_vad` and pipeline order changes require pipeline restart.
 *
 * @attention When the tuning tool owns Voxa configuration, this API returns failure and the tuning tool configuration wins.
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaDuplexModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetDuplexMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics)
 *
 * Get input duplex Voxa runtime metrics.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[out] metrics Voxa runtime metrics.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Duplex pipeline can return AEC delay, ERL, ERLE and common level, clipping, AGC and frame count metrics.
 *
 * @attention Call this API after IMP_AI_VOXA_EnableDuplex succeeds.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics);

/**
 * @fn int IMP_AI_VOXA_GetDuplexVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result)
 *
 * Get the VAD result of an input duplex pipeline.
 *
 * @param[out] result VAD result. Cleared when the call fails.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The SDK queries the algorithm only when this API is called and does not log VAD results automatically.
 *
 * @attention Call after IMP_AI_VOXA_EnableDuplex succeeds and only when with_vad is enabled; otherwise the call fails.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result);

/**
 * @fn int IMP_AI_VOXA_GetDuplexVIFrame(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaViFrame *frame)
 *
 * Get one complete VI frame from an input duplex pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in,out] frame VI frame structure. Set size, data and capacity_bytes before calling.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks This API returns one complete customer audio frame, not the algorithm 10 ms subframe. It waits up to 5 seconds when the queue is empty. A timeout, pipeline shutdown, or insufficient caller buffer returns failure without removing queued data.
 *
 * @attention Call after IMP_AI_VOXA_EnableDuplex succeeds. The caller only needs to fill size, data and capacity_bytes; use data and data_bytes after a successful call.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexVIFrame(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaViFrame *frame);

/**
 * @fn int IMP_AI_VOXA_SetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr)
 *
 * Set input record Voxa pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] attr input record pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks active_order must be an ordered subset of pipeline_order. with_vad can enable record VAD sidechain.
 *
 * @attention Call this API before IMP_AI_VOXA_EnableRecord. Pipeline attributes cannot be changed after enable.
 */
IMP_VOXA_API int IMP_AI_VOXA_SetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr)
 *
 * Get input record Voxa pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[out] attr input record pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The returned attributes come from the current profile.
 *
 * @attention attr must not be NULL.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_EnableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * Enable input record Voxa processing.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks This API is used by capture enhancement scenarios without an echo reference.
 *
 * @attention Enable the selected input device/channel before calling this API. Call IMP_AI_VOXA_DisableRecord before disabling the base input channel.
 */
IMP_VOXA_API int IMP_AI_VOXA_EnableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_DisableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * Disable input record Voxa processing.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks After disable, audio data on this input channel no longer passes through the Voxa record pipeline.
 *
 * @attention Call this API before disabling the base input channel.
 */
IMP_VOXA_API int IMP_AI_VOXA_DisableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_GetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaRecordModuleAttr *attr)
 *
 * Get attributes of a module in the input record pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in,out] attr Module attribute structure. Set size and type before calling. The matching value field is filled on return.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The requested module must be supported by the input record pipeline.
 *
 * @attention attr->size must be no less than sizeof(IMPVoxaRecordModuleAttr).
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaRecordModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_SetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaRecordModuleAttr *attr)
 *
 * Set attributes of a module in the input record pipeline.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[in] attr Module attribute structure. Set size, type and the matching value field before calling.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Normal module parameters and VAD parameters can be updated at runtime after the VAD sidechain has been created. Get the module before modifying selected fields and calling Set. If the algorithm rejects the attributes, the module keeps its last successful value. `with_vad` and pipeline order changes require pipeline restart.
 *
 * @attention When the tuning tool owns Voxa configuration, this API returns failure and the tuning tool configuration wins.
 */
IMP_VOXA_API int IMP_AI_VOXA_SetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaRecordModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetRecordMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics)
 *
 * Get input record Voxa runtime metrics.
 *
 * @param[in] inputType Audio input source type, AMIC or DMIC.
 * @param[in] inputDevId Audio input device ID.
 * @param[in] inputChn Audio input channel ID.
 * @param[out] metrics Voxa runtime metrics.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Record pipeline does not return AEC metrics. valid, erl_db, erle_db, delay_ms and delay_stable are invalid.
 *
 * @attention Call this API after IMP_AI_VOXA_EnableRecord succeeds.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics);

/**
 * @fn int IMP_AI_VOXA_GetRecordVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result)
 *
 * Get the VAD result of an input record pipeline.
 *
 * @param[out] result VAD result. Cleared when the call fails.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The SDK queries the algorithm only when this API is called and does not log VAD results automatically.
 *
 * @attention Call after IMP_AI_VOXA_EnableRecord succeeds and only when with_vad is enabled; otherwise the call fails.
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result);

/**
 * @fn int IMP_AO_VOXA_SetPlaybackPipeline(int aoDevId, int aoChn, const IMPVoxaPipelineAttr *attr)
 *
 * Set AO playback Voxa pipeline.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 * @param[in] attr AO playback pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks AO playback pipeline does not support VAD sidechain. attr->with_vad must be 0.
 *
 * @attention Call this API before IMP_AO_VOXA_EnablePlayback. Pipeline attributes cannot be changed after enable.
 */
IMP_VOXA_API int IMP_AO_VOXA_SetPlaybackPipeline(int aoDevId, int aoChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackPipeline(int aoDevId, int aoChn, IMPVoxaPipelineAttr *attr)
 *
 * Get AO playback Voxa pipeline.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 * @param[out] attr AO playback pipeline attributes.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The returned attributes come from the current profile.
 *
 * @attention attr must not be NULL.
 */
IMP_VOXA_API int IMP_AO_VOXA_GetPlaybackPipeline(int aoDevId, int aoChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AO_VOXA_EnablePlayback(int aoDevId, int aoChn)
 *
 * Enable AO playback Voxa processing.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks This API is used by playback enhancement scenarios.
 *
 * @attention Enable the base AO device/channel before calling this API. Call IMP_AO_VOXA_DisablePlayback before disabling the base AO channel.
 */
IMP_VOXA_API int IMP_AO_VOXA_EnablePlayback(int aoDevId, int aoChn);

/**
 * @fn int IMP_AO_VOXA_DisablePlayback(int aoDevId, int aoChn)
 *
 * Disable AO playback Voxa processing.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks After disable, audio data on this AO channel no longer passes through the Voxa playback pipeline.
 *
 * @attention Call this API before disabling the base AO channel.
 */
IMP_VOXA_API int IMP_AO_VOXA_DisablePlayback(int aoDevId, int aoChn);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackModuleAttr(int aoDevId, int aoChn, IMPVoxaPlaybackModuleAttr *attr)
 *
 * Get attributes of a module in the AO playback pipeline.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 * @param[in,out] attr Module attribute structure. Set size and type before calling. The matching value field is filled on return.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks The requested module must be supported by the AO playback pipeline.
 *
 * @attention attr->size must be no less than sizeof(IMPVoxaPlaybackModuleAttr).
 */
IMP_VOXA_API int IMP_AO_VOXA_GetPlaybackModuleAttr(int aoDevId, int aoChn, IMPVoxaPlaybackModuleAttr *attr);

/**
 * @fn int IMP_AO_VOXA_SetPlaybackModuleAttr(int aoDevId, int aoChn, const IMPVoxaPlaybackModuleAttr *attr)
 *
 * Set attributes of a module in the AO playback pipeline.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 * @param[in] attr Module attribute structure. Set size, type and the matching value field before calling.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Normal module parameters can be updated at runtime. Get the module before modifying selected fields and calling Set. If the algorithm rejects the attributes, the module keeps its last successful value. Pipeline order changes require pipeline restart.
 *
 * @attention When the tuning tool owns Voxa configuration, this API returns failure and the tuning tool configuration wins.
 */
IMP_VOXA_API int IMP_AO_VOXA_SetPlaybackModuleAttr(int aoDevId, int aoChn, const IMPVoxaPlaybackModuleAttr *attr);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackMetrics(int aoDevId, int aoChn, IMPVoxaMetrics *metrics)
 *
 * Get AO playback Voxa runtime metrics.
 *
 * @param[in] aoDevId Audio output device ID.
 * @param[in] aoChn Audio output channel ID.
 * @param[out] metrics Voxa runtime metrics.
 *
 * @retval 0 Success.
 * @retval non-0 Failure.
 *
 * @remarks Playback pipeline does not return AEC metrics. valid, erl_db, erle_db, delay_ms and delay_stable are invalid.
 *
 * @attention Call this API after IMP_AO_VOXA_EnablePlayback succeeds.
 */
IMP_VOXA_API int IMP_AO_VOXA_GetPlaybackMetrics(int aoDevId, int aoChn, IMPVoxaMetrics *metrics);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_VOXA_H__ */
