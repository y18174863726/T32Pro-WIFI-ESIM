/*
 * 音频工具头文件。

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
 * IMP 音频输入输出头文件
 */

/**
 * @defgroup IMP_Audio
 * @ingroup imp
 * @brief 音频模块，包含录放音、音频编解码、音量及增益设置、回声消除、自动增益等功能

 * @section audio_summary 1 概述
 * 音频功能包含音频输入,音频输出,回音消除,音频编码和音频解码5个模块. \n
 * 其中音频输入和音频输出存在设备和通道的概念.一个麦克风视为一个设备，一个麦克风可以有多路通道输入. \n
 * 同样，一个扬声器视为一个放音设备，一个扬声器也可以有多路通道输出. \n
 * 音频 API 中一个设备只支持一个通道. \n
 * 回音消除位于音频输入接口中,具体说明在功能描述中体现. \n
 * 音频编码当前内置支持PT_G711A、PT_G711U、PT_G726和PT_ADPCM格式音频编码,如需要增加新的编码方式,需要注册编码器. \n
 * 音频解码当前内置支持PT_G711A、PT_G711U、PT_G726和PT_ADPCM格式音频解码,如需要增加新的解码方式,需要注册解码器. \n
 * @section audio_function_description 2 功能描述
 * 以下是对每个模块的具体说明
 * @subsection audio_in 2.1 音频输入
 * IMP_AI_* 音频输入设备 ID 当前有效范围为 [0, 1]，音频输入通道当前只支持通道0. \n
 * 其中模拟麦克风通常使用 audioDevId = 1；数字麦克风建议使用独立的 IMP_DMIC_* 接口，DMIC 设备号为 0、通道号为 0. \n
 * 音频输入的音量设置,音量的取值范围为[-30 ~ 120]. -30代表静音,120表示将声音放大30dB,步长0.5dB.其中60是音量设置的一个临界点，\n
 * 在这个值上软件不对音量做增加或减小，当音量值小于60时，每下降1，音量减小0.5dB；当音量值大于60时，上增加1，音量增加0.5dB。
 * @subsection audio_out 2.2 音频输出
 * 音频输出设备 ID 当前实现只支持0, 对应默认扬声器. \n
 * 音频输出通道当前API只支持通道0. \n
 * 音频输出的音量设置,音量的取值范围为[-30 ~ 120]. -30代表静音,120表示将声音放大30dB,步长0.5dB.其中60是音量设置的一个临界点，\n
 * 在这个值上软件不对音量做增加或减小，当音量值小于60时，每下降1，音量减小0.5dB；当音量值大于60时，上增加1，音量增加0.5dB. \n
 * @subsection audio_aec 2.3 回音消除
 * 回音消除属于音频输入接口中的一项功能,所以在使能回音消除时必须先使能音频输入设备和通道. \n
 * 回音消除当前支持音频采样率为8 kHz和16 kHz，一帧数据采样数为10ms音频数据的整数倍（如：8 kHz采样率，送入的数据为：8000 × 2 / 100 = 160byte的整数倍）。\n
 * 回音消除针对不同的设备，不同的封装，回音消除会有不同的效果. \n
 * 回音消除目前不支持自适应，所以针对不同设备有单独的回音消除参数, \n
 * 回音消除的参数文件位于/etc/webrtc_profile.ini 配置文件中. \n
 * 配置文件格式为如下(以下列出主要需要调试的三个参数): \n
 * [Set_Far_Frame] \n
 * Frame_V=0.3 \n
 * [Set_Near_Frame] \n
 * Frame_V=0.1 \n
 * delay_ms=150 \n

 * 其中第一个标签[Set_Far_Frame]中的内容代表远端参数,即扬声器端放音数据参数. \n
 * Frame_V 代表音频幅值比例,调节该参数可以调节放音数据的幅度(此幅度只用于回音消除). \n
 * 其中第一个标签[Set_Near_Frame]中的内容代表近端参数,即麦克风端录音数据参数. \n
 * Frame_V 代表音频幅值比例,调节该参数可以调节录音数据的幅度(此幅度只用于回音消除). \n
 * delay_ms 由于软件和硬件具有延时性,且扬声器与麦克风的安放有一定距离,扬声器放音数据会重新被麦克风采样,所以扬声器数据在麦克风数据中体现会存在一定延时. \n
 * 该时间代表放音数据在录音数据中的时间差. \n

 * @subsection audio_enc 2.4 音频编码
 * 音频编码目前音频API内置支持PT_G711A、PT_G711U、PT_G726和PT_ADPCM格式音频编码,如果需要增加新的编码方式,需要调用IMP_AENC_RegisterEncoder接口进行注册编码器.
 * @subsection audio_dec 2.5 音频解码
 * 音频解码目前音频API内置支持PT_G711A、PT_G711U、PT_G726和PT_ADPCM格式音频解码,如果需要增加新的解码方式,需要调用IMP_ADEC_RegisterDecoder接口进行注册解码器.
 *
 * @attention 当前AI有效设备号为0和1，AI有效通道号为0；当前AO有效设备号为0，AO有效通道号为0。
 * 调用方必须自行限制为这些非负取值。
 * @attention 音频处理算法接口使用进程内全局句柄；当前实现中AI算法固定作用于AI设备1通道0，
 * AO算法固定作用于AO设备0通道0，不支持为多个AI/AO通道独立创建多套算法实例。
 * @attention 同一通道的Get/Release、Enable/Disable、算法开关和音量/增益配置建议由调用方串行化；
 * SDK不为所有公开音频API提供跨线程互斥契约，建议同一通道相关操作由调用方串行化。
 * @{
 */

/**
 * 最大音频帧缓存数
 */
#define MAX_AUDIO_FRAME_NUM 50

/**
 * 音频内外部codec选择
 */
#define SELECT_INTERNAL 0
#define SELECT_EXTERNAL 1
#define SELECT_INTERNAL_MIC_EXTERNAL_SPK  2
#define SELECT_INTERNAL_SPK_EXTERNAL_MIC  3

/**
 * 音频流阻塞类型
 */
typedef enum {
	BLOCK = 0,				/**< 阻塞；仅该值触发阻塞路径 */
	NOBLOCK = 1,			/**< 非阻塞；调用方只应传入BLOCK或NOBLOCK */
} IMPBlock;

/**
 * 音频采样率定义.
 */
typedef enum {
	AUDIO_SAMPLE_RATE_8000	= 8000,		/**< 8 kHz采样率 */
	AUDIO_SAMPLE_RATE_12000	= 12000,	/**< 12 kHz采样率 */
	AUDIO_SAMPLE_RATE_16000 = 16000,	/**< 16 kHz采样率 */
	AUDIO_SAMPLE_RATE_24000 = 24000,	/**< 24 kHz采样率 */
	AUDIO_SAMPLE_RATE_32000 = 32000,	/**< 32 kHz采样率 */
	AUDIO_SAMPLE_RATE_44100 = 44100,	/**< 44.1 kHz采样率 */
	AUDIO_SAMPLE_RATE_48000 = 48000,	/**< 48 kHz采样率 */
	AUDIO_SAMPLE_RATE_96000 = 96000,	/**< 96 kHz采样率 */
} IMPAudioSampleRate;

/**
 * 音频采样精度定义.
 */
typedef enum {
	AUDIO_BIT_WIDTH_16 = 16,		/**< 16bit采样精度 */
	AUDIO_BIT_WIDTH_24 = 24,		/**< 24bit采样精度 */
} IMPAudioBitWidth;

/**
 * 音频声道模式定义.
 */
typedef enum {
	AUDIO_SOUND_MODE_MONO	= 1,	/**< 单声道 */
	AUDIO_SOUND_MODE_STEREO = 2,	/**< 双声道 */
} IMPAudioSoundMode;

/**
 * 回音消除通道选择.
 */
typedef enum {
	AUDIO_AEC_CHANNEL_FIRST_LEFT = 0,	/**< 选择左声道或者通道1做回音消除*/
	AUDIO_AEC_CHANNEL_SECOND_RIGHT = 1,	/**< 选择右声道或者通道2做回音消除*/
	AUDIO_AEC_CHANNEL_THIRD = 2,	/**< 选择通道3做回音消除；当前IMP_AI_SetChnParam不支持 */
	AUDIO_AEC_CHANNEL_FOURTH = 3,	/**< 选择通道4回音消除；当前IMP_AI_SetChnParam不支持 */
} IMPAudioAecChn;

/**
 * 定义音频类型枚举.
 */
typedef enum {
	PT_PCM		= 0,	/**< PCM 音频格式 */
	PT_G711A	= 1,	/**< G.711 A律音频格式 */
	PT_G711U	= 2,	/**< G.711 u律音频格式 */
	PT_G726		= 3,	/**< G.726 音频格式 */
	PT_AEC		= 4,	/**< AEC 音频格式；当前AENC/ADEC内置表未注册该类型 */
	PT_ADPCM	= 5,	/**< ADPCM 音频格式；当前AENC/ADEC内置支持 */
	PT_MAX		= 6,	/**< 音频格式类型边界值；内置类型应小于该值，自定义编解码器句柄从该值开始分配 */
} IMPAudioPalyloadType;

/**
 * 定义音频录音算法处理顺序.
 */
typedef enum {
	AI_MODULE_NS = 0,	/**< 音频输入降噪模块 */
	AI_MODULE_AGC,		/**< 音频输入自动增益控制模块 */
	AI_MODULE_HPF,		/**< 音频输入高通滤波模块 */
	AI_MODULE_BUTT		/**< 音频输入算法模块边界值；order数组元素必须小于该值 */
} AudioAI_Type;

/**
 * 定义音频放音算法处理顺序.
 */
typedef enum {
	 AO_MODULE_HPF = 0,	/**< 音频输出高通滤波模块 */
	 AO_MODULE_AGC,		/**< 音频输出自动增益控制模块 */
	 AO_MODULE_NS,		/**< 音频输出降噪模块 */
	 AO_MODULE_BUTT		/**< 音频输出算法模块边界值；order数组元素必须小于该值 */
} AudioAO_Type;

/**
 * 定义解码方式.
 */
typedef enum {
	ADEC_MODE_PACK	 = 0,	/**< Pack 方式解码；当前ADEC实现不读取该字段 */
	ADEC_MODE_STREAM = 1,	/**< Stream 方式解码；当前ADEC实现不读取该字段 */
} IMPAudioDecMode;

/**
 * 音频输入输出设备属性.
 */
typedef struct {
	IMPAudioSampleRate samplerate;		/**< 音频采样率，单位Hz；必须使用本枚举中的有效值，不能为0 */
	IMPAudioBitWidth bitwidth;			/**< 音频采样精度；AI/AO当前仅支持16bit或24bit，音频算法仅支持16bit */
	IMPAudioSoundMode soundmode;		/**< 音频声道模式；AI支持MONO/STEREO，AO当前仅支持MONO */
	int frmNum;							/**< 缓存帧的数目, 取值范围:[2, MAX_AUDIO_FRAME_NUM]，无默认值 */
	int numPerFrm;						/**< 每帧采样点个数，必须大于0；建议为10ms整数倍，若小于40ms且按10ms对齐，AI/AO内部会扩展到40ms处理 */
	int chnCnt;							/**< 声道数；AI单声道为1、立体声为2，AO当前仅支持1 */
} IMPAudioIOAttr;

/**
 * 音频帧结构体.
 */
typedef struct {
	IMPAudioBitWidth bitwidth;			/**< 音频采样精度；AI取帧时由SDK回填，作为输入时应与通道属性一致 */
	IMPAudioSoundMode soundmode;		/**< 音频声道模式；AI取帧时由SDK回填，作为输入时应与通道属性一致 */
	uint32_t *virAddr;					/**< 音频帧数据虚拟地址；作为输入必须非NULL，作为AI输出由SDK持有，Release后失效 */
	uint32_t phyAddr;					/**< 音频帧数据物理地址；当前AI/AO软件路径通常不依赖该字段 */
	int64_t timeStamp;					/**< 音频帧数据时间戳，单位us；AI输出由SDK回填，AO/AENC输入当前不使用 */
	int seq;							/**< 音频帧序号；AI输出由SDK维护，AO/AENC输入当前不使用 */
	int len;							/**< 音频帧长度，单位byte；作为输入必须大于0且不超过接口规定的周期长度 */
} IMPAudioFrame;

/**
 * 音频通道参数结构体.
 */
typedef struct {
	int usrFrmDepth;					/**< 音频帧缓存深度，取值范围[2, frmNum]；必须在使能AI通道前配置 */
	IMPAudioAecChn aecChn;				/**< 选择回音消除的通道，当前AI路径仅支持左/右声道（0/1） */
	int Rev;							/**< 保留；当前实现不读取，建议初始化为0 */
} IMPAudioIChnParam;

/**
 * 音频输出通道的数据缓存状态结构体.
 */
typedef struct {
	int chnTotalNum;				/**< 输出通道总的缓存块数；由SDK回填 */
	int chnFreeNum;					/**< 空闲缓存块数；由SDK回填 */
	int chnBusyNum;					/**< 被占用的缓存块数；由SDK回填 */
} IMPAudioOChnState;

/**
 * 定义音频码流结构体.
 */
typedef struct {
	uint8_t *stream;				/**< 数据流指针；作为输入时由调用者持有，作为AENC/ADEC取流输出时由SDK持有，Release后失效 */
	uint32_t phyAddr;				/**< 数据流物理地址；AENC/ADEC软件编解码取流当前不填充该字段 */
	int len;						/**< 音频码流长度，单位：byte */
	int64_t timeStamp;				/**< 时间戳，单位：us；ADEC取流当前不填充该字段 */
	int seq;						/**< 音频码流序号；AENC/ADEC软件编解码取流当前不填充该字段 */
} IMPAudioStream;

/**
 * 定义音频编码通道属性结构体.
 */
typedef struct {
	IMPAudioPalyloadType type;				/**< 音频净荷数据类型；内置可用PT_G711A/PT_G711U/PT_G726/PT_ADPCM，或注册返回的自定义句柄；不得传PT_AEC或未注册值 */
	int bufSize;							/**< 内部编码输出缓存个数，以帧为单位；必须大于0，建议范围[2, MAX_AUDIO_FRAME_NUM] */
	uint32_t *value;						/**< 协议属性指针；当前AENC实现仅保存该指针，不传给内置或自定义回调 */
} IMPAudioEncChnAttr;

/**
 * 定义编码器属性结构体.
 */
typedef struct {
	IMPAudioPalyloadType type;		/**< 编码协议类型；注册时当前实现不使用该字段，实际类型以返回的handle为准 */
	int maxFrmLen;					/**< 最大码流长度；当前注册/编码路径不使用该字段 */
	char name[16];					/**< 编码器名称；最多15字节字符串加结尾0，当前实现仅保存 */
	int (*openEncoder)(void *encoderAttr, void
			*encoder);				/**< 打开编码器回调函数；可为NULL，创建通道时同步调用且两个入参均为NULL */
	int (*encoderFrm)(void *encoder, IMPAudioFrame
			*data, unsigned char *outbuf,int *outLen);	/**< 编码一帧音频数据回调函数；必须有效，在IMP_AENC_SendFrame调用线程同步执行，encoder入参为NULL */
	int (*closeEncoder)(void *encoder);					/**< 关闭编码器回调函数；可为NULL，销毁通道时同步调用且入参为NULL */
} IMPAudioEncEncoder;

/**
 * 定义解码通道属性结构体.
 */
typedef struct {
	IMPAudioPalyloadType type;			/**< 音频解码协议类型；内置可用PT_G711A/PT_G711U/PT_G726/PT_ADPCM，或注册返回的自定义句柄；不得传PT_AEC或未注册值 */
	int bufSize;						/**< 内部解码输出缓存个数，以帧为单位；必须大于0，建议范围[2, MAX_AUDIO_FRAME_NUM] */
	IMPAudioDecMode mode;				/**< 解码方式；当前ADEC实现保存但不使用，PACK/STREAM无行为差异 */
	void *value;						/**< 具体协议属性指针；当前ADEC实现仅保存该指针，不传给内置或自定义回调 */
} IMPAudioDecChnAttr;

/**
 * 定义解码器属性结构体.
 */
typedef struct {
	IMPAudioPalyloadType type;		/**< 音频解码协议类型；注册时当前实现不使用该字段，实际类型以返回的handle为准 */
	char name[16];					/**< 音频解码器名字；最多15字节字符串加结尾0，当前实现仅保存 */
	int (*openDecoder)(void *decoderAttr, void
			*decoder);				/**< 打开解码器回调函数；可为NULL，创建通道时同步调用且两个入参均为NULL */
	int (*decodeFrm)(void *decoder, unsigned char
			*inbuf,int inLen, unsigned short *outbuf,int
			*outLen,int *chns);				/**< 解码一帧音频数据回调函数；必须有效，在IMP_ADEC_SendStream调用线程同步执行，decoder和chns入参为NULL */
	int (*getFrmInfo)(void *decoder, void *info);		/**< 获取解码帧信息回调函数；当前ADEC实现不调用 */
	int (*closeDecoder)(void *decoder);					/**< 关闭解码器回调函数；可为NULL，销毁通道时同步调用且入参为NULL */
} IMPAudioDecDecoder;

/**
 * 定义AGC增益结构体.
 */
typedef struct {
	int TargetLevelDbfs;	/**< 增益级别,取值为[0, 31], 这指目标音量级别,单位为dB,为负值.值越小,音量越大. */
	int CompressionGaindB;	/**< 设置最大的增益值,[0, 90],0代表无增益,值越大,增益越高. */
} IMPAudioAgcConfig;

/**
 * 定义噪声抑制级别.
 */
enum Level_ns {
	NS_LOW,			/**< 低等级级别噪声抑制 */
	NS_MODERATE,	/**< 中等级级别噪声抑制 */
	NS_HIGH,		/**< 高等级级别噪声抑制 */
	NS_VERYHIGH		/**< 最高等级级别噪声抑制 */
};

/**
 * 定义DRC/EQ结构体.
 */
typedef struct {
   int threshold_low;		/**< DRC低阈值 */
   int threshold_high;		/**< DRC高阈值，建议大于 threshold_low */
   float ratio;				/**< DRC压缩比，接口要求范围在 0~1 之间 */
   int eq_type;				/**< EQ插值类型：0 表示线性频率，1 表示 Mel-HTK 频率 */
   int freq_low;			/**< EQ生效频段起始频率，单位：Hz */
   int freq_high;			/**< EQ生效频段结束频率，单位：Hz，需大于 freq_low */
   int size;				/**< EqTable 中增益采样点个数，建议大于1 */
   float* EqTable;			/**< EQ增益表，单位dB；启用EQ时必须保持有效到EnableDrcAndEq返回 */
} IMPAudioDrcEqConfig;

/**
 * @fn int IMP_AI_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)

 * 设置音频输入设备属性.

 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] attr 音频设备属性指针，不能为NULL；必须逐字段初始化，不能依赖全0默认值.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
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

 * @remarks AI路径要求：soundmode为AUDIO_SOUND_MODE_STEREO时chnCnt必须为2，否则chnCnt必须为1。
 * @remarks Set接口会整体覆盖设备属性，不要求先Get再Set；若只修改部分字段，应由调用方自行保留旧值。
 * @remarks numPerFrm建议为10 ms整数倍；若其小于40 ms且按10 ms对齐，内部会按40 ms处理，但IMP_AI_GetPubAttr仍返回用户配置值。

 * @attention 典型AI初始化顺序为：@ref IMP_AI_SetPubAttr -> @ref IMP_AI_Enable ->
 * @ref IMP_AI_SetChnParam -> @ref IMP_AI_EnableChn -> @ref IMP_AI_PollingFrame /
 * @ref IMP_AI_GetFrame -> @ref IMP_AI_ReleaseFrame -> @ref IMP_AI_DisableChn ->
 * @ref IMP_AI_Disable 。
 * @attention 需要在 @ref IMP_AI_Enable 前调用；设备已使能后不要再修改设备公共属性。
 * @attention attr 不能为NULL；调用方必须保证 audioDevId 位于当前有效范围内。
 */
int IMP_AI_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * 获取音频输入设备属性.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[out] attr 音频设备属性指针，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 返回的 numPerFrm 为用户调用 @ref IMP_AI_SetPubAttr 时设置的值，
 * 不是内部可能扩展后的处理值。
 *
 * @attention attr 必须为有效的非NULL输出指针。
 */
int IMP_AI_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_Enable(int audioDevId)
 *
 * 启用音频输入设备.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会初始化采集设备，并启动内部采集线程。
 * @remarks 设备已经成功使能后再次调用，会直接返回成功而不会重复初始化。
 *
 * @attention 调用前应先执行 @ref IMP_AI_SetPubAttr 。
 * @attention 调用成功后再配置/启用AI通道；不要把“设备使能”和“通道可取帧”混为一谈。
 * @attention 接口仅支持16bit和24bit采样位宽。
 * @attention 调用方必须保证 audioDevId 位于当前有效范围内。
 */
int IMP_AI_Enable(int audioDevId);

/**
 * @fn int IMP_AI_Disable(int audioDevId)
 *
 * 禁用音频输入设备.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会停止采集线程，并释放该AI设备持有的设备侧资源。
 * @remarks 设备已经处于关闭状态时再次调用，会直接返回成功。
 *
 * @attention 与 @ref IMP_AI_Enable 配套使用。
 * @attention 关闭设备前应先停止调用方取帧线程，并确保所有通过 @ref IMP_AI_GetFrame 、
 * @ref IMP_AI_GetFrameAndRef 或 @ref IMP_AI_GetFrameAndRaw 取得的帧都已释放，再关闭通道和设备。
 * @attention 系统进入休眠前，如AI仍处于工作状态，应先关闭AI设备。
 * @attention 调用方必须保证 audioDevId 位于当前有效范围内。
 */
int IMP_AI_Disable(int audioDevId);

/**
 * @fn int IMP_AI_EnableChn(int audioDevId, int aiChn)
 *
 * 启用音频输入通道.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会根据设备帧大小和 usrFrmDepth 为通道分配帧缓存。
 * @remarks 若启用了用户粒度取帧，还会准备临时拼帧缓存，使
 * @ref IMP_AI_GetFrame 能按用户配置的帧粒度返回数据。
 *
 * @attention 必须先调用 @ref IMP_AI_Enable 使能AI设备；本接口返回值不能替代
 * 调用顺序检查，只有设备和通道均按顺序使能后通道才处于可用状态。
 * @attention 通道使能前应先完成通道参数配置；usrFrmDepth 必须位于
 * [2, frmNum] 范围内。
 * @attention 若后续需要获取原始数据，应在通道使能前先调用
 * @ref IMP_AI_EnableGetRaw ，以便相关缓存一并分配。
 * @attention 调用方必须保证 audioDevId 和 aiChn 均位于当前有效范围内。
 */
int IMP_AI_EnableChn(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_DisableChn(int audioDevId, int aiChn)
 *
 * 禁用音频输入通道.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放该通道的帧缓存、临时拼帧缓存，以及原始取帧辅助状态。
 *
 * @attention 与 @ref IMP_AI_EnableChn 配套使用。
 * @attention 关闭通道前应停止调用方取帧线程，并释放该通道所有未归还的AI帧；
 * 关闭过程中会等待内部引用释放，未配对释放可能导致停止流程阻塞或资源异常。
 * @attention 通道关闭后，之前从该通道取得的帧指针不应继续使用。
 * @attention 调用方必须保证 audioDevId 和 aiChn 均位于当前有效范围内。
 */
int IMP_AI_DisableChn(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_PollingFrame(int audioDevId, int aiChn, unsigned int timeout_ms)
 *
 * 等待AI帧就绪.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] timeout_ms 等待超时时间，单位：ms.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口只负责等待帧就绪，不会把帧从通道队列中取走；超时值为相对等待时间。
 * @remarks 该超时值也会被后续阻塞式取帧辅助接口复用。
 *
 * @attention 成功返回后，应继续调用 @ref IMP_AI_GetFrame 或其他取帧接口
 * 获取数据。
 */
int IMP_AI_PollingFrame(int audioDevId, int aiChn, unsigned int timeout_ms);

/**
 * @fn int IMP_AI_GetFrame(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPBlock block)
 *
 * 获取一帧处理后的音频数据.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] frm 音频帧结构体指针，不能为NULL.
 * @param[in] block 阻塞/非阻塞模式.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 在 BLOCK 模式下，接口会等待直到有帧可取；在非阻塞模式下，
 * 若当前无帧可用则返回失败。
 * @remarks 在用户粒度取帧模式下，SDK会按用户配置的 numPerFrm 重新拼帧；
 * 对24bit采集数据，返回的是打包后的3byte PCM格式。
 *
 * @attention 返回缓冲区由SDK持有，调用方不能释放，也不应在释放后继续保留。
 * @attention 每次成功取帧后，都应调用 @ref IMP_AI_ReleaseFrame 归还该帧。
 * @attention 同一AI通道上不应并发调用多个取帧接口；当前实现使用通道级暂存状态记录待释放节点。
 */
int IMP_AI_GetFrame(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPBlock block);

/**
 * @fn int IMP_AI_ReleaseFrame(int audioDevId, int aiChn, IMPAudioFrame *frm)
 *
 * 释放此前从AI获取的一帧数据.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] frm 音频帧结构体指针，必须是对应取帧接口成功返回的原始结构.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会把底层由SDK管理的帧缓存归还给通道，以便后续复用。
 *
 * @attention 对每一次成功的 @ref IMP_AI_GetFrame 、
 * @ref IMP_AI_GetFrameAndRaw 或 @ref IMP_AI_GetFrameAndRef 获取，都应调用且仅调用
 * 一次本接口。
 * @attention 调用后 frm->virAddr 指向的SDK缓冲立即失效，不能继续访问。
 */
int IMP_AI_ReleaseFrame(int audioDevId, int aiChn, IMPAudioFrame *frm);

/**
 * @fn int IMP_AI_SetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)

 * 设置音频输入通道参数.

 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] chnParam 音频通道参数，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
 * @code
 * int chnID = 0;
 * IMPAudioIChnParam chnParam;
 * chnParam.usrFrmDepth = 20;	// 有效范围为[2, frmNum].
 * ret = IMP_AI_SetChnParam(devID, chnID, &chnParam);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "set ai %d channel %d attr err: %d\n", devID, chnID, ret);
 *		return ret;
 * }
 * @endcode

 * @remarks AI路径要求设备已使能，usrFrmDepth取值范围为[2, frmNum]，aecChn仅支持左/右声道（0/1）。
 * @remarks Set接口会覆盖通道参数，不要求先Get再Set；但当前Get接口只返回 usrFrmDepth，不能用来完整保留旧参数。

 * @attention 需在AI设备已使能且在IMP_AI_EnableChn前调用.
 * @attention chnParam 不能为NULL。
 */
int IMP_AI_SetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam);

/**
 * @fn int IMP_AI_GetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)

 * 获取音频输入通道参数.

 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] chnParam 音频通道参数，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 接口仅回填 usrFrmDepth；aecChn 和 Rev 不会通过该接口返回。

 * @attention chnParam 必须为有效的非NULL输出指针。
 */
int IMP_AI_GetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam);

/**
 * @fn int IMP_AI_EnableAec(int AiDevId, int aiChn, int AoDevId, int aoChn)

 * 启用指定音频输入和音频输出的回声抵消功能.

 * @param[in] AiDevId 需要进行回声抵消的音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 需要进行回声抵消的音频输入通道号；当前仅支持0.
 * @param[in] AoDevId 需要进行回声抵消的音频输出设备号；建议传0.
 * @param[in] aoChn 需要进行回声抵消的音频输出通道号；建议传0.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 回音消除针对不同的设备，不同的封装，回音消除会有不同的效果.
 * @remarks 回音消除目前不支持自适应，所以针对不同设备有单独的回音消除参数,
 * @remarks 仅仅只是使能该功能效果不一定会好。
 * @remarks 回音消除的参数文件位于/etc/webrtc_profile.ini 配置文件中.
 * @remarks 配置文件格式为如下(以下列出主要需要调试的三个参数):
 * @remarks [Set_Far_Frame]
 * @remarks Frame_V=0.3
 * @remarks [Set_Near_Frame]
 * @remarks Frame_V=0.1
 * @remarks delay_ms=150

 * @remarks 其中第一个标签[Set_Far_Frame]中的内容代表远端参数,即扬声器端放音数据参数.
 * @remarks Frame_V 代表音频幅值比例,调节该参数可以调节放音数据的幅度(此幅度只用于回音消除).
 * @remarks 其中第一个标签[Set_Near_Frame]中的内容代表近端参数,即麦克风端录音数据参数.
 * @remarks Frame_V 代表音频幅值比例,调节该参数可以调节录音数据的幅度(此幅度只用于回音消除).
 * @remarks delay_ms 由于软件和硬件具有延时性,且扬声器与麦克风的安放有一定距离,扬声器放音数据会重新被麦克风采样,所以扬声器数据在麦克风数据中体现会存在一定延时.
 * @remarks 该时间代表放音数据在录音数据中的时间差.

 * @attention 实际上接口只会检查AiDevId和aiChn.但是应在两个通道同时使能后调用. \n
 * 在关闭音频输入通道的同时,回音消除功能同时关闭.如果再次使用需要再次打开.
 * @attention 仅支持16bit AI音频，AI帧长必须是10ms整数倍；同一AI通道上内置AEC与参考帧获取不能同时开启。
 */
int IMP_AI_EnableAec(int AiDevId, int aiChn, int AoDevId, int aoChn);

/**
 * @fn int IMP_AI_Set_WebrtcProfileIni_Path(char *path)
 *
 * 设置 webrtc_profile.ini 所在目录.
 *
 * @param[in] path 配置文件所在目录路径；可为NULL，为NULL时保留默认路径.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 文件名固定为 webrtc_profile.ini，调用者只需传入目录路径，SDK会自动
 * 补上文件名。
 * @remarks AEC以及基于配置文件启用的音频算法接口都会使用该配置文件路径。
 *
 * @attention 如果不使用默认配置文件位置，应在 @ref IMP_AI_EnableAec 、
 * @ref IMP_AI_EnableAlgo 或 @ref IMP_AO_EnableAlgo 之前调用本接口。
 * @attention 非NULL的 path 必须指向一个已存在的目录，且长度需能和文件名一起放入内部128字节缓冲。
 */
int IMP_AI_Set_WebrtcProfileIni_Path(char *path);


/**
 * @fn int IMP_AI_DisableAec(int aiDevId, int aiChn)
 *
 * 关闭指定AI通道的内置AEC功能.
 *
 * @param[in] aiDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放AEC处理句柄，以及为回声消除分配的播放参考缓存。
 *
 * @attention 与 @ref IMP_AI_EnableAec 配套使用。
 * @attention 关闭AEC时，AI设备与通道仍需保持使能状态。
 */
int IMP_AI_DisableAec(int aiDevId, int aiChn);

/**
 * @fn int IMP_AI_EnableNs(IMPAudioIOAttr *attr, int mode)

 * 启用指定音频输入的噪声抑制功能.

 * @param[in] attr 需要进行噪声抑制的音频属性，不能为NULL.
 * @param[in] mode 噪声抑制的级别0 ～ 3,参见 Level_ns；越界时当前实现钳位为3.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 噪声抑制的mode参数表示噪声抑制的级别,范围为[0 ~ 3],级别越高,噪声抑制的越干净.
 * @remarks 然而,噪声抑制的越干净同时也就会丢失更多的声音细节,需要在
 * @remarks 使用的时候进行权衡.
 * @remarks 当前实现固定操作AI设备1通道0的算法状态.

 * @attention 回声消除包含了噪声抑制功能,如果启用回声抵消,就不需要做噪声抑制.
 * @attention 仅支持16bit音频，帧长必须是10ms整数倍；支持采样率为8 kHz、16 kHz、32 kHz和48 kHz.
 * @attention attr 不能为NULL。
 */
int IMP_AI_EnableNs(IMPAudioIOAttr *attr, int mode);

/**
 * @fn int IMP_AI_DisableNs(void)
 *
 * 禁用AI噪声抑制功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放NS处理状态以及相关的浮点工作缓存。
 *
 * @attention 与 @ref IMP_AI_EnableNs 配套使用。
 */
int IMP_AI_DisableNs(void);


/**
 * @fn int IMP_AI_EnableHs(void)
 *
 * 启用AI啸叫抑制功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会在默认AI处理路径上打开啸叫抑制模块。
 * @remarks 当前实现固定使用AI设备1通道0的属性和算法状态.
 *
 * @attention 仅支持16bit AI音频。
 * @attention AI帧长必须是10 ms的整数倍。
 */
int IMP_AI_EnableHs(void);

/**
 * @fn int IMP_AI_DisableHs(void)
 *
 * 禁用AI啸叫抑制功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放啸叫抑制句柄，并清除其使能状态。
 *
 * @attention 与 @ref IMP_AI_EnableHs 配套使用。
 */
int IMP_AI_DisableHs(void);

/**
 * @fn int IMP_AI_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig)

 * 启用音频输入的自动增益功能.

 * @param[in] attr 需要进行自动增益的音频属性，不能为NULL.
 * @param[in] agcConfig 自动增益的参数配置,配置放大倍数.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 需要注意agcConfig的配置,AGC的放大倍数主要有该参数配置,具体增益见IMPAudioAgcConfig说明.
 * @remarks 需要注意的是,AGC可以将声音的增益放大,但是如果增益的参数不合适,就会导致破音等情况,请在具体使用时自行调整.
 * @remarks 当前实现固定操作AI设备1通道0的算法状态.

 * @attention 回声消除包含了 AGC 功能,如果启用回声抵消,就不需要做自动增益.
 * @attention 仅支持16bit音频，帧长必须是10ms整数倍；支持采样率为8 kHz、16 kHz、32 kHz和48 kHz.
 * @attention attr 不能为NULL。
 */
int IMP_AI_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_AI_DisableAgc(void)
 *
 * 禁用AI自动增益功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放AGC处理句柄，并清除AI侧AGC使能状态。
 *
 * @attention 与 @ref IMP_AI_EnableAgc 配套使用。
 */
int IMP_AI_DisableAgc(void);

/**
 * @fn int IMP_AO_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig)

 * 启用音频输出的自动增益功能.

 * @param[in] attr 需要进行自动增益的音频属性，不能为NULL.
 * @param[in] agcConfig 自动增益的参数配置,配置放大倍数.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 需要注意agcConfig的配置,AGC的放大倍数主要有该参数配置,具体增益见IMPAudioAgcConfig说明.
 * @remarks 需要注意的是,AGC可以将声音的增益放大,但是如果增益的参数不合适,就会导致破音等情况,请在具体使用时自行调整.
 * @remarks 当前实现固定操作AO设备0通道0的算法状态.

 * @attention 回声消除包含了 AGC 功能,如果启用回声抵消,就不需要做自动增益.
 * @attention 仅支持16bit音频，帧长必须是10ms整数倍；支持采样率为8 kHz、16 kHz、32 kHz和48 kHz.
 * @attention attr 不能为NULL。
 */
int IMP_AO_EnableAgc(IMPAudioIOAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_AO_DisableAgc(void)
 *
 * 禁用AO自动增益功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放AO侧AGC处理句柄，并清除AO侧AGC使能状态。
 *
 * @attention 与 @ref IMP_AO_EnableAgc 配套使用。
 */
int IMP_AO_DisableAgc(void);

/**
 * @fn int IMP_AI_EnableHpf(IMPAudioIOAttr *attr)
 *
 * 启用AI高通滤波功能.
 *
 * @param[in] attr 用于初始化滤波器的音频属性，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会使用此前通过 @ref IMP_AI_SetHpfCoFrequency 配置的截止频率来创建滤波器。
 * @remarks 当前实现固定操作AI设备1通道0的算法状态；截止频率允许范围为[0, samplerate]。
 *
 * @attention 仅支持16bit AI音频。
 * @attention AI帧长必须是10 ms的整数倍。
 * @attention attr 不能为NULL。
 */
int IMP_AI_EnableHpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_SetHpfCoFrequency(int cofrequency)
 *
 * 设置AI高通滤波器截止频率.
 *
 * @param[in] cofrequency 高通截止频率，单位：Hz.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该配置值会在启用HPF模块时被实际使用。
 * @remarks 该值保存到AI设备1通道0；有效范围在 @ref IMP_AI_EnableHpf 时检查。
 *
 * @attention 建议在调用 @ref IMP_AI_EnableHpf 之前先设置截止频率。
 */
int IMP_AI_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AI_DisableHpf(void)
 *
 * 禁用AI高通滤波功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会清除AI侧HPF使能状态，并丢弃相关处理入口。
 *
 * @attention 与 @ref IMP_AI_EnableHpf 配套使用。
 */
int IMP_AI_DisableHpf(void);

/**
 * @fn int IMP_AO_EnableHpf(IMPAudioIOAttr *attr)
 *
 * 启用AO高通滤波功能.
 *
 * @param[in] attr 用于初始化滤波器的音频属性，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会使用此前通过 @ref IMP_AO_SetHpfCoFrequency 配置的截止频率来创建滤波器。
 * @remarks 当前实现固定操作AO设备0通道0的算法状态；截止频率允许范围为[0, samplerate]。
 *
 * @attention 仅支持16bit AO音频。
 * @attention AO帧长必须是10 ms的整数倍。
 * @attention attr 不能为NULL。
 */
int IMP_AO_EnableHpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_SetHpfCoFrequency(int cofrequency)
 *
 * 设置AO高通滤波器截止频率.
 *
 * @param[in] cofrequency 高通截止频率，单位：Hz.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该配置值会在启用HPF模块时被实际使用。
 * @remarks 该值保存到AO设备0通道0；有效范围在 @ref IMP_AO_EnableHpf 时检查。
 *
 * @attention 建议在调用 @ref IMP_AO_EnableHpf 之前先设置截止频率。
 */
int IMP_AO_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AO_DisableHpf(void)
 *
 * 禁用AO高通滤波功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会清除AO侧HPF使能状态，并丢弃相关处理入口。
 *
 * @attention 与 @ref IMP_AO_EnableHpf 配套使用。
 */
int IMP_AO_DisableHpf(void);

/**
 * @fn int IMP_AO_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * 设置音频输出设备属性.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] attr 音频输出设备属性指针，不能为NULL；必须逐字段初始化，不能依赖全0默认值.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks AO路径仅支持 AUDIO_SOUND_MODE_MONO。
 * @remarks Set接口会整体覆盖设备属性，不要求先Get再Set；若只修改部分字段，应由调用方自行保留旧值。
 * @remarks 建议 numPerFrm 使用10 ms的整数倍；如果该值小于40 ms且本身按10 ms
 * 对齐，内部处理粒度会扩展为40 ms。
 *
 * @attention 调用 @ref IMP_AO_Enable 前应先执行本接口。
 * @attention attr 不能为NULL。
 */
int IMP_AO_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
 *
 * 获取音频输出设备属性.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[out] attr 音频输出设备属性指针，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 返回的 numPerFrm 为用户调用 @ref IMP_AO_SetPubAttr 时设置的值，
 * 不是内部可能扩展后的处理值。
 *
 * @attention attr 必须为有效的输出指针；当前实现会直接写入该指针。
 */
int IMP_AO_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AO_Enable(int audioDevId)
 *
 * 启用音频输出设备.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会初始化播放设备。
 * @remarks 设备已经成功使能后再次调用，会直接返回成功而不会重复初始化。
 *
 * @attention 调用前应先执行 @ref IMP_AO_SetPubAttr 。
 */
int IMP_AO_Enable(int audioDevId);

/**
 * @fn int IMP_AO_Disable(int audioDevId)
 *
 * 禁用音频输出设备.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会反初始化播放设备；当没有其他采集路径继续使用共享音频算法库时，
 * 也可能一并释放相关共享资源。
 * @remarks 设备已经处于关闭状态时再次调用，会直接返回成功。
 *
 * @attention 与 @ref IMP_AO_Enable 配套使用。调用前应先停止发送线程并禁用所有AO通道；
 * 否则通道级缓存和播放状态的释放顺序会变得不明确。
 */
int IMP_AO_Disable(int audioDevId);

/**
 * @fn int IMP_AO_EnableChn(int audioDevId, int aoChn)
 *
 * 启用音频输出通道.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会分配用于拼装一个设备输出周期的临时播放缓存。
 * @remarks 对24bit播放，还会额外分配一个扩展缓存，用于把3byte打包样本转换为内部处理布局。
 *
 * @attention 必须先调用 @ref IMP_AO_Enable 使能AO设备；本接口返回值不能替代
 * 调用顺序检查。典型顺序为
 * IMP_AO_SetPubAttr -> IMP_AO_Enable -> IMP_AO_EnableChn -> IMP_AO_SendFrame。
 */
int IMP_AO_EnableChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_DisableChn(int audioDevId, int aoChn)
 *
 * 禁用音频输出通道.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会停止该通道，并释放临时播放缓存和通道级处理辅助资源。
 *
 * @attention 与 @ref IMP_AO_EnableChn 配套使用。调用前应先停止向该通道发送新帧；
 * 如需丢弃尚未播放的数据，可先调用 @ref IMP_AO_ClearChnBuf。
 */
int IMP_AO_DisableChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_SendFrame(int audioDevId, int aoChn, IMPAudioFrame *data, IMPBlock block)
 *
 * 向AO发送一帧音频数据.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in,out] data 音频帧结构体指针，不能为NULL；virAddr 必须指向至少 len 字节的PCM数据.
 * @param[in] block 阻塞/非阻塞模式.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 小于一个设备周期的输入帧会先在内部累积，直到拼成一个完整播放周期后再入队。
 * @remarks 对24bit播放输入，调用方应提供打包后的3byte PCM数据；SDK会在入队前将其扩展成内部4byte处理布局。
 * @remarks 输入数据在本次调用期间被拷贝；函数返回后调用者可以复用或释放输入缓冲。
 *
 * @attention 调用前必须先使能AO设备和对应通道。
 * @attention 在阻塞模式下，接口每次等待空闲AO缓存最多约5秒；超时后可能返回失败。
 * @attention 当前24bit分支会改写 data->virAddr 和 data->len，调用者若需保留原值应传入结构体副本。
 */
int IMP_AO_SendFrame(int audioDevId, int aoChn, IMPAudioFrame *data, IMPBlock block);

/**
 * @fn int IMP_AO_PauseChn(int audioDevId, int aoChn)
 *
 * 暂停音频输出通道.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会向AO工作线程发出暂停请求，并等待其确认暂停完成。
 *
 * @attention 等待时间有限；接口最多轮询约3秒用于等待暂停生效。
 */
int IMP_AO_PauseChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_ResumeChn(int audioDevId, int aoChn)
 *
 * 恢复音频输出通道.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会清除AO暂停状态，使已排队的播放继续执行。
 *
 * @attention 用于恢复此前通过 @ref IMP_AO_PauseChn 暂停的通道。
 */
int IMP_AO_ResumeChn(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_ClearChnBuf(int audioDevId, int aoChn)
 *
 * 清除AO通道中的缓存音频数据.
 *
 * @param[in] audioDevId 音频设备号.
 * @param[in] aoChn 音频输出通道号.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会同时清空SDK软件队列和底层设备缓存。
 * @remarks 通道状态计数也会被重置为“全部空闲缓冲”的状态。
 *
 * @attention 调用后，通道中尚未播放的数据会被丢弃。
 */
int IMP_AO_ClearChnBuf(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_QueryChnStat(int audioDevId, int aoChn, IMPAudioOChnState *status)
 *
 * 查询AO通道缓存状态.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[out] status 缓存状态结构体指针，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 返回的是当前通道缓存状态计数的一个快照拷贝。
 *
 * @attention status 必须为有效的输出指针；当前实现会直接写入该指针。
 */
int IMP_AO_QueryChnStat(int audioDevId, int aoChn, IMPAudioOChnState *status);

/**
 * @fn int IMP_AENC_CreateChn(int AeChn, IMPAudioEncChnAttr *attr)

 * 创建音频编码通道.

 * @param[in] AeChn 通道号；当前可用范围为[0, 4]。
 * @param[in] attr 音频编码通道属性指针，不能为NULL。

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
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

 * @remarks 当前实现只拷贝 attr->type、attr->bufSize 和 attr->value。
 * @remarks attr->bufSize 用作内部缓存节点个数，应设置为正数；建议按
 * [2, MAX_AUDIO_FRAME_NUM] 配置。
 *
 * @attention 目前SDK内置支持PT_G711A、PT_G711U、PT_G726和PT_ADPCM编码. \n
 * 使用自定义编码器前，需要先调用 @ref IMP_AENC_RegisterEncoder 注册编码器。
 * @attention AENC通道有效范围为 0 <= AeChn < 5，所有AENC接口都必须遵守。
 * @attention attr->type 只能传内置已注册类型或
 * @ref IMP_AENC_RegisterEncoder 成功返回的句柄。
 */
 int IMP_AENC_CreateChn(int AeChn, IMPAudioEncChnAttr *attr);

/**
 * @fn int IMP_AENC_DestroyChn(int AeChn)
 *
 * 销毁音频编码通道.
 *
 * @param[in] AeChn 通道号；当前可用范围为[0, 4]。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会关闭编码器回调实例、关闭通道、释放编码输出缓存队列，并销毁通道互斥锁。
 *
 * @attention 与 @ref IMP_AENC_CreateChn 配套使用。
 */
int IMP_AENC_DestroyChn(int AeChn);

/**
 * @fn int IMP_AENC_SendFrame(int aeChn, IMPAudioFrame *frm)
 *
 * 向音频编码通道送入一帧PCM数据.
 *
 * @param[in] aeChn 通道号；当前可用范围为[0, 4]。
 * @param[in] frm 音频帧结构体指针，不能为NULL；frm->virAddr 必须指向
 * 长度至少为 frm->len 字节的PCM数据。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会一直等待空闲编码输出缓冲可用，没有超时参数；然后把该帧编码到对应缓冲中，并将结果排入可取流队列。
 * @remarks 输入帧数据只在本次调用期间读取，函数返回后调用者可以复用或释放 frm 及其数据缓冲。
 *
 * @attention 调用前，编码通道必须已经创建并处于使能状态。
 */
int IMP_AENC_SendFrame(int aeChn, IMPAudioFrame *frm);

/**
 * @fn int IMP_AENC_PollingStream(int AeChn, unsigned int timeout_ms)
 *
 * 等待编码音频流就绪.
 *
 * @param[in] AeChn 音频编码通道号；当前可用范围为[0, 4]。
 * @param[in] timeout_ms 等待超时时间，单位：ms；内部以20 ms步进检查，
 * 0表示只检查一次，若当前没有数据则返回超时失败。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口每20 ms检查一次是否已有可取的编码输出，直到数据到达或等待超时。
 * @remarks 成功返回只表示已有数据可取，不会消费该数据节点。
 *
 * @attention 成功返回后，应继续调用 @ref IMP_AENC_GetStream 获取码流。
 */
int IMP_AENC_PollingStream(int AeChn, unsigned int timeout_ms);

/**
 * @fn int IMP_AENC_GetStream(int aeChn, IMPAudioStream *stream ,IMPBlock block)
 *
 * 获取一帧编码后的音频码流.
 *
 * @param[in] aeChn 通道号；当前可用范围为[0, 4]。
 * @param[out] stream 编码码流描述结构体，不能为NULL。
 * @param[in] block 阻塞/非阻塞模式.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 在 BLOCK 模式下，接口会一直等待到有编码输出可取；成功时会填充码流指针、长度以及取流时间戳。
 * @remarks 在 NOBLOCK 模式下，当前实现无数据时也返回0，但不会填充有效的
 * stream 内容；非阻塞流程应先调用 @ref IMP_AENC_PollingStream 并确认成功。
 * @remarks stream->stream 指向SDK内部编码缓冲区，Release前有效；如需长期保存，请自行拷贝。
 *
 * @attention 只有 stream->stream 被本接口填成有效SDK缓冲地址时，才可以调用
 * @ref IMP_AENC_ReleaseStream；NOBLOCK无数据返回0时不得Release未填充的stream。
 */
int IMP_AENC_GetStream(int aeChn, IMPAudioStream *stream ,IMPBlock block);

/**
 * @fn int IMP_AENC_ReleaseStream(int aeChn,IMPAudioStream *stream)
 *
 * 释放从音频编码通道获取的一帧码流.
 *
 * @param[in] aeChn 通道号；当前可用范围为[0, 4]。
 * @param[in] stream 编码码流描述结构体，不能为NULL，且必须来自最近一次
 * 成功的 @ref IMP_AENC_GetStream。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会根据 stream->stream 反推出SDK内部缓冲节点，并归还到编码通道的空闲队列中。
 *
 * @attention 对每一次成功的 @ref IMP_AENC_GetStream 获取，都应调用且仅调用一次本接口。
 * 不得修改、替换或拷贝 stream->stream 后再用于释放；释放后不得继续访问该指针。
 */
int IMP_AENC_ReleaseStream(int aeChn,IMPAudioStream *stream);

/**
 * @fn int IMP_AENC_RegisterEncoder(int *handle, IMPAudioEncEncoder *encoder)

 * 注册编码器.

 * @param[out] handle 返回 SDK 分配的编码器类型句柄，不能为NULL.
 * @param[in] encoder 编码器属性结构体，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
 * @code
 * int handle_g711a = 0;
 * IMPAudioEncEncoder my_encoder;
 * my_encoder.maxFrmLen = 1024;
 * snprintf(my_encoder.name, sizeof(my_encoder.name), "%s", "MY_G711A");
 * my_encoder.openEncoder = NULL; // 编码器回调函数
 * my_encoder.encoderFrm = MY_G711A_Encode_Frm; // 编码器回调函数
 * my_encoder.closeEncoder = NULL; // 编码器回调函数

 * ret = IMP_AENC_RegisterEncoder(&handle_g711a, &my_encoder);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "IMP_AENC_RegisterEncoder failed\n");
 *		return ret;
 * }

 * // 使用编码器
 * int AeChn = 0;
 * IMPAudioEncChnAttr attr;
 * attr.type = handle_g711a; // 编码器type等于注册成功返回的handle_g711a的值即可.
 * attr.bufSize = 20;
 * ret = IMP_AENC_CreateChn(AeChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "imp audio encode create channel failed\n");
 *		return ret;
 * }
 * @endcode

 * @remarks 当前实现最多额外注册5个自定义编码器，并把 encoder 结构体内容拷贝到SDK内部表。
 *
 * @attention 注册之后，调用者可以释放或复用 encoder 结构体本身，但其中的回调函数代码必须在注销前保持有效。
 * 创建 AENC 通道时，应将返回句柄填写到 IMPAudioEncChnAttr::type。
 * @attention 返回的自定义句柄范围为 [PT_MAX, PT_MAX + 5)；encoder->encoderFrm
 * 必须有效，否则创建通道后发送帧不会产生有效编码数据。
 */
 int IMP_AENC_RegisterEncoder(int *handle, IMPAudioEncEncoder *encoder);

/**
 * @fn int IMP_AENC_UnRegisterEncoder(int *handle)

 * 注销自定义编码器.

 * @param[in] handle 由 @ref IMP_AENC_RegisterEncoder 返回的注册句柄，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 注销后，该句柄不能再作为新建 AENC 通道的编码器类型使用.

 * @attention 调用前应先销毁所有正在使用该自定义编码器的 AENC 通道.
 * @attention 调用方必须只传 @ref IMP_AENC_RegisterEncoder 成功返回的原始句柄。
 */
 int IMP_AENC_UnRegisterEncoder(int *handle);

/**
 * @fn int IMP_ADEC_CreateChn(int AdChn, IMPAudioDecChnAttr *attr)

 * 创建音频解码通道.

 * @param[in] AdChn 通道号；当前可用范围为[0, 4]。
 * @param[in] attr 通道属性指针，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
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

 * @remarks 当前实现只拷贝 attr->type、attr->bufSize 和 attr->value；
 * attr->mode 当前不参与解码行为。
 * @remarks attr->bufSize 用作内部缓存节点个数，应设置为正数；建议按
 * [2, MAX_AUDIO_FRAME_NUM] 配置。
 *
 * @attention attr->type 必须是 SDK 内置解码器类型，或者是通过
 * @ref IMP_ADEC_RegisterDecoder 注册成功的自定义解码器类型。通道销毁前
 * 不能重复创建同一通道号.
 * @attention ADEC通道有效范围为 0 <= AdChn < 5，所有ADEC接口都必须遵守。
 * @attention attr->type 只能传内置已注册类型或
 * @ref IMP_ADEC_RegisterDecoder 成功返回的句柄。
 */
 int IMP_ADEC_CreateChn(int AdChn, IMPAudioDecChnAttr *attr);

/**
 * @fn int IMP_ADEC_DestroyChn(int AdChn)

 * 销毁音频解码通道.

 * @param[in] AdChn 通道号；当前可用范围为[0, 4]。

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口会释放通道的软件解码队列及相关资源.

 * @attention 销毁前应先释放所有通过 @ref IMP_ADEC_GetStream 获取到的解码
 * 缓冲区.
 */
 int IMP_ADEC_DestroyChn(int AdChn);

/**
 * @fn int IMP_ADEC_SendStream(int AdChn, IMPAudioStream *stream, IMPBlock block)

 * 发送音频码流到音频解码通道.

 * @param[in] AdChn 通道号；当前可用范围为[0, 4]。
 * @param[in] stream 音频码流，不能为NULL；stream->stream 必须指向长度
 * 至少为 stream->len 字节的编码数据。
 * @param[in] block 阻塞/非阻塞标识；当前实现忽略该参数.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
 * @code
 * while(1) {
 *		// 获取需要解码的数据
 *		ret = fread(buf_g711, 1, IMP_AUDIO_BUF_SIZE/2, file_g711);
 *		if(ret < IMP_AUDIO_BUF_SIZE/2)
 *			break;

 *		// 发送解码数据
 *		IMPAudioStream stream_in;
 *		stream_in.stream = (uint8_t *)buf_g711;
 *		stream_in.len = ret;
 *		ret = IMP_ADEC_SendStream(adChn, &stream_in, BLOCK);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio encode send frame failed\n");
 *			return ret;
 *		}

 *		// 获取解码后的数据
 *		IMPAudioStream stream_out;
 *		ret = IMP_ADEC_GetStream(adChn, &stream_out, BLOCK);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio decoder get stream failed\n");
 *			return ret;
 *		}

 *		// 使用解码后的数据
 *		fwrite(stream_out.stream, 1, stream_out.len, file_pcm);

 *		// 释放解码后的数据
 *		ret = IMP_ADEC_ReleaseStream(adChn, &stream_out);
 *		if(ret != 0) {
 *			IMP_LOG_ERR(TAG, "imp audio decoder release stream failed\n");
 *			return ret;
 *		}
 * }
 * @endcode

 * @remarks 当前实现始终等待内部空闲解码输出缓冲可用，没有超时参数；输入码流只在本次调用期间读取，函数返回后调用者可以复用或释放输入缓冲。
 *
 * @attention 解码后的 PCM 数据会先进入通道内部队列。请及时调用
 * @ref IMP_ADEC_GetStream 和 @ref IMP_ADEC_ReleaseStream 取走并释放数据，
 * 否则该接口可能等待队列腾出空间后才返回.
 */
 int IMP_ADEC_SendStream(int AdChn, IMPAudioStream *stream, IMPBlock block);

/**
 * @fn int IMP_ADEC_PollingStream(int AdChn, unsigned int timeout_ms)

 * 轮询解码音频流缓存.

 * @param[in] AdChn 音频解码输入通道号；当前可用范围为[0, 4]。
 * @param[in] timeout_ms 轮询超时时间，单位：ms；内部以20 ms步进检查，
 * 0表示只检查一次，若当前没有数据则返回超时失败。

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 需要以超时方式等待解码 PCM 就绪时，可先调用该接口。
 * @remarks 成功返回只表示已有数据可取，不会消费该数据节点。

 * @attention 在非阻塞流程中，建议先调用该接口，再调用
 * @ref IMP_ADEC_GetStream 取数据.
 */
int IMP_ADEC_PollingStream(int AdChn, unsigned int timeout_ms);

/**
 * @fn int IMP_ADEC_GetStream(int adChn, IMPAudioStream *stream ,IMPBlock block)

 * 获取解码后码流.

 * @param[in] adChn 通道号；当前可用范围为[0, 4]。
 * @param[out] stream 获取解码码流，不能为NULL.
 * @param[in] block 阻塞/非阻塞标识.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks stream->stream 指向 SDK 持有的解码 PCM 缓冲区，如需在
 * @ref IMP_ADEC_ReleaseStream 之后继续使用，请自行拷贝.
 * @remarks 返回内容包含解码后的 PCM 数据指针和长度.
 * @remarks 在 NOBLOCK 模式下，当前实现无数据时也返回0，但不会填充有效的
 * stream 内容；非阻塞流程应先调用 @ref IMP_ADEC_PollingStream 并确认成功。

 * @attention 只有 stream->stream 被本接口填成有效SDK缓冲地址时，才可以调用
 * @ref IMP_ADEC_ReleaseStream；NOBLOCK无数据返回0时不得Release未填充的stream。
 */
int IMP_ADEC_GetStream(int adChn, IMPAudioStream *stream ,IMPBlock block);

/**
 * @fn int IMP_ADEC_ReleaseStream(int adChn,IMPAudioStream *stream)
 * 释放从音频解码通道获取的码流.

 * @param[in] adChn 通道号；当前可用范围为[0, 4]。
 * @param[in] stream 音频码流指针，不能为NULL，且必须来自最近一次成功的
 * @ref IMP_ADEC_GetStream。

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口根据 stream->stream 反推出SDK内部缓冲节点，并将解码缓冲区归还到通道队列中供后续复用.

 * @attention 不得修改、替换或拷贝 stream->stream 后再用于释放；释放后不得继续访问该指针.
 */
int IMP_ADEC_ReleaseStream(int adChn,IMPAudioStream *stream);

/**
 * @fn int IMP_ADEC_ClearChnBuf(int AdChn)

 * 清除音频解码通道中当前的音频数据缓存.

 * @param[in] AdChn 通道号；当前可用范围为[0, 4]。

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口仅清空当前通道软件队列中的已解码 PCM 数据.

 * @attention 调用前应先释放所有通过 @ref IMP_ADEC_GetStream 获取且尚未
 * 归还的缓冲区.
 */
 int IMP_ADEC_ClearChnBuf(int AdChn);

/**
 * @fn int IMP_ADEC_RegisterDecoder(int *handle, IMPAudioDecDecoder *decoder)

 * 注册自定义解码器.

 * @param[out] handle 返回 SDK 分配的解码器类型句柄，不能为NULL.
 * @param[in] decoder 解码器回调描述结构体，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 示例代码
 * @code
 * int handle_g711a = 0;
 * IMPAudioDecDecoder my_decoder;
 * snprintf(my_decoder.name, sizeof(my_decoder.name), "%s", "MY_G711A");
 * my_decoder.openDecoder = NULL; // 解码器回调函数
 * my_decoder.decodeFrm = MY_G711A_Decode_Frm; // 解码器回调函数
 * my_decoder.getFrmInfo = NULL; // 解码器回调函数
 * my_decoder.closeDecoder = NULL; // 解码器回调函数

 * // 注册解码器
 * ret = IMP_ADEC_RegisterDecoder(&handle_g711a, &my_decoder);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "IMP_ADEC_RegisterDecoder failed\n");
 *		return ret;
 * }

 * // 使用解码器
 * int adChn = 0;
 * IMPAudioDecChnAttr attr;
 * attr.type = handle_g711a; // 解码type等于解码器注册返回的handle_g711a.
 * attr.bufSize = 20;
 * attr.mode = ADEC_MODE_PACK;
 * // 创建解码通道
 * ret = IMP_ADEC_CreateChn(adChn, &attr);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "imp audio decoder create channel failed\n");
 *		return ret;
 * }
 * @endcode

 * @remarks 当前实现最多额外注册5个自定义解码器，并把 decoder 结构体内容拷贝到SDK内部表。
 *
 * @attention 注册之后，调用者可以释放或复用 decoder 结构体本身，但其中的回调函数代码必须在注销前保持有效。
 * 创建 ADEC 通道时，应将返回句柄填写到
 * IMPAudioDecChnAttr::type。注销前应先销毁所有使用该解码器的通道.
 * @attention 返回的自定义句柄范围为 [PT_MAX, PT_MAX + 5)；decoder->decodeFrm
 * 必须有效，否则创建通道后送流不会产生有效PCM数据。
 */
 int IMP_ADEC_RegisterDecoder(int *handle, IMPAudioDecDecoder *decoder);

/**
 * @fn int IMP_ADEC_UnRegisterDecoder(int *handle)

 * 注销自定义解码器.

 * @param[in] handle 由 @ref IMP_ADEC_RegisterDecoder 返回的注册句柄，不能为NULL.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 注销后，该句柄不能再作为新建 ADEC 通道的解码器类型使用.

 * @attention 调用前应先销毁所有正在使用该自定义解码器的 ADEC 通道.
 * @attention 调用方必须只传 @ref IMP_ADEC_RegisterDecoder 成功返回的原始句柄。
 */
 int IMP_ADEC_UnRegisterDecoder(int *handle);

/**
 * ACODEC配置.
 */
/**
 * @fn int IMP_AI_SetVol(int audioDevId, int aiChn, int aiVol)

 * 设置音频输入音量.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] aiVol 音频输入音量大小.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 音量的取值范围为[-30 ~ 120]. -30代表静音,120表示将声音放大30dB,步长0.5dB.
 * @remarks 其中60是音量设置的一个临界点，在这个值上软件不对音量做增加或减小，当音量值小于60时，每下降1，音量减小0.5dB；当音量值大于60时，上增加1，音量增加0.5dB。

 * 示例代码
 * @code
 * int volume = 60;
 * ret = IMP_AI_SetVol(devID, chnID, volume);
 * if(ret != 0) {
 *		IMP_LOG_ERR(TAG, "Audio Record set volume failed\n");
 *		return ret;
 * }
 * @endcode
 * @attention 如果输入的aiVol超过了[-30 ~ 120]的范围,小于-30的将会取-30,大于120的取120.
 */
 int IMP_AI_SetVol(int audioDevId, int aiChn, int aiVol);

/**
 * @fn int IMP_AI_GetVol(int audioDevId, int aiChn, int *vol)

 * 获取音频输入音量.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] vol 返回当前配置的逻辑音量值.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回的是通过 @ref IMP_AI_SetVol 配置的逻辑音量值，
 * 临时静音状态不会修改该保存值.

 * @attention vol 必须是有效的输出指针.
 */
 int IMP_AI_GetVol(int audioDevId, int aiChn, int *vol);

/**
 * @fn int IMP_AI_SetVolMute(int audioDevId, int aiChn, int mute)

 * 设置音频输入静音.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] mute 音频输入静音标志，0 为取消静音，1 为开启静音.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 调用后立即生效。取消静音时，会恢复
 * @ref IMP_AI_SetVol 设置的音量.

 * @attention mute 仅支持 0 或 1.
 */
 int IMP_AI_SetVolMute(int audioDevId, int aiChn, int mute);

/**
 * @fn int IMP_AO_SetVol(int audioDevId, int aoChn, int aoVol)

 * 设置音频输出通道音量.

 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] aoVol 音频输出音量.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 音量的取值范围为[-30 ~ 120]. -30代表静音,120表示将声音放大30dB,步长0.5dB.
 * @remarks 其中60是音量设置的一个临界点，在这个值上软件不对音量做增加或减小，当音量值小于60时，每下降1，音量减小0.5dB；当音量值大于60时，上增加1，音量增加0.5dB。

 * @attention 如果输入的aoVol超过了[-30 ~ 120]的范围,小于-30的将会取-30,大于120的取120.
 */
 int IMP_AO_SetVol(int audioDevId, int aoChn, int aoVol);

/**
 * @fn int IMP_AO_GetVol(int audioDevId, int aoChn, int *vol)

 * 获取音频输出通道音量.

 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[out] vol 返回当前配置的逻辑音量值.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回的是通过 @ref IMP_AO_SetVol 配置的逻辑音量值，
 * 临时静音状态不会修改该保存值.

 * @attention AO 设备和通道必须已使能，且 vol 必须是有效的输出指针.
 */
 int IMP_AO_GetVol(int audioDevId, int aoChn, int *vol);

/**
 * @fn int IMP_AO_SetVolMute(int audioDevId, int aoChn, int mute)

 * 设置音频输出静音.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] mute 音频输出静音标志，0 为取消静音，1 为开启静音.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 调用后立即生效。取消静音时，会恢复
 * @ref IMP_AO_SetVol 设置的音量.

 * @attention AO 设备和通道必须已使能，且 mute 仅支持 0 或 1.
 */
 int IMP_AO_SetVolMute(int audioDevId, int aoChn, int mute);

/**
 * @fn int IMP_AI_SetGain(int audioDevId, int aiChn, int aiGain)

 * 设置音频输入模拟增益.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] aiGain 音频通道输入增益.

 * 范围[0 ~ 31],对应[-18dB ~ 28.5dB],步长1.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks SDK 会保存钳位后的值，作为当前 AI 模拟增益设置.

 * @attention 小于 0 的输入会被钳位到 0，大于 31 的输入会被钳位到
 * 31.

 */
 int IMP_AI_SetGain(int audioDevId, int aiChn, int aiGain);

/**
 * @fn int IMP_AI_GetGain(int audioDevId, int aiChn, int *aiGain)

 * 获取音频输入模拟增益值.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] aiGain 返回当前 AI 模拟增益值.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回最近一次被 @ref IMP_AI_SetGain 接受的增益值.

 * @attention aiGain 必须是有效的输出指针；当前实现会直接写入该指针。
 */
 int IMP_AI_GetGain(int audioDevId, int aiChn, int *aiGain);

/**
 * @fn int IMP_AI_SetDigitalGain(int audioDevId, int aiChn, int dgain)

 * 设置音频输入数字增益.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] dgain 音频通道输入数字增益.

 * 范围[0 ~ 255],对应[-97dB ~ 30dB],步长0.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks SDK 会保存钳位后的值，作为当前 AI 数字增益设置.

 * @attention 小于 0 的输入会被钳位到 0，大于 255 的输入会被钳位到
 * 255.

 */
 int IMP_AI_SetDigitalGain(int audioDevId, int aiChn, int dgain);

/**
 * @fn IMP_AI_GetDigitalGain(int audioDevId, int aiChn,int *dgain)

 * 获取音频输入数字增益.

 * @param[in] audioDevId 音频输入设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] dgain 返回当前 AI 数字增益值.

 * 范围[0 ~ 255],对应[-97dB ~ 30dB],步长0.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回最近一次被 @ref IMP_AI_SetDigitalGain 接受的数字
 * 增益值.

 * @attention dgain 必须是有效的输出指针；当前实现会直接写入该指针。

 */
 int IMP_AI_GetDigitalGain(int audioDevId, int aiChn,int *dgain);


/**
 * @fn int IMP_AO_SetGain(int audioDevId, int aoChn, int aoGain)

 * 设置音频输出增益.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] aoGain 音频输出模拟增益，范围 [0, 31]，对应 [-39dB, 6dB]，
 * 步长 1.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks SDK 会保存钳位后的值，作为当前 AO 模拟增益设置.

 * @attention AO 设备和通道必须已使能。小于 0 的输入会被钳位到 0，
 * 大于 31 的输入会被钳位到 31.

 */
 int IMP_AO_SetGain(int audioDevId, int aoChn, int aoGain);

/**
 * @fn int IMP_AO_GetGain(int audioDevId, int aoChn, int *aoGain)

 * 获取音频输出增益.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[out] aoGain 音频输出增益.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回最近一次被 @ref IMP_AO_SetGain 接受的增益值.

 * @attention AO 设备和通道必须已使能，且 aoGain 必须是有效的输出指针；当前实现会直接写入该指针.
 */
 int IMP_AO_GetGain(int audioDevId, int aoChn, int *aoGain);

/**
 * @fn int IMP_AO_SetDigitalGain(int audioDevId, int aoChn, int dgain)

 * 设置音频输出数字增益.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] dgain 音频输出增益,范围[0 ~ 0xFF],对应[-120dB ~ 7dB],步长0.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks SDK 会保存钳位后的值，作为当前 AO 数字增益设置.

 * @attention AO 设备和通道必须已使能。小于 0 的输入会被钳位到 0，
 * 大于 255 的输入会被钳位到 255.

 */
 int IMP_AO_SetDigitalGain(int audioDevId, int aoChn, int dgain);

/**
 * @fn int IMP_AO_GetDigitalGain(int audioDevId, int aoChn, int *dgain)

 * 获取音频输出数字增益.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[out] dgain 音频输出增益,范围[0 ~ 0xFF],对应[-120dB ~ 7dB],步长0.5dB.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 该接口返回最近一次被 @ref IMP_AO_SetDigitalGain 接受的数字
 * 增益值.

 * @attention AO 设备和通道必须已使能，且 dgain 必须是有效的输出指针；当前实现会直接写入该指针.

 */
 int IMP_AO_GetDigitalGain(int audioDevId, int aoChn, int *dgain);

/**
 * @fn int IMP_AO_Soft_Mute(int audioDevId, int aoChn)

 * 输出软静音控制.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 调用后会异步执行从当前播放音量渐变到静音的淡出过程.

 * @attention AO 设备和通道必须已使能。静音渐变期间仍可能短暂继续输出音频.
 */
 int IMP_AO_Soft_Mute(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_Soft_UNMute(int audioDevId, int aoChn)

 * 输出软撤销静音控制.

 * @param[in] audioDevId 音频输出设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 调用后会异步执行从静音到已配置播放音量的淡入过程.

 * @attention AO 设备和通道必须已使能。恢复音量是渐进过程，不会立即到达目标音量.
 */
 int IMP_AO_Soft_UNMute(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_GetFrameAndRef(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *ref, IMPBlock block)
 *
 * 同时获取一帧AI数据和对应的播放参考帧.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] frm 处理后的采集帧，不能为NULL.
 * @param[out] ref 播放参考帧，不能为NULL.
 * @param[in] block 阻塞/非阻塞模式.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口返回的采集帧与参考帧时间戳会对齐。
 * @remarks 在用户粒度取帧模式下，两路输出都会按照用户配置的帧长度重新拼接后返回。
 *
 * @attention 使用前应先调用 @ref IMP_AI_EnableAecRefFrame 。
 * @attention 使用结束后，应通过 @ref IMP_AI_ReleaseFrame 释放对应采集帧；ref->virAddr 与该采集帧生命周期绑定。
 */
int IMP_AI_GetFrameAndRef(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *ref, IMPBlock block);

/**
 * @fn int IMP_AI_EnableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
 *
 * 使能AI参考帧获取能力.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] audioAoDevId 音频输出设备号；建议传0.
 * @param[in] aoChn 音频输出通道号；建议传0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会准备 @ref IMP_AI_GetFrameAndRef 所需的播放参考路径。
 *
 * @attention 调用前必须先使能AI设备和对应通道。
 * @attention 同一AI通道上，内置AEC与外部参考帧获取不能同时开启。
 */
int IMP_AI_EnableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_AI_DisableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
 *
 * 关闭AI参考帧获取能力.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] audioAoDevId 音频输出设备号；建议传0.
 * @param[in] aoChn 音频输出通道号；建议传0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会关闭参考路径，并释放为该AI通道分配的参考帧缓存。
 *
 * @attention 与 @ref IMP_AI_EnableAecRefFrame 配套使用。
 */
int IMP_AI_DisableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_AO_CacheSwitch(int audioDevId, int aoChn, int cache_en)
 *
 * 切换AO软件缓存行为.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] cache_en 缓存开关值；建议仅传0或1.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会把该开关值记录到通道状态中，供后续播放路径决定是否使用缓存机制。
 *
 * @attention 该接口只影响后续播放行为，不会清空已经入队的数据。
 */
int IMP_AO_CacheSwitch(int audioDevId, int aoChn, int cache_en);

/**
 * @fn int IMP_AO_FlushChnBuf(int audioDevId, int aoChn)
 *
 * 刷新并播完AO通道中的剩余音频.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会在需要时用静音补齐当前未满的设备周期并送入队列，等待队列排空后，再请求底层设备执行刷新。
 * @remarks 等待空闲缓存和等待队列排空均使用约5秒的内部超时，超时后可能继续执行后续刷新步骤。
 *
 * @attention 当最后一段缓存音频必须完整播放结束后再停止或复用通道时，可使用本接口。
 */
int IMP_AO_FlushChnBuf(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_EnableAlgo(int audioDevId, int aiChn)
 *
 * 启用基于配置文件的AI算法集合.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会从 webrtc_profile.ini 读取AI侧NS/AGC/HPF配置，并使能其中标记为开启的模块。
 * @remarks 配置项缺失或单个模块启用失败时，对应算法模块可能不会启用；发布应用应保证配置文件完整并验证实际音频效果。
 *
 * @attention 应在AI设备公共属性已设置，且对应AI通道处于有效配置状态后调用；
 * 算法实例按当前设备属性创建，之后修改采样率、位宽或帧长不会自动重建算法。
 * @attention 仅支持16bit AI音频。
 * @attention 若不使用默认配置文件位置，应先通过 @ref IMP_AI_Set_WebrtcProfileIni_Path 配置路径。
 * @attention 调用方必须保证 audioDevId 和 aiChn 均位于当前有效范围内。
 */
int IMP_AI_EnableAlgo(int audioDevId, int aiChn);

/**
 * @fn int IMP_AI_DisableAlgo(int audioDevId, int aiChn)
 *
 * 关闭基于配置文件的AI算法集合.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会关闭该通道上已启用的AI侧NS、AGC和HPF模块。
 *
 * @attention 与 @ref IMP_AI_EnableAlgo 配套使用。
 * @attention 关闭算法只释放该通道上已标记启用的NS/AGC/HPF模块，不会停止AI设备或AI通道。
 * @attention 应在关闭AI通道前调用；当前实现只检查ID上界，调用方必须保证
 * audioDevId >= 0 且 aiChn >= 0。
 */
int IMP_AI_DisableAlgo(int audioDevId, int aiChn);

/**
 * @fn int IMP_AO_EnableAlgo(int audioDevId, int aoChn)
 *
 * 启用基于配置文件的AO算法集合.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会从 webrtc_profile.ini 读取AO侧NS/AGC/HPF配置，并使能其中标记为开启的模块。
 * @remarks 配置项缺失或单个模块启用失败时，对应算法模块可能不会启用；发布应用应保证配置文件完整并验证实际音频效果。
 *
 * @attention 应在AO设备公共属性已设置，且对应AO通道处于有效配置状态后调用；
 * 算法实例按当前设备属性创建，之后修改采样率、位宽或帧长不会自动重建算法。
 * @attention 仅支持16bit AO音频。
 * @attention 若不使用默认配置文件位置，应先通过 @ref IMP_AI_Set_WebrtcProfileIni_Path 配置路径。
 * @attention 调用方必须保证 audioDevId 和 aoChn 均位于当前有效范围内。
 */
int IMP_AO_EnableAlgo(int audioDevId, int aoChn);

/**
 * @fn int IMP_AO_DisableAlgo(int audioDevId, int aoChn)
 *
 * 关闭基于配置文件的AO算法集合.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会关闭该通道上已启用的AO侧AGC、HPF和NS模块。
 *
 * @attention 与 @ref IMP_AO_EnableAlgo 配套使用。
 * @attention 关闭算法只释放该通道上已标记启用的AGC/HPF/NS模块，不会停止AO设备或AO通道。
 * @attention 应在关闭AO通道前调用；当前实现只检查ID上界，调用方必须保证
 * audioDevId >= 0 且 aoChn >= 0。
 */
int IMP_AO_DisableAlgo(int audioDevId, int aoChn);

/**
 * @fn int IMP_AI_SetAlgoOrder(int audioDevId, int aiChn ,AudioAI_Type order[])
 *
 * 设置AI算法处理顺序.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[in] order 算法处理顺序数组.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会从调用者提供的数组中复制 AI_MODULE_BUTT 个条目，作为该通道的自定义处理顺序。
 *
 * @attention order 必须指向一个至少包含 AI_MODULE_BUTT 个有效元素的数组，且每个元素应小于 AI_MODULE_BUTT。
 */
int IMP_AI_SetAlgoOrder(int audioDevId, int aiChn ,AudioAI_Type order[]);

/**
 * @fn int IMP_AI_GetAlgoOrder(int audioDevId, int aiChn, AudioAI_Type order[])
 *
 * 获取AI算法处理顺序.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 * @param[out] order 当前算法处理顺序输出数组.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 若未设置自定义顺序，接口返回的默认顺序为 NS -> AGC -> HPF。
 *
 * @attention order 必须指向一个可容纳 AI_MODULE_BUTT 个元素的数组；当前实现会直接写入该数组。
 */
int IMP_AI_GetAlgoOrder(int audioDevId, int aiChn, AudioAI_Type order[]);


/**
 * @fn int IMP_AO_SetAlgoOrder(int audioDevId, int aoChn ,AudioAO_Type order[])
 *
 * 设置AO算法处理顺序.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[in] order 算法处理顺序数组.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会从调用者提供的数组中复制 AO_MODULE_BUTT 个条目，作为该通道的自定义处理顺序。
 *
 * @attention order 必须指向一个至少包含 AO_MODULE_BUTT 个有效元素的数组，且每个元素应小于 AO_MODULE_BUTT。
 */
int IMP_AO_SetAlgoOrder(int audioDevId, int aoChn ,AudioAO_Type order[]);

/**
 * @fn int IMP_AO_GetAlgoOrder(int audioDevId, int aoChn, AudioAO_Type order[])
 *
 * 获取AO算法处理顺序.
 *
 * @param[in] audioDevId 音频设备号；当前仅支持0.
 * @param[in] aoChn 音频输出通道号；当前仅支持0.
 * @param[out] order 当前算法处理顺序输出数组.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 若未设置自定义顺序，接口返回的默认顺序为 HPF -> AGC -> NS。
 *
 * @attention order 必须指向一个可容纳 AO_MODULE_BUTT 个元素的数组；当前实现会直接写入该数组。
 */
int IMP_AO_GetAlgoOrder(int audioDevId, int aoChn, AudioAO_Type order[]);


/**
 * @fn int IMP_AI_EnableGetRaw(int audioDevId, int aiChn)
 *
 * 请求同时输出AI原始数据.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会为后续 @ref IMP_AI_GetFrameAndRaw 启用原始数据输出标记。
 *
 * @attention 应在 @ref IMP_AI_EnableChn 之前调用，以便通道启动时一并分配所需的原始缓存资源；
 * 通道已经使能后再调用只会设置标志，不会补充分配已错过的缓存。
 * @attention 当前实现只检查ID上界，调用方必须保证 audioDevId >= 0 且
 * aiChn >= 0。
 */
int IMP_AI_EnableGetRaw(int audioDevId, int aiChn);


/**
 * @fn int IMP_AI_DisableGetRaw(int audioDevId, int aiChn)
 *
 * 关闭AI原始数据输出.
 *
 * @param[in] audioDevId 音频设备号；当前有效范围[0, 1].
 * @param[in] aiChn 音频输入通道号；当前仅支持0.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会清除通道的原始输出使能状态。
 *
 * @attention 如果通道已经处于使能状态，关闭原始输出只影响后续原始取帧，不会改变已经获取的数据；
 * 已通过 @ref IMP_AI_GetFrameAndRaw 取得的帧仍需按要求释放。
 * @attention 当前实现只检查ID上界，调用方必须保证 audioDevId >= 0 且
 * aiChn >= 0。
 */
int IMP_AI_DisableGetRaw(int audioDevId, int aiChn);


/**
 * @fn int IMP_AI_GetFrameAndRaw(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *raw_frm, IMPBlock block)
 *
 * 同时获取一帧处理后的AI数据和对应原始数据.
 *
 * @param[in] audioDevId 音频设备号.
 * @param[in] aiChn 音频输入通道号.
 * @param[out] frm 处理后的音频帧，不能为NULL.
 * @param[out] raw_frm 原始音频帧，不能为NULL.
 * @param[in] block 阻塞/非阻塞模式.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 处理后帧的用户粒度拼帧行为与 @ref IMP_AI_GetFrame 一致。
 * @remarks 只有提前为该通道开启原始输出后，才可以返回原始数据。
 *
 * @attention 应在通道使能前先调用 @ref IMP_AI_EnableGetRaw 。
 * @attention 使用结束后，应通过 @ref IMP_AI_ReleaseFrame 释放对应采集帧；raw_frm->virAddr 与该采集帧生命周期绑定。
 */
int IMP_AI_GetFrameAndRaw(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *raw_frm, IMPBlock block);


/**
 * @fn int IMP_AI_EnableLpf(IMPAudioIOAttr *attr)
 *
 * 启用AI低通滤波功能.
 *
 * @param[in] attr 用于初始化滤波器的音频属性，不能为NULL.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会使用此前通过 @ref IMP_AI_SetLpfCoFrequency 配置的截止频率来创建滤波器。
 * @remarks 当前实现固定操作AI设备1通道0的算法状态；截止频率允许范围为[0, samplerate]。
 *
 * @attention 仅支持16bit AI音频。
 * @attention AI帧长必须是10 ms的整数倍。
 * @attention attr 不能为NULL。
 */
int IMP_AI_EnableLpf(IMPAudioIOAttr *attr);

/**
 * @fn int IMP_AI_SetLpfCoFrequency(int cofrequency)
 *
 * 设置AI低通滤波器截止频率.
 *
 * @param[in] cofrequency 低通截止频率，单位：Hz.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该配置值会在启用LPF模块时被实际使用。
 * @remarks 该值保存到AI设备1通道0；有效范围在 @ref IMP_AI_EnableLpf 时检查。
 *
 * @attention 建议在调用 @ref IMP_AI_EnableLpf 之前先设置截止频率。
 */
int IMP_AI_SetLpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_AI_DisableLpf(void)
 *
 * 禁用AI低通滤波功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会清除AI侧LPF使能状态，并丢弃相关处理入口。
 *
 * @attention 与 @ref IMP_AI_EnableLpf 配套使用。
 */
int IMP_AI_DisableLpf(void);

/**
 * @fn int IMP_AI_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable)
 *
 * 启用AI动态范围压缩和均衡器功能.
 *
 * @param[in] attr 用于初始化模块的音频属性，不能为NULL.
 * @param[in] drcEqConfig DRC/EQ配置结构体，不能为NULL.
 * @param[in] drc_enable DRC开关，1 为使能，0 为关闭.
 * @param[in] eq_enable EQ开关，1 为使能，0 为关闭.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会创建一个组合式DRC/EQ处理实例，并应用调用者传入的配置参数。
 * @remarks 当前实现固定操作AI设备1通道0的算法状态；配置在Enable调用期间被读取，返回后可释放调用者结构体和表。
 *
 * @attention 仅支持16bit AI音频。
 * @attention 仅支持8 kHz和16 kHz采样率。
 * @attention AI帧长必须是10 ms的整数倍。
 * @attention drc_enable 和 eq_enable 只应传0或1；启用EQ时 EqTable 必须至少包含 size 个float。
 * @attention attr 和 drcEqConfig 都不能为NULL。
 */
int IMP_AI_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable);

/**
 * @fn int IMP_AI_DisableDrcAndEq(void)
 *
 * 禁用AI动态范围压缩和均衡器功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放组合式DRC/EQ处理句柄及其工作缓存。
 *
 * @attention 与 @ref IMP_AI_EnableDrcAndEq 配套使用。
 */
int IMP_AI_DisableDrcAndEq(void);

/**
 * @fn int IMP_Audio_Select_Codec(int audioDevId, int aiChn, int codec);
 *
 * 选择音频编解码链路.
 *
 * @param[in] audioDevId 音频设备号.
 * @param[in] aiChn 音频输入通道号.
 * @param[in] codec codec选择模式:
 * - SELECT_EXTERNAL: 外部codec录放音
 * - SELECT_INTERNAL: 片上codec录放音
 * - SELECT_INTERNAL_MIC_EXTERNAL_SPK: 片上codec录音，外部codec放音
 * - SELECT_INTERNAL_SPK_EXTERNAL_MIC: 片上codec放音，外部codec录音
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口要求AI device和对应channel都已经使能。
 * @remarks PRJ007平台不支持混合模式 SELECT_INTERNAL_MIC_EXTERNAL_SPK 和
 * SELECT_INTERNAL_SPK_EXTERNAL_MIC，应使用 SELECT_EXTERNAL 或
 * SELECT_INTERNAL。
 *
 * @attention 该函数应在 IMP_AI_Enable、IMP_AI_EnableChn、IMP_AI_SetGain
 * 之后调用。
 * @attention 不支持在录音、放音或取流过程中动态切换。
 * @attention 若不调用该函数，默认使用片上编解码器。
 */
int IMP_Audio_Select_Codec(int audioDevId, int aiChn, int codec);

/**
 * @fn int IMP_AO_EnableNs(IMPAudioIOAttr *attr, int mode)

 * 启用指定音频输出的噪声抑制功能.

 * @param[in] attr 需要进行噪声抑制的音频属性，不能为NULL.
 * @param[in] mode 噪声抑制的级别0 ～ 3,参见 Level_ns；越界时当前实现钳位为3.

 * @retval 0 成功.
 * @retval 非0 失败.

 * @remarks 噪声抑制的mode参数表示噪声抑制的级别,范围为[0 ~ 3],级别越高,噪声抑制的越干净.
 * @remarks 然而,噪声抑制的越干净同时也就会丢失更多的声音细节,需要在
 * @remarks 使用的时候进行权衡.
 * @remarks 当前实现固定操作AO设备0通道0的算法状态.

 * @attention 回声消除包含了噪声抑制功能,如果启用回声抵消,就不需要做噪声抑制.
 * @attention 仅支持16bit音频，帧长必须是10ms整数倍；支持采样率为8 kHz、16 kHz、32 kHz和48 kHz.
 */
int IMP_AO_EnableNs(IMPAudioIOAttr *attr, int mode);

/**
 * @fn int IMP_AO_DisableNs(void)
 *
 * 禁用AO噪声抑制功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放AO侧NS处理状态以及相关浮点工作缓存。
 *
 * @attention 与 @ref IMP_AO_EnableNs 配套使用。
 */
int IMP_AO_DisableNs(void);

/**
 * @fn int IMP_AO_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable)
 *
 * 启用AO动态范围压缩和均衡器功能.
 *
 * @param[in] attr 用于初始化模块的音频属性，不能为NULL.
 * @param[in] drcEqConfig DRC/EQ配置结构体，不能为NULL.
 * @param[in] drc_enable DRC开关，1 为使能，0 为关闭.
 * @param[in] eq_enable EQ开关，1 为使能，0 为关闭.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会创建一个组合式DRC/EQ处理实例，并应用调用者传入的配置参数。
 * @remarks 当前实现固定操作AO设备0通道0的算法状态；配置在Enable调用期间被读取，返回后可释放调用者结构体和表。
 *
 * @attention 仅支持16bit AO音频。
 * @attention 仅支持8 kHz和16 kHz采样率。
 * @attention AO帧长必须是10 ms的整数倍。
 * @attention drc_enable 和 eq_enable 只应传0或1；启用EQ时 EqTable 必须至少包含 size 个float。
 * @attention attr 和 drcEqConfig 都不能为NULL。
 */
int IMP_AO_EnableDrcAndEq(IMPAudioIOAttr *attr, IMPAudioDrcEqConfig* drcEqConfig,int drc_enable, int eq_enable);

/**
 * @fn int IMP_AO_DisableDrcAndEq(void)
 *
 * 禁用AO动态范围压缩和均衡器功能.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会释放组合式DRC/EQ处理句柄及其工作缓存。
 *
 * @attention 与 @ref IMP_AO_EnableDrcAndEq 配套使用。
 */
int IMP_AO_DisableDrcAndEq(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_AUDIO_H__ */
