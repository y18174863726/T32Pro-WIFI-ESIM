/*
 * Voxa 音频算法头文件。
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
 * IMP Voxa 音频算法头文件
 */

/**
 * @defgroup IMP_Voxa
 * @ingroup imp
 * @brief Voxa 音频算法模块，包含双工、录音和放音三类音频处理 pipeline。
 *
 * @section voxa_summary 1 概述
 * Voxa 接口独立于 Audio 1.0 算法接口使用。使用 Voxa 时，仍需先通过基础音频接口完成 AI、AO 或 DMIC
 * 设备及通道初始化，再调用本头文件中的 Voxa 接口配置 pipeline、模块参数并使能对应处理链路。 \n
 * 输入侧统一使用 IMP_AI_VOXA_* 接口，通过 inputType 选择 AMIC 或 DMIC。Duplex 用于带参考信号的
 * 回声消除场景，Record 用于无参考信号的录音增强场景；AO 放音使用 IMP_AO_VOXA_* 接口。AMIC 和
 * DMIC 共用同一份 Duplex、Record profile 配置，不为不同输入源分别保存参数。 \n
 * 当前 Voxa 格式能力为 8 kHz 或 16 kHz、单通道、16 bit；SDK 音频帧长度必须为 10 ms 的整数倍，
 * adapter 内部按 10 ms 子帧调用算法。多个同时运行的 Voxa pipeline 必须使用相同音频格式。 \n
 * pipeline_order 表示该 pipeline 允许的模块顺序，active_order 表示当前实际启用模块，active_order 必须是
 * pipeline_order 的有序子集。pipeline 配置需要在对应 Voxa pipeline 使能前完成。
 * @{
 */

/**
 * Voxa pipeline 最大模块数
 */
#define IMP_VOXA_MAX_MODULES 16

/**
 * Voxa EQ 最大频点数
 */
#define IMP_VOXA_EQ_MAX_POINTS 16

/**
 * Voxa AEC 频带抑制参数个数
 */
#define IMP_VOXA_AEC_BAND_NUM 4

/**
 * Voxa 路径字符串最大长度
 */
#define IMP_VOXA_PATH_MAX 256

/**
 * Voxa 模块类型定义.
 */
typedef enum {
	IMP_VOXA_MODULE_HPF = 1,		/**< 高通滤波 */
	IMP_VOXA_MODULE_HDR,		/**< HDR 录音动态范围控制 */
	IMP_VOXA_MODULE_FPN,		/**< FPN 定点噪声抑制 */
	IMP_VOXA_MODULE_AEC,		/**< 回声消除 */
	IMP_VOXA_MODULE_ANR,		/**< 自动降噪 */
	IMP_VOXA_MODULE_AGC,		/**< 自动增益 */
	IMP_VOXA_MODULE_PNR,		/**< 周期噪声抑制 */
	IMP_VOXA_MODULE_VAD,		/**< 语音活动检测 */
	IMP_VOXA_MODULE_DRC,		/**< 动态范围控制 */
	IMP_VOXA_MODULE_EQ,		/**< 均衡器 */
	IMP_VOXA_MODULE_HS,		/**< 啸叫抑制 */
	IMP_VOXA_MODULE_BUTT,
} IMPVoxaModuleType;

/**
 * Voxa 音频输入源类型定义.
 */
typedef enum {
	IMP_VOXA_INPUT_AMIC = 0,	/**< AI/模拟麦克风输入 */
	IMP_VOXA_INPUT_DMIC,		/**< 数字麦克风输入 */
	IMP_VOXA_INPUT_BUTT,
} IMPVoxaInputType;

/**
 * Voxa AEC 延时模式定义.
 */
typedef enum {
	IMP_VOXA_AEC_DELAY_AUTO = 0,	/**< 自动延时估计 */
	IMP_VOXA_AEC_DELAY_FIXED,	/**< 固定延时 */
	IMP_VOXA_AEC_DELAY_EXTERNAL,	/**< 外部传入延时 */
} IMPVoxaAecDelayMode;

/**
 * Voxa EQ 类型定义.
 */
typedef enum {
	IMP_VOXA_EQ_TYPE_LINEAR = 0,	/**< 线性频率刻度 */
	IMP_VOXA_EQ_TYPE_MEL_HTK,	/**< Mel HTK 频率刻度 */
} IMPVoxaEqType;

/**
 * Voxa pipeline 属性.
 */
typedef struct {
	int with_vad;								/**< 是否启用 VAD sidechain，AO 放音 pipeline 必须为 0 */
	uint32_t output_chn_cnt;					/**< 输出通道数；0 表示跟随输入 chnCnt，非0时不能超过输入通道数 */
	uint32_t vi_chn_cnt;						/**< Duplex VI 输出通道数；0 表示跟随输入 chnCnt，非0时不能超过输入通道数 */
	uint32_t pipeline_module_count;				/**< pipeline_order 中有效模块个数 */
	uint32_t active_module_count;				/**< active_order 中有效模块个数；为 0 时默认全部开启 */
	IMPVoxaModuleType pipeline_order[IMP_VOXA_MAX_MODULES];	/**< pipeline 模块顺序 */
	IMPVoxaModuleType active_order[IMP_VOXA_MAX_MODULES];	/**< 当前启用模块顺序，必须是 pipeline_order 的有序子集 */
} IMPVoxaPipelineAttr;

/**
 * Voxa HPF 模块参数.
 */
typedef struct {
	int enable;			/**< 是否启用模块 */
	int cutoff_hz;		/**< 截止频率，单位 Hz */
	int mode;			/**< 当前仅支持 0 */
	int reserved;			/**< 保留字段，需原样保留 */
} IMPVoxaHpfAttr;

/**
 * Voxa HDR 模块参数.
 */
typedef struct {
	int enable;				/**< 是否启用模块 */
	int min_level;			/**< 最小档位 */
	int max_level;			/**< 最大档位 */
	int start_level;		/**< 起始档位 */
	int target_level_dbfs;	/**< 目标电平，单位 dBFS */
	int update_interval_ms;	/**< 更新间隔，单位 ms */
	int max_step_up;		/**< 单次最大上调步长 */
	int max_step_down;		/**< 单次最大下调步长 */
	int clipping_threshold;	/**< 削顶检测阈值 */
	int mode;			/**< 当前仅支持 0 */
	int reserved;			/**< 保留字段，需原样保留 */
} IMPVoxaHdrAttr;

/**
 * Voxa FPN 模块参数.
 */
typedef struct {
	int enable;									/**< 是否启用模块 */
	int policy_level;							/**< 抑制策略等级 */
	int notch_enabled;							/**< 是否启用陷波处理 */
	float notch_min_freq_hz;					/**< 陷波最低频率，单位 Hz */
	int notch_passes;							/**< 陷波处理次数 */
	int low_mid_preserve_enabled;				/**< 是否启用中低频保护 */
	float low_mid_preserve_mix;					/**< 中低频保护混合比例 */
	char profile_bin_path[IMP_VOXA_PATH_MAX];	/**< FPN profile bin 文件路径 */
	int mode;								/**< 当前仅支持 0 */
	int reserved;							/**< 保留字段，需原样保留 */
} IMPVoxaFpnAttr;

/**
 * Voxa AEC 模块参数.
 */
typedef struct {
	int enable;										/**< 是否启用模块 */
	IMPVoxaAecDelayMode delay_mode;			/**< 延时模式 */
	int fixed_delay_ms;							/**< 固定延时，单位 ms */
	int delay_headroom_ms;						/**< 延时余量，单位 ms */
	int auto_initial_delay_ms;					/**< 自动模式初始延时，单位 ms */
	int stable_delay_estimation_interval_ms;		/**< 稳定延时估计间隔，单位 ms */
	int warm_start_delay_enabled;				/**< 是否启用 warm start 延时 */
	int delay_search_min_ms;						/**< 自动延时搜索下限，单位 ms */
	int delay_search_max_ms;						/**< 自动延时搜索上限，单位 ms */
	int startup_echo_suppression_level;			/**< 启动阶段回声抑制等级 */
	int filter_length_blocks;					/**< 滤波器长度，单位 block */
	int filter_convergence_speed;				/**< 滤波器收敛速度 */
	int echo_suppression_level;					/**< 回声抑制等级 */
	int double_talk_detection_sensitivity;		/**< 双讲检测灵敏度 */
	int nearend_protection_level;				/**< 近端保护等级 */
	int nearend_hold_ms;							/**< 近端保持时间，单位 ms */
	int band_suppression_level[IMP_VOXA_AEC_BAND_NUM];	/**< 分频带抑制等级 */
	int mode;									/**< 当前仅支持 0 */
	int reserved;								/**< 保留字段，需原样保留 */
} IMPVoxaAecAttr;

/**
 * Voxa ANR 模块参数.
 */
typedef struct {
	int enable;							/**< 是否启用模块 */
	int max_suppression_db;				/**< 最大降噪量，单位 dB */
	int over_suppression_level;			/**< 过抑制等级 */
	int speech_protection_level;		/**< 语音保护等级 */
	int speech_trigger_threshold;		/**< 语音触发阈值 */
	int noise_trigger_threshold;		/**< 噪声触发阈值 */
	int noise_update_speed;				/**< 噪声更新速度 */
	int snr_smoothing;					/**< SNR 平滑系数 */
	int speech_prob_smoothing;			/**< 语音概率平滑系数 */
	int low_freq_suppression_enabled;	/**< 是否启用低频抑制 */
	int low_freq_suppression_db;		/**< 低频抑制量，单位 dB */
	int mode;							/**< 当前仅支持 0 */
	int reserved;							/**< 保留字段，需原样保留 */
} IMPVoxaAnrAttr;

/**
 * Voxa AGC 模块参数.
 */
typedef struct {
	int enable;					/**< 是否启用模块 */
	int target_level_dbfs;		/**< 目标电平，单位 dBFS */
	int max_gain_db;			/**< 最大增益，单位 dB */
	int min_gain_db;			/**< 最小增益，单位 dB */
	int gain_up_speed;			/**< 增益上升速度 */
	int gain_down_speed;		/**< 增益下降速度 */
	int decay_ms;				/**< 衰减时间，单位 ms */
	int vad_control_enabled;	/**< 是否启用 VAD 控制 */
	int vad_threshold;			/**< VAD 控制阈值 */
	int noise_max_gain_db;		/**< 噪声段最大增益，单位 dB */
	int mode;					/**< 当前仅支持 0 */
	int reserved;					/**< 保留字段，需原样保留 */
} IMPVoxaAgcAttr;

/**
 * Voxa VAD 模块参数.
 */
typedef struct {
	int enable;			/**< 是否启用已创建的 VAD sidechain */
	int sensitivity;		/**< VAD 灵敏度 */
	int frame_size_ms;		/**< VAD 帧长，单位 ms */
	int mode;			/**< 当前仅支持 0 */
	int reserved;			/**< 保留字段，需原样保留 */
} IMPVoxaVadAttr;

/**
 * Voxa VAD 运行结果.
 */
typedef struct {
	int valid;			/**< 结果是否有效；首次处理足够数据前为 0 */
	float probability;		/**< 平滑后的语音概率，范围 0.0~1.0 */
} IMPVoxaVadResult;

/**
 * Voxa Duplex VI 帧数据.
 */
typedef struct {
	uint32_t size;			/**< 结构体大小，调用前必须设置为 sizeof(IMPVoxaViFrame) */
	int16_t *data;			/**< 客户接收 buffer */
	uint32_t capacity_bytes;	/**< 客户 buffer 容量，单位字节 */
	uint32_t data_bytes;		/**< 实际返回的 VI 数据长度，单位字节 */
	uint32_t channel_count;	/**< 实际 VI 通道数 */
} IMPVoxaViFrame;

/**
 * Voxa PNR 模块参数.
 */
typedef struct {
	int enable;						/**< 是否启用模块 */
	int suppression_level;			/**< 抑制等级 */
	int vad_control_enabled;		/**< 是否使用 VAD 概率保护语音 */
	int speech_protection_level;	/**< 语音保护等级 */
	int harmonic_protection_level;	/**< 谐波保护等级 */
	int artifact_smooth_level;		/**< 伪影平滑等级 */
	int low_freq_protection_level;	/**< 低频保护等级 */
	int mode;						/**< 当前仅支持 0 */
	int reserved;					/**< 保留字段，需原样保留 */
} IMPVoxaPnrAttr;

/**
 * Voxa DRC 模块参数.
 */
typedef struct {
	int enable;			/**< 是否启用模块 */
	int threshold_low;	/**< 低阈值 */
	int threshold_high;	/**< 高阈值 */
	float ratio;		/**< 压缩比 */
	int mode;			/**< 当前仅支持 0 */
	int reserved;			/**< 保留字段，需原样保留 */
} IMPVoxaDrcAttr;

/**
 * Voxa EQ 模块参数.
 */
typedef struct {
	int enable;								/**< 是否启用模块 */
	IMPVoxaEqType type;					/**< EQ 频率刻度类型 */
	int freq_low_hz;						/**< 最低频率，单位 Hz */
	int freq_high_hz;						/**< 最高频率，单位 Hz */
	int gain_count;							/**< gain_db 中有效增益个数 */
	float gain_db[IMP_VOXA_EQ_MAX_POINTS];	/**< EQ 增益数组，单位 dB */
	int mode;							/**< 当前仅支持 0 */
	int reserved;						/**< 保留字段，需原样保留 */
} IMPVoxaEqAttr;

/**
 * Voxa HS 模块参数.
 */
typedef struct {
	int enable;						/**< 是否启用模块 */
	float notch_q;					/**< 陷波 Q 值 */
	float papr_threshold_db;		/**< PAPR 阈值，单位 dB */
	float ptpr_threshold_db;		/**< PTPR 阈值，单位 dB */
	float pnpr_threshold_db;		/**< PNPR 阈值，单位 dB */
	int suppression_hold_frames;	/**< 抑制保持帧数 */
	int mode;						/**< 当前仅支持 0 */
	int reserved;						/**< 保留字段，需原样保留 */
} IMPVoxaHsAttr;

/**
 * Voxa 双工 pipeline 模块参数联合结构.
 */
typedef struct {
	uint32_t size;					/**< 结构体大小，必须设置为 sizeof(IMPVoxaDuplexModuleAttr) */
	IMPVoxaModuleType type;		/**< 要读写的双工模块类型 */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF 模块参数 */
		IMPVoxaHdrAttr hdr;		/**< HDR 模块参数 */
		IMPVoxaAecAttr aec;		/**< AEC 模块参数 */
		IMPVoxaAnrAttr anr;		/**< ANR 模块参数 */
		IMPVoxaAgcAttr agc;		/**< AGC 模块参数 */
		IMPVoxaVadAttr vad;		/**< VAD 模块参数 */
		IMPVoxaPnrAttr pnr;		/**< PNR 模块参数 */
		IMPVoxaEqAttr eq;		/**< EQ 模块参数 */
		IMPVoxaHsAttr hs;		/**< HS 模块参数 */
	} value;						/**< 双工模块参数值 */
} IMPVoxaDuplexModuleAttr;

/**
 * Voxa 录音 pipeline 模块参数联合结构.
 */
typedef struct {
	uint32_t size;					/**< 结构体大小，必须设置为 sizeof(IMPVoxaRecordModuleAttr) */
	IMPVoxaModuleType type;		/**< 要读写的录音模块类型 */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF 模块参数 */
		IMPVoxaHdrAttr hdr;		/**< HDR 模块参数 */
		IMPVoxaFpnAttr fpn;		/**< FPN 模块参数 */
		IMPVoxaAnrAttr anr;		/**< ANR 模块参数 */
		IMPVoxaAgcAttr agc;		/**< AGC 模块参数 */
		IMPVoxaVadAttr vad;		/**< VAD 模块参数 */
		IMPVoxaPnrAttr pnr;		/**< PNR 模块参数 */
		IMPVoxaDrcAttr drc;		/**< DRC 模块参数 */
		IMPVoxaEqAttr eq;		/**< EQ 模块参数 */
		IMPVoxaHsAttr hs;		/**< HS 模块参数 */
	} value;						/**< 录音模块参数值 */
} IMPVoxaRecordModuleAttr;

/**
 * Voxa 放音 pipeline 模块参数联合结构.
 */
typedef struct {
	uint32_t size;					/**< 结构体大小，必须设置为 sizeof(IMPVoxaPlaybackModuleAttr) */
	IMPVoxaModuleType type;		/**< 要读写的放音模块类型 */
	union {
		IMPVoxaHpfAttr hpf;		/**< HPF 模块参数 */
		IMPVoxaAnrAttr anr;		/**< ANR 模块参数 */
		IMPVoxaAgcAttr agc;		/**< AGC 模块参数 */
		IMPVoxaEqAttr eq;		/**< EQ 模块参数 */
	} value;						/**< 放音模块参数值 */
} IMPVoxaPlaybackModuleAttr;

/**
 * Voxa 运行状态信息.
 */
typedef struct {
	int valid;					/**< AEC 指标是否有效，仅双工 pipeline 有效 */
	float erl_db;				/**< Echo Return Loss，单位 dB，仅双工 pipeline 有效 */
	float erle_db;				/**< Echo Return Loss Enhancement，单位 dB，仅双工 pipeline 有效 */
	int delay_ms;				/**< 当前估计延时，单位 ms，仅双工 pipeline 有效 */
	int delay_stable;			/**< 延时是否稳定，仅双工 pipeline 有效 */
	float input_level_dbfs;		/**< 输入电平，单位 dBFS */
	float output_level_dbfs;		/**< 输出电平，单位 dBFS */
	int input_clipped;			/**< 输入是否削顶 */
	int output_clipped;			/**< 输出是否削顶 */
	int agc_gain_valid;			/**< AGC 增益是否有效 */
	float agc_gain_db;			/**< AGC 增益，单位 dB */
	uint32_t frame_count;		/**< 已处理帧数 */
} IMPVoxaMetrics;

/**
 * @fn int IMP_VOXA_SetProfileBinPath(const char *path)
 *
 * 设置 Voxa profile bin 文件路径。
 *
 * @param[in] path profile bin 文件路径，字符串长度必须小于 IMP_VOXA_PATH_MAX。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 该接口只设置后续 Voxa 初始化或重新加载时使用的 profile bin 路径。
 *
 * @attention 当调试工具接管 Voxa 配置时，该接口会返回失败，配置以调试工具为准。
 */
IMP_VOXA_API int IMP_VOXA_SetProfileBinPath(const char *path);

/**
 * @fn int IMP_AI_VOXA_SetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr)
 *
 * 设置输入双工 Voxa pipeline。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] attr 输入双工 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks active_order 必须是 pipeline_order 的有序子集。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableDuplex 前调用，pipeline 使能后不支持修改。
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr)
 *
 * 获取输入双工 Voxa pipeline。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[out] attr 输入双工 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 返回当前 profile 中保存的 pipeline 配置。
 *
 * @attention attr 不能为空。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_EnableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn, int aoDevId, int aoChn)
 *
 * 使能输入双工 Voxa 处理。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] aoDevId 作为回声参考的音频输出设备号。
 * @param[in] aoChn 作为回声参考的音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 该接口用于需要 AEC 参考信号的对讲场景。
 *
 * @attention 调用前必须先使能对应输入源、AO 基础设备及通道；DMIC 输入还需要在 IMP_DMIC_Enable 前调用
 * IMP_DMIC_SetUserInfo(inputDevId, aecDmicId, 1) 开启参考通路；关闭时应先调用 IMP_AI_VOXA_DisableDuplex。
 */
IMP_VOXA_API int IMP_AI_VOXA_EnableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn, int aoDevId, int aoChn);

/**
 * @fn int IMP_AI_VOXA_DisableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * 关闭输入双工 Voxa 处理。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 关闭后对应输入源的音频数据不再经过 Voxa 双工 pipeline 处理。
 *
 * @attention 关闭对应输入源或 AO 基础通道前应先调用该接口。
 */
IMP_VOXA_API int IMP_AI_VOXA_DisableDuplex(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_SetDuplexExternalDelay(IMPVoxaInputType inputType, int inputDevId, int inputChn, int extDelayMs)
 *
 * 设置输入双工 pipeline 的外部 AEC 延时。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] extDelayMs 外部延时，范围 0~500 ms。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 客户按完整 SDK 音频帧更新一次即可；同一 SDK 帧拆分出的多个 10 ms 算法子帧使用相同延时值。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableDuplex 成功后调用，并且 AEC delay_mode 必须为 IMP_VOXA_AEC_DELAY_EXTERNAL。新值用于后续处理的音频帧。
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexExternalDelay(IMPVoxaInputType inputType, int inputDevId, int inputChn, int extDelayMs);

/**
 * @fn int IMP_AI_VOXA_GetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaDuplexModuleAttr *attr)
 *
 * 获取输入双工 pipeline 中指定模块参数。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in,out] attr 模块参数结构体，调用前必须设置 size 和 type，返回时填充 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 可读取的模块必须属于输入双工 pipeline 支持范围。
 *
 * @attention attr->size 必须不小于 sizeof(IMPVoxaDuplexModuleAttr)。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaDuplexModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_SetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaDuplexModuleAttr *attr)
 *
 * 设置输入双工 pipeline 中指定模块参数。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] attr 模块参数结构体，必须设置 size、type 以及 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 普通模块参数和 VAD 参数均支持运行时更新，但 VAD sidechain 必须已创建；如果只修改部分字段，应先 Get 再修改后 Set。算法拒绝参数时，该模块保持上一次成功值。`with_vad` 及 pipeline 顺序变更需要重启 Voxa pipeline。
 *
 * @attention 调试工具接管 Voxa 配置时，该接口会返回失败，配置以调试工具为准。
 */
IMP_VOXA_API int IMP_AI_VOXA_SetDuplexModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaDuplexModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetDuplexMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics)
 *
 * 获取输入双工 Voxa 运行状态。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[out] metrics Voxa 运行状态信息。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 双工 pipeline 可返回 AEC 延时、ERL、ERLE 以及通用电平、削顶、AGC、帧计数信息。
 *
 * @attention 需要在 IMP_AI_VOXA_EnableDuplex 成功后调用。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics);

/**
 * @fn int IMP_AI_VOXA_GetDuplexVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result)
 *
 * 获取输入双工 pipeline 的 VAD 结果。
 *
 * @param[out] result VAD 结果；失败时内容清零。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks SDK 仅在调用本接口时查询算法 VAD 结果，不自动打印 VAD 日志。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableDuplex 成功后调用，并且 pipeline 必须开启 with_vad；否则返回失败。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result);

/**
 * @fn int IMP_AI_VOXA_GetDuplexVIFrame(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaViFrame *frame)
 *
 * 获取输入双工 pipeline 的一帧完整 VI 数据。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in,out] frame VI 帧结构体。调用前必须设置 size、data 和 capacity_bytes。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 该接口按客户完整音频帧返回 VI 数据，不返回算法内部 10 ms 子帧。队列为空时最多等待 5 秒；等待超时、pipeline 关闭或客户 buffer 不足时返回失败，且不会弹出队列中的数据。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableDuplex 成功后调用。客户只需要填写 size、data 和 capacity_bytes；成功后使用 data 和 data_bytes。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetDuplexVIFrame(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaViFrame *frame);

/**
 * @fn int IMP_AI_VOXA_SetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr)
 *
 * 设置输入录音 Voxa pipeline。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] attr 输入录音 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks active_order 必须是 pipeline_order 的有序子集，with_vad 可用于开启录音 VAD sidechain。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableRecord 前调用，pipeline 使能后不支持修改。
 */
IMP_VOXA_API int IMP_AI_VOXA_SetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr)
 *
 * 获取输入录音 Voxa pipeline。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[out] attr 输入录音 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 返回当前 profile 中保存的输入录音 pipeline 配置。
 *
 * @attention attr 不能为空。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordPipeline(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AI_VOXA_EnableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * 使能输入录音 Voxa 处理。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 该接口用于无回声参考的录音增强场景。
 *
 * @attention 调用前必须先使能对应输入源的基础设备及通道；关闭时应先调用 IMP_AI_VOXA_DisableRecord。
 */
IMP_VOXA_API int IMP_AI_VOXA_EnableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_DisableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn)
 *
 * 关闭输入录音 Voxa 处理。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 关闭后对应输入源的音频数据不再经过 Voxa 录音 pipeline 处理。
 *
 * @attention 关闭对应输入源的基础通道前应先调用该接口。
 */
IMP_VOXA_API int IMP_AI_VOXA_DisableRecord(IMPVoxaInputType inputType, int inputDevId, int inputChn);

/**
 * @fn int IMP_AI_VOXA_GetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaRecordModuleAttr *attr)
 *
 * 获取输入录音 pipeline 中指定模块参数。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in,out] attr 模块参数结构体，调用前必须设置 size 和 type，返回时填充 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 可读取的模块必须属于输入录音 pipeline 支持范围。
 *
 * @attention attr->size 必须不小于 sizeof(IMPVoxaRecordModuleAttr)。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaRecordModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_SetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaRecordModuleAttr *attr)
 *
 * 设置输入录音 pipeline 中指定模块参数。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[in] attr 模块参数结构体，必须设置 size、type 以及 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 普通模块参数和 VAD 参数均支持运行时更新，但 VAD sidechain 必须已创建；如果只修改部分字段，应先 Get 再修改后 Set。算法拒绝参数时，该模块保持上一次成功值。`with_vad` 及 pipeline 顺序变更需要重启 Voxa pipeline。
 *
 * @attention 调试工具接管 Voxa 配置时，该接口会返回失败，配置以调试工具为准。
 */
IMP_VOXA_API int IMP_AI_VOXA_SetRecordModuleAttr(IMPVoxaInputType inputType, int inputDevId, int inputChn, const IMPVoxaRecordModuleAttr *attr);

/**
 * @fn int IMP_AI_VOXA_GetRecordMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics)
 *
 * 获取输入录音 Voxa 运行状态。
 *
 * @param[in] inputType 音频输入源类型，选择 AMIC 或 DMIC。
 * @param[in] inputDevId 音频输入设备号。
 * @param[in] inputChn 音频输入通道号。
 * @param[out] metrics Voxa 运行状态信息。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 录音 pipeline 不返回 AEC 指标，valid、erl_db、erle_db、delay_ms、delay_stable 固定无效。
 *
 * @attention 需要在 IMP_AI_VOXA_EnableRecord 成功后调用。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordMetrics(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaMetrics *metrics);

/**
 * @fn int IMP_AI_VOXA_GetRecordVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result)
 *
 * 获取输入录音 pipeline 的 VAD 结果。
 *
 * @param[out] result VAD 结果；失败时内容清零。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks SDK 仅在调用本接口时查询算法 VAD 结果，不自动打印 VAD 日志。
 *
 * @attention 必须在 IMP_AI_VOXA_EnableRecord 成功后调用，并且 pipeline 必须开启 with_vad；否则返回失败。
 */
IMP_VOXA_API int IMP_AI_VOXA_GetRecordVADResult(IMPVoxaInputType inputType, int inputDevId, int inputChn, IMPVoxaVadResult *result);

/**
 * @fn int IMP_AO_VOXA_SetPlaybackPipeline(int aoDevId, int aoChn, const IMPVoxaPipelineAttr *attr)
 *
 * 设置 AO 放音 Voxa pipeline。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 * @param[in] attr AO 放音 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks AO 放音 pipeline 不支持 VAD sidechain，attr->with_vad 必须为 0。
 *
 * @attention 必须在 IMP_AO_VOXA_EnablePlayback 前调用，pipeline 使能后不支持修改。
 */
IMP_VOXA_API int IMP_AO_VOXA_SetPlaybackPipeline(int aoDevId, int aoChn, const IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackPipeline(int aoDevId, int aoChn, IMPVoxaPipelineAttr *attr)
 *
 * 获取 AO 放音 Voxa pipeline。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 * @param[out] attr AO 放音 pipeline 属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 返回当前 profile 中保存的 AO 放音 pipeline 配置。
 *
 * @attention attr 不能为空。
 */
IMP_VOXA_API int IMP_AO_VOXA_GetPlaybackPipeline(int aoDevId, int aoChn, IMPVoxaPipelineAttr *attr);

/**
 * @fn int IMP_AO_VOXA_EnablePlayback(int aoDevId, int aoChn)
 *
 * 使能 AO 放音 Voxa 处理。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 该接口用于放音增强场景。
 *
 * @attention 调用前必须先使能对应 AO 基础设备及通道；关闭时应先调用 IMP_AO_VOXA_DisablePlayback。
 */
IMP_VOXA_API int IMP_AO_VOXA_EnablePlayback(int aoDevId, int aoChn);

/**
 * @fn int IMP_AO_VOXA_DisablePlayback(int aoDevId, int aoChn)
 *
 * 关闭 AO 放音 Voxa 处理。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 关闭后对应 AO 音频数据不再经过 Voxa 放音 pipeline 处理。
 *
 * @attention 关闭基础 AO 通道前应先调用该接口。
 */
IMP_VOXA_API int IMP_AO_VOXA_DisablePlayback(int aoDevId, int aoChn);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackModuleAttr(int aoDevId, int aoChn, IMPVoxaPlaybackModuleAttr *attr)
 *
 * 获取 AO 放音 pipeline 中指定模块参数。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 * @param[in,out] attr 模块参数结构体，调用前必须设置 size 和 type，返回时填充 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 可读取的模块必须属于 AO 放音 pipeline 支持范围。
 *
 * @attention attr->size 必须不小于 sizeof(IMPVoxaPlaybackModuleAttr)。
 */
IMP_VOXA_API int IMP_AO_VOXA_GetPlaybackModuleAttr(int aoDevId, int aoChn, IMPVoxaPlaybackModuleAttr *attr);

/**
 * @fn int IMP_AO_VOXA_SetPlaybackModuleAttr(int aoDevId, int aoChn, const IMPVoxaPlaybackModuleAttr *attr)
 *
 * 设置 AO 放音 pipeline 中指定模块参数。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 * @param[in] attr 模块参数结构体，必须设置 size、type 以及 value 中对应模块参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 普通模块参数支持运行时更新；如果只修改部分字段，应先 Get 再修改后 Set。算法拒绝参数时，该模块保持上一次成功值。pipeline 顺序变更需要重启 Voxa pipeline。
 *
 * @attention 调试工具接管 Voxa 配置时，该接口会返回失败，配置以调试工具为准。
 */
IMP_VOXA_API int IMP_AO_VOXA_SetPlaybackModuleAttr(int aoDevId, int aoChn, const IMPVoxaPlaybackModuleAttr *attr);

/**
 * @fn int IMP_AO_VOXA_GetPlaybackMetrics(int aoDevId, int aoChn, IMPVoxaMetrics *metrics)
 *
 * 获取 AO 放音 Voxa 运行状态。
 *
 * @param[in] aoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 * @param[out] metrics Voxa 运行状态信息。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remarks 放音 pipeline 不返回 AEC 指标，valid、erl_db、erle_db、delay_ms、delay_stable 固定无效。
 *
 * @attention 需要在 IMP_AO_VOXA_EnablePlayback 成功后调用。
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
