/*
 * IMP编码功能头文件。
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_ENCODER_H__
#define __IMP_ENCODER_H__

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
 * IMP视频编码头文件
 */

/**
 * @defgroup IMP_Encoder
 * @ingroup imp
 * @brief 视频编码（JPEG, H.264, H.265）模块，包含编码通道管理，编码参数设置等功能
 * @section enc_struct 1 模块结构
 * 编码模块内部结构如下如：
 * @image html encoder_struct.jpg
 * 如上图所示，编码模块由若干个组组成，每个组由编码通道组成。
 * 每个编码通道附带一个输出码流缓冲区，这个缓冲区由多个缓冲区组成。
 * @section enc_channel 2 编码通道
 * 一个编码通道可以完成一种协议的编码, 每个组可以添加2个编码channel。
 * @section enc_rc 3 码率控制
 * @subsection enc_cbr 3.1 CBR
 * CBR（Constant Bit Rate，恒定码率），即在码率统计时间内编码码率恒定。
 * 以H.264 编码为例，用户可设置maxQp，minQp，bitrate等。
 * maxQp，minQp 用于控制图像的质量范围， bitrate 用于钳位码率统计时间内的平均编码码率。
 * 当编码码率大于恒定码率时，图像QP 会逐步向maxQp 调整，当编码码率远小于恒定码率时，图像QP 会逐步向minQp 调整。
 * 当图像QP 达到maxQp 时，QP 被钳位到最大值，bitrate 的钳位效果失效，编码码率有可能会超出bitrate。
 * 当图像QP 达到minQp 时，QP 被钳位到最小值，此时编码码率达到最大值，图像质量达到上限。
 * @subsection enc_FixQP 3.2 FixQP
 * Fix Qp 固定Qp 值。在码率统计时间内，编码图像所有宏块Qp 值相同，采用用户设定的图像Qp值。
 *
 * @attention 本模块绝大多数 encChn 参数都必须由调用方保证满足
 * 0 <= encChn < NR_MAX_ENC_CHN。
 * @{
 */

#define IMP_ENC_ROI_WIN_COUNT 16

#define IMP_ENC_AVC_PROFILE_IDC_BASELINE        66
#define IMP_ENC_AVC_PROFILE_IDC_MAIN            77
#define IMP_ENC_AVC_PROFILE_IDC_HIGH            100
#define IMP_ENC_HEVC_PROFILE_IDC_MAIN           1

/**
* 定义返回值
*/
enum
{
	IMP_OK_ENC_ALL 					= 0x0 , 		/* 运行正常 */
	/* 编码器 */
	IMP_ERR_ENC_CHNID 				= 0x80040001,	/* 通道 ID 超出合法范围 */
	IMP_ERR_ENC_PARAM 				= 0x80040002,	/* 参数超出合法范围 */
	IMP_ERR_ENC_EXIST 				= 0x80040004,	/* 试图申请或者创建已经存在的设备、通道或者资源 */
	IMP_ERR_ENC_UNEXIST 			= 0x80040008,	/* 试图使用或者销毁不存在的设备、通道或者资源 */
	IMP_ERR_ENC_NULL_PTR 			= 0x80040010,	/* 函数参数中有空指针 */
	IMP_ERR_ENC_NOT_CONFIG 			= 0x80040020,	/* 使用前未配置 */
	IMP_ERR_ENC_NOT_SUPPORT 		= 0x80040040,	/* 不支持的参数或者功能 */
	IMP_ERR_ENC_PERM 				= 0x80040080,	/* 操作不允许 */
	IMP_ERR_ENC_NOMEM 				= 0x80040100,	/* 分配内存失败 */
	IMP_ERR_ENC_NOBUF 				= 0x80040200,	/* 分配缓冲区失败 */
	IMP_ERR_ENC_BUF_EMPTY 			= 0x80040400,	/* 缓冲区中无数据 */
	IMP_ERR_ENC_BUF_FULL 			= 0x80040800,	/* 缓冲区中数据满 */
	IMP_ERR_ENC_BUF_SIZE 			= 0x80041000,	/* 缓冲区空间不足 */
	IMP_ERR_ENC_SYS_NOTREADY 		= 0x80042000,	/* 系统没有初始化或没有加载相应模块 */
	IMP_ERR_ENC_OVERTIME 			= 0x80044000,	/* 等待超时 */
	IMP_ERR_ENC_RESOURCE_REQUEST 	= 0x80048000,	/* 资源创建、申请失败 */
};

/**
 * 定义编码通道码流Profile
 * @attention IMP_Encoder_SetDefaultParam 当前仅支持本枚举定义的JPEG/H.264/H.265 profile。
 */
typedef enum {
	IMP_ENC_PROFILE_AVC_BASELINE    = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_BASELINE)),	/**< H.264 Baseline Profile */
	IMP_ENC_PROFILE_AVC_MAIN        = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_MAIN)),		/**< H.264 Main Profile */
	IMP_ENC_PROFILE_AVC_HIGH        = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_HIGH)),		/**< H.264 High Profile */
	IMP_ENC_PROFILE_HEVC_MAIN       = ((PT_H265 << 24) | (IMP_ENC_HEVC_PROFILE_IDC_MAIN)),		/**< H.265 Main Profile */
	IMP_ENC_PROFILE_JPEG            = (PT_JPEG << 24),						/**< JPEG档次 */
} IMPEncoderProfile;

/**
 * 定义编码通道码率控制器模式
 */
typedef enum {
	ENC_RC_MODE_FIXQP               = 0,	/**< FixQP 模式 */
	ENC_RC_MODE_CBR                 = 1,	/**< CBR 模式 */
	ENC_RC_MODE_VBR                 = 2,	/**< VBR 模式*/
	ENC_RC_MODE_SMART               = 3,	/**< Smart 模式*/
	ENC_RC_MODE_CVBR                = 4,	/**< CVBR 模式*/
	ENC_RC_MODE_AVBR                = 5,	/**< AVBR 模式*/
	ENC_RC_MODE_QVBR                = 6,	/**< QVBR 模式，仅PRJ009和PRJ010支持 */
	ENC_RC_MODE_INV                 = 7,	/**< 无效模式边界值，当前接口不支持作为有效RC模式传入 */
} IMPEncoderRcMode;

/**
 * 定义编码channel帧率结构体。frmRateNum和frmRateDen按最大公约数约分后，两者之间的最小公倍数不能超过64；建议设置前完成约分。
 * @attention 作为创建/动态设置参数时，frmRateNum和frmRateDen均应非0；当前创建路径为0会回退到25/1，动态设置路径会返回失败。
 */
typedef struct {
	uint32_t	frmRateNum;				/**< 在一秒钟内的时间单元的数量, 以时间单元为单位。即帧率的分子 */
	uint32_t	frmRateDen;				/**< 在一帧内的时间单元的数量, 以时间单元为单位。即帧率的分母 */
} IMPEncoderFrmRate;

/**
 * 定义H.264编码通道 FixQP属性结构
 */
typedef struct {
	uint32_t			IQp;			/**< I帧Qp值 */
	uint32_t			PQp;			/**< P帧Qp值 */
	uint32_t			BQp;			/**< B帧Qp值,暂不支持B帧 */
	bool				blkQpEn;		/**< Qp是否作用于块级qp */
} IMPEncoderAttrH264FixQP;

/**
 * 定义H.264编码通道 CBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			outBitRate;			/**< 编码器输出码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint16_t			IPfrmQPDelta;		/**< IP帧间QP变化步长,范围:[0,15] */
	uint16_t			PPfrmQPDelta;		/**< PP帧间QP变化步长,范围:[0,15] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint8_t				flucLvl;			/**< 波动等级,限制码率波动范围,范围:[0,8] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH264CBR;

/**
 * 定义H.264编码通道 VBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH264VBR;

/**
 * 定义H.264编码通道 Smart属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint8_t				minStillRate;		/**< 静止场景最小目标码率百分比,范围:[1,100] */
	uint8_t				maxStillQp;			/**< 静止场景I帧QP最大值,范围:[1,51] */
	bool				superSmartEn;		/**< 静止场景超低码率使能 */
	uint8_t				supSmtStillLvl;		/**< 静止场景判定等级,等级越高,更倾向于判定为静止场景,仅superSmart模式有效,范围:[0,10] */
	uint8_t				supSmtStillRateLvl;	/**< 静止场景超低码率等级,等级越高码率越低,仅superSmart模式有效,范围:[0,3] */
	uint8_t				maxSupSmtStillRate;	/**< 静止场景最大目标码率百分比,仅superSmart模式有效,范围:[1,100] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH264Smart;

/**
 * 定义H.264编码通道 CVBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	uint32_t			longMaxBitRate;		/**< 编码器输出的长期最大码率,以kbps为单位 */
	uint32_t			longMinBitRate;		/**< 编码器输出的长期最小码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			shortStatTime;		/**< 短期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t			longStatTime;		/**< 长期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,1440] */
	uint32_t			qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint16_t			extraBitRate;		/**< 编码器输出码流最大可透支 bit 数占长期最大码率的千分比,范围:[0,1000] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH264CVBR;

/**
 * 定义H.264编码通道 AVBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint8_t				minStillRate;		/**< 静止场景最小目标码率百分比,范围:[1,100] */
	uint8_t				maxStillQp;			/**< 静止场景I帧QP最大值,范围:[1,51] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH264AVBR;

/**
 * 定义H.264编码通道 QVBR属性结构。
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint8_t				maxReEncodeTimes;	/**< 最大重编次数 */
	uint32_t			targetBitrate;		/**< 编码器输出目标码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
	uint16_t			maxbrPct;			/**< 最大码率倍数,范围:[120,500],默认值200 */
	uint16_t			maxPsnr;			/**< 最大PSNR的100倍,范围:[2000,6000],默认值4500 */
	uint16_t			minPsnr;			/**< 最小PSNR的100倍,范围:[2000,6000],默认值2500 */
	uint16_t			targetPsnr;			/**< 目标PSNR的100倍，值越高目标图像质量越高，范围:[2000,6000]，默认值3500 */
} IMPEncoderAttrH264QVBR;

/**
 * 定义H.265编码通道 FixQP属性结构
 */
typedef struct {
	uint32_t			IQp;			/**< I帧Qp值 */
	uint32_t			PQp;			/**< P帧Qp值 */
	uint32_t			BQp;			/**< B帧Qp值,暂不支持B帧 */
	bool				blkQpEn;		/**< Qp是否作用于块级qp */
} IMPEncoderAttrH265FixQP;

/**
 * 定义H.265编码通道 CBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			outBitRate;			/**< 编码器输出码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint16_t			IPfrmQPDelta;		/**< IP帧间QP变化步长,范围:[0,15] */
	uint16_t			PPfrmQPDelta;		/**< PP帧间QP变化步长,范围:[0,15] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint8_t				flucLvl;			/**< 波动等级,限制码率波动范围,范围:[0,8] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH265CBR;

/**
 * 定义H.265编码通道 VBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH265VBR;

/**
 * 定义H.265编码通道 Smart属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint8_t				minStillRate;		/**< 静止场景最小目标码率百分比,范围:[1,100] */
	uint8_t				maxStillQp;			/**< 静止场景I帧QP最大值,范围:[1,51] */
	bool				superSmartEn;		/**< 静止场景超低码率使能 */
	uint8_t				supSmtStillLvl;		/**< 静止场景判定等级,等级越高,更倾向于判定为静止场景,仅superSmart模式有效,范围:[0,10] */
	uint8_t				supSmtStillRateLvl;	/**< 静止场景超低码率等级,等级越高码率越低,仅superSmart模式有效,范围:[0,3] */
	uint8_t				maxSupSmtStillRate;	/**< 静止场景最大目标码率百分比,仅superSmart模式有效,范围:[1,100] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH265Smart;

/**
 * 定义H.265编码通道 CVBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	uint32_t			longMaxBitRate;		/**< 编码器输出的长期最大码率,以kbps为单位 */
	uint32_t			longMinBitRate;		/**< 编码器输出的长期最小码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			shortStatTime;		/**< 短期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t			longStatTime;		/**< 长期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,1440] */
	uint32_t			qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint16_t			extraBitRate;		/**< 编码器输出码流最大可透支 bit 数占长期最大码率的千分比,范围:[0,1000] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH265CVBR;

/**
 * 定义H.265编码通道 AVBR属性结构
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	bool				blkQpEn;			/**< Qp范围是否作用于块级qp */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint32_t			maxBitRate;			/**< 编码器输出最大码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			changePos;			/**< VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t            qualityLvl;			/**< 质量等级, 范围[0,7], 等级越高图像质量越好, 但码流波动越大 */
	uint32_t			maxIprop;			/**< 最大IP比,范围:[1,100] */
	uint32_t			minIprop;			/**< 最小IP比,范围:[1,maxIprop] */
	uint8_t				minStillRate;		/**< 静止场景最小目标码率百分比,范围:[1,100] */
	uint8_t				maxStillQp;			/**< 静止场景I帧QP最大值,范围:[1,51] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
} IMPEncoderAttrH265AVBR;

/**
 * 定义H.265编码通道 QVBR属性结构。
 */
typedef struct {
	uint8_t				maxQp;				/**< 编码器支持图像最大QP */
	uint8_t				minQp;				/**< 编码器支持图像最小QP */
	uint8_t				initialQp;			/**< 编码器支持图像首帧QP */
	uint8_t				maxIQp;				/**< 编码器支持图像最大I帧QP */
	uint8_t				minIQp;				/**< 编码器支持图像最小I帧QP */
	uint8_t				maxReEncodeTimes;	/**< 最大重编次数 */
	uint32_t			targetBitrate;		/**< 编码器输出目标码率,以kbps为单位 */
	int8_t				iBiasLvl;			/**< 调整I帧QP偏移值以调节I帧的图像质量及其码流大小,范围:[-10,10] */
	uint32_t			staticTime;			/**< 统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60] */
	uint32_t			maxIPictureSize;	/**< I帧最大图像大小,单位："Kbits" */
	uint32_t			maxPPictureSize;	/**< P帧最大图像大小,单位："Kbits" */
	uint16_t			maxbrPct;			/**< 最大码率倍数,范围:[120,500],默认值200 */
	uint16_t			maxPsnr;			/**< 最大PSNR的100倍,范围:[2000,6000],默认值4500 */
	uint16_t			minPsnr;			/**< 最小PSNR的100倍,范围:[2000,6000],默认值2500 */
	uint16_t			targetPsnr;			/**< 目标PSNR的100倍，值越高目标图像质量越高，范围:[2000,6000]，默认值3500 */
} IMPEncoderAttrH265QVBR;

/**
 * 定义JPEG编码通道 FixQP属性结构
 */
typedef struct {
	uint32_t			qp;			/**< qp值,范围:[0,98] */
} IMPEncoderAttrJPEGFixQP;

/**
 * 定义H.264和H.265编码通道去噪属性,一经使能不能改变,但去噪类型可以动态改变;
 */
typedef struct {
	bool				enable;			/**< 是否使能去噪功能, 0:忽略,1:按当前帧类型去噪,信息损失最大,2:按I帧去噪，信息损失中等 */
	int					dnType;			/**< 去噪类型,0:忽略，不降噪,1:使用IP帧类型降噪,2:使用I帧类型降噪 */
	int					dnIQp;			/**< 去噪I帧量化参数 */
	int					dnPQp;			/**< 去噪P帧量化参数 */
} IMPEncoderAttrDenoise;

/**
 * 定义H.264和H.265编码通道输入帧使用模式
 * @attention Set接口只能传入本枚举定义的值。
 */
typedef enum {
	ENC_FRM_BYPASS	= 0,		/**< 顺序全使用模式-默认模式 */
	ENC_FRM_REUSED	= 1,		/**< 重复使用帧模式 */
	ENC_FRM_SKIP	= 2,		/**< 丢帧模式 */
} EncFrmUsedMode;

/**
 * 定义H.264和H.265编码通道输入帧使用模式属性
 */
typedef struct {
	bool				enable;			/**< 是否使能输入帧使用模式 */
	EncFrmUsedMode		frmUsedMode;	/**< 输入帧使用模式 */
	uint32_t			frmUsedTimes;	/**< 在重复帧或丢帧模式下每次使用的帧间隔 */
} IMPEncoderAttrFrmUsed;

/**
 * 定义H.264和H.265编码通道跳帧模式
 * @attention 创建通道时的 attrHSkip.maxHSkipType 会决定后续可动态设置的最大跳帧能力。
 */
typedef enum {
	IMP_Encoder_STYPE_N1X			= 0,	/**< 1倍跳帧参考 */
	IMP_Encoder_STYPE_N2X			= 1,	/**< 2倍跳帧参考 */
	IMP_Encoder_STYPE_N4X			= 2,	/**< 4倍跳帧参考 */
	IMP_Encoder_STYPE_HN1_FALSE	    = 3,	/**< 高级跳帧模式：N1开放跳帧 */
	IMP_Encoder_STYPE_HN1_TRUE		= 4,	/**< 高级跳帧模式：N1封闭跳帧 */
	IMP_Encoder_STYPE_H1M_FALSE	    = 5,	/**< 高级跳帧模式：1M开放跳帧 */
	IMP_Encoder_STYPE_H1M_TRUE		= 6,	/**< 高级跳帧模式：1M封闭跳帧 */
} IMPSkipType;

/**
 * 定义H.264和H.265编码通道帧参考类型
 * @attention 主要由SDK在码流输出中返回。
 */
typedef enum {
	IMP_Encoder_FSTYPE_IDR		= 0,	/**< 高级跳帧模式中的关键帧(IDR帧) */
	IMP_Encoder_FSTYPE_LBASE	= 1,	/**< 高级跳帧模式中的长期基本帧(P帧) */
	IMP_Encoder_FSTYPE_SBASE	= 2,	/**< 高级跳帧模式中的短期基本帧(P帧) */
	IMP_Encoder_FSTYPE_ENHANCE	= 3,	/**< 高级跳帧模式中的增强帧(P帧) */
} IMPRefType;

/**
 * 定义H.264和H.265编码通道高级跳帧类型结构体
 */
typedef struct {
	IMPSkipType	    skipType;	    /**< 跳帧类型 */
	int				m;				/**< 增强帧间隔数 */
	int				n;				/**< 参考帧间隔数 */
	int				maxSameSceneCnt;/**< 同一场景占用gop最大数目,仅对H1M Skip类型有效,若设为未大于0,则m值不起作用 */
	int				bEnableScenecut;/**< 是否使能场景切换,仅对H1M Skip类型有效,仅在SMART码控模式生效 */
	int				bBlackEnhance;	/**< 是否使得增强帧以空码流输出 */
} IMPEncoderAttrHSkip;

/**
 * 定义H.264和H.265编码通道高级跳帧类型初始化结构体
 */
typedef struct {
	IMPEncoderAttrHSkip	hSkipAttr;	 /**< 高级跳帧属性 */
	IMPSkipType			maxHSkipType;/**< 需要使用的最大跳帧类型，影响rmem内存大小, N1X 到 N2X 需要分配2个参考重建帧空间, N4X 到 H1M_TRUE 需要分配3个参考重建帧空间, 请按需要的跳帧类型设定 */
} IMPEncoderAttrInitHSkip;

/**
 * 定义H.264,H.265和JPEG编码通道码率控制器码率控制模式属性
 * @attention 使用该union时必须按编码协议和rcMode选择唯一匹配成员：H.264使用attrH264*，
 * H.265使用attrH265*，JPEG当前只支持rcMode=ENC_RC_MODE_FIXQP并使用attrJPEGFixQp。
 * @attention 直接填充该结构体时建议先整体清零；IMP_Encoder_SetDefaultParam 会先清零再填充默认字段。
 */
typedef struct {
	IMPEncoderRcMode rcMode;						/**< RC 模式 */
	union {
		IMPEncoderAttrH264FixQP	 attrH264FixQp;		/**< H.264 协议编码通道 FixQP 模式属性 */
		IMPEncoderAttrH264CBR	 attrH264Cbr;		/**< H.264 协议编码通道 CBR模式属性 */
		IMPEncoderAttrH264VBR	 attrH264Vbr;		/**< H.264 协议编码通道 VBR模式属性 */
		IMPEncoderAttrH264Smart	 attrH264Smart;		/**< H.264 协议编码通道 Smart 模式属性 */
		IMPEncoderAttrH264CVBR	 attrH264CVbr;		/**< H.264 协议编码通道 CVBR 模式属性 */
		IMPEncoderAttrH264AVBR	 attrH264AVbr;		/**< H.264 协议编码通道 AVBR 模式属性 */
		IMPEncoderAttrH264QVBR	 attrH264QVbr;		/**< H.264 协议编码通道 QVBR 模式属性 */

		IMPEncoderAttrH265FixQP	 attrH265FixQp;		/**< H.265 协议编码通道 FixQP 模式属性 */
		IMPEncoderAttrH265CBR	 attrH265Cbr;		/**< H.265 协议编码通道 CBR模式属性 */
		IMPEncoderAttrH265VBR	 attrH265Vbr;		/**< H.265 协议编码通道 VBR模式属性 */
		IMPEncoderAttrH265Smart	 attrH265Smart;		/**< H.265 协议编码通道 Smart 模式属性 */
		IMPEncoderAttrH265CVBR	 attrH265CVbr;		/**< H.265 协议编码通道 CVBR 模式属性 */
		IMPEncoderAttrH265AVBR	 attrH265AVbr;		/**< H.265 协议编码通道 AVBR 模式属性 */
		IMPEncoderAttrH265QVBR	 attrH265QVbr;		/**< H.265 协议编码通道 QVBR 模式属性 */

		IMPEncoderAttrJPEGFixQP	 attrJPEGFixQp;		/**< JPEG 协议编码通道 FixQP 模式属性 */
	};
} IMPEncoderAttrRcMode;

/**
 * 定义H.264,H.265和JPEG编码通道码率控制器属性
 * @attention 创建H.264/H.265通道时必须显式初始化该结构体；JPEG通道仅使用attrRcMode.attrJPEGFixQp，
 * 但仍建议整个IMPEncoderCHNAttr先清零，避免保留字段影响后续扩展。
 */
typedef struct {
	IMPEncoderFrmRate	        outFrmRate;		/**< 编码通道的输出帧率（输出帧率不能大于输入帧率）*/
	uint32_t			        maxGop;			/**< GOP值，必须是帧率的整数倍 */
	IMPEncoderAttrRcMode        attrRcMode;     /**< 码率控制模式属性 */
	IMPEncoderAttrFrmUsed	    attrFrmUsed;	/**< 输入帧使用模式属性 */
	IMPEncoderAttrDenoise	    attrDenoise;	/**< 去噪属性 */
	IMPEncoderAttrInitHSkip	    attrHSkip;		/**< 高级跳帧初始化属性 */
} IMPEncoderRcAttr;

/**
 * 定义H.264码流NALU类型
 */
typedef enum {
	IMP_H264_NAL_UNKNOWN		= 0,	/**< 未指定 */
	IMP_H264_NAL_SLICE		    = 1,	/**< 一个非IDR图像的编码条带  */
	IMP_H264_NAL_SLICE_DPA	    = 2,	/**< 编码条带数据分割块A */
	IMP_H264_NAL_SLICE_DPB	    = 3,	/**< 编码条带数据分割块B */
	IMP_H264_NAL_SLICE_DPC	    = 4,	/**< 编码条带数据分割块C */
	IMP_H264_NAL_SLICE_IDR	    = 5,	/**< IDR图像的编码条带 */
	IMP_H264_NAL_SEI			= 6,	/**< 辅助增强信息 (SEI) */
	IMP_H264_NAL_SPS			= 7,	/**< 序列参数集 */
	IMP_H264_NAL_PPS			= 8,	/**< 图像参数集 */
	IMP_H264_NAL_AUD			= 9,	/**< 访问单元分隔符 */
	IMP_H264_NAL_FILLER		    = 12,	/**< 填充数据 */
} IMPEncoderH264NaluType;

/**
 * 定义H.265码流NALU类型
 */
typedef enum {
	IMP_H265_NAL_SLICE_TRAIL_N      = 0,        /**< 尾随图像, 不带参考信息 */
	IMP_H265_NAL_SLICE_TRAIL_R      = 1,        /**< 尾随图像, 带参考信息 */
	IMP_H265_NAL_SLICE_TSA_N        = 2,        /**< 时域子层接入点图像, 不带参考信息 */
	IMP_H265_NAL_SLICE_TSA_R        = 3,        /**< 时域子层接入点图像, 带参考信息 */
	IMP_H265_NAL_SLICE_STSA_N       = 4,        /**< 逐步时域子层接入点图像, 不带参考信息 */
	IMP_H265_NAL_SLICE_STSA_R       = 5,        /**< 逐步时域子层接入点图像, 带参考信息 */
	IMP_H265_NAL_SLICE_RADL_N       = 6,        /**< 可解码随机接入前置图像, 不带参考信息 */
	IMP_H265_NAL_SLICE_RADL_R       = 7,        /**< 可解码随机接入前置图像, 带参考信息 */
	IMP_H265_NAL_SLICE_RASL_N       = 8,        /**< 跳过随机接入的前置图像, 不带参考信息 */
	IMP_H265_NAL_SLICE_RASL_R       = 9,        /**< 跳过随机接入的前置图像, 带参考信息 */
	IMP_H265_NAL_SLICE_BLA_W_LP     = 16,       /**< 断点连接接入, 带前置图像 */
	IMP_H265_NAL_SLICE_BLA_W_RADL   = 17,       /**< 断点连接接入, 带前置图像RADL */
	IMP_H265_NAL_SLICE_BLA_N_LP     = 18,       /**< 断点连接接入, 不带前置图像 */
	IMP_H265_NAL_SLICE_IDR_W_RADL   = 19,       /**< 即时解码刷新, 带前置图像RADL */
	IMP_H265_NAL_SLICE_IDR_N_LP     = 20,       /**< 即时解码刷新, 不带前置图像 */
	IMP_H265_NAL_SLICE_CRA          = 21,       /**< 纯随机接入, 带前置图像*/
	IMP_H265_NAL_VPS                = 32,       /**< 视频参数集 */
	IMP_H265_NAL_SPS                = 33,       /**< 序列参数集 */
	IMP_H265_NAL_PPS                = 34,       /**< 图像参数集 */
	IMP_H265_NAL_AUD                = 35,       /**< 访问单元分隔符 */
	IMP_H265_NAL_EOS                = 36,       /**< 序列结束 */
	IMP_H265_NAL_EOB                = 37,       /**< bitstream 结束 */
	IMP_H265_NAL_FILLER_DATA        = 38,       /**< 填充数据 */
	IMP_H265_NAL_PREFIX_SEI         = 39,       /**< 辅助增强信息 (SEI) */
	IMP_H265_NAL_SUFFIX_SEI         = 40,       /**< 辅助增强信息 (SEI) */
	IMP_H265_NAL_INVALID            = 64,       /**< 无效NAL类型 */
} IMPEncoderH265NaluType;

/**
 * 定义H.264和H.265编码通道码流NAL类型
 */
typedef union {
	IMPEncoderH264NaluType		h264Type;		/**< H.264 NALU 码流包类型 */
	IMPEncoderH265NaluType		h265Type;		/**< H.265 NALU 码流包类型 */
} IMPEncoderDataType;

/**
 * 定义编码帧码流包结构体
 */
typedef struct {
	uint32_t	phyAddr;						/**< 码流包物理地址，由SDK填写，ReleaseStream后失效 */
	uint32_t	virAddr;						/**< 码流包虚拟地址，由SDK填写，ReleaseStream后失效 */
	uint32_t	length;							/**< 码流包长度，单位byte */
	int64_t		timestamp;						/**< 时间戳，单位us */
	bool		frameEnd;						/**< 当前包是否为当前编码帧的最后一个码流包 */
	IMPEncoderDataType	dataType;				/**< 当前包的NAL类型，仅H.264/H.265有效，JPEG不保证有效 */
} IMPEncoderPack;

/**
 * 定义编码帧码流类型结构体
 */
typedef struct {
	IMPEncoderPack  *pack;				/**< 由IMP_Encoder_GetStream返回的内部码流包数组指针，需原样传回IMP_Encoder_ReleaseStream，不可自行释放或改写 */
	uint32_t        packCount;			/**< 当前帧包含的码流包数量 */
	uint32_t        seq;				/**< 当前帧码流序列号 */
    IMPRefType      refType;            /**< 当前帧参考类型，仅H.264/H.265有效，JPEG不保证有效 */
} IMPEncoderStream;

/**
 * 定义编码器裁剪属性，针对输入编码器的图像先做裁剪，与编码通道的尺寸进行比较再做缩放
 */
typedef struct {
	bool		enable;		/**< 是否进行裁剪,取值范围:[FALSE, TRUE],TRUE:使能裁剪,FALSE:不使能裁剪 */
	uint32_t	x;			/**< 裁剪区域左上角x坐标，单位pixel；Set接口要求偶数 */
	uint32_t	y;			/**< 裁剪区域左上角y坐标，单位pixel；Set接口要求偶数 */
	uint32_t	w;			/**< 裁剪区域宽度，单位pixel；Set接口要求偶数且x+w不超过通道宽度 */
	uint32_t	h;			/**< 裁剪区域高度，单位pixel；Set接口要求偶数且y+h不超过通道高度 */
} IMPEncoderCropCfg;

/**
 * 定义编码器插入用户数据属性,只针对H.264和H.265
 */
typedef struct {
	uint32_t			maxUserDataCnt;		/**< 最大用户插入数据缓存空间个数,范围：0-2 */
	uint32_t			maxUserDataSize;	/**< 最大用户插入数据缓存空间大小,范围：16-1024 */
} IMPEncoderUserDataCfg;

/**
 * 定义编码器属性结构体
 */
typedef struct {
	IMPPayloadType			enType;			/**< 编码协议类型；当前创建路径仅支持PT_JPEG、PT_H264、PT_H265 */
	uint32_t				bufSize;		/**< 配置buffer大小，通常不小于图像宽高乘积的1.5倍；设置为0时由IMP根据当前编码参数自动计算，非JPEG若给值过小接口还会自动提升到可接受范围 */
	uint32_t				profile;		/**< 编码profile；H.264取0/1/2分别对应baseline/main/high，H.265填写协议profile值，JPEG忽略 */
	uint32_t				picWidth;		/**< 编码图像宽度，单位pixel */
	uint32_t				picHeight;		/**< 编码图像高度，单位pixel */
	IMPEncoderCropCfg		crop;			/**< 编码器裁剪属性，先裁剪再与通道尺寸比较并缩放 */
	IMPEncoderUserDataCfg	userData;		/**< 插入用户数据属性，仅针对H.264和H.265 */
} IMPEncoderAttr;

/**
 * 定义编码通道属性结构体
 * @attention 作为IMP_Encoder_CreateChn入参时必须逐字段初始化，推荐先memset为0后调用
 * IMP_Encoder_SetDefaultParam或按协议完整填充；当前实现会整体拷贝该结构体，不保存调用方指针。
 */
typedef struct {
	IMPEncoderAttr      encAttr;     /**< 编码器属性结构体 */
	IMPEncoderRcAttr    rcAttr;      /**< 码率控制器属性结构体,只针对H.264和H.265 */
	bool                bEnableIvdc; /**< ISP VPU Direct Connect使能标志 */
} IMPEncoderCHNAttr;

/**
 * 定义编码通道的状态结构体
 */
typedef struct {
	bool		registered;			/**< 注册到Group标志，取值范围:{TRUE, FALSE}，TRUE:注册，FALSE:未注册 */
	uint32_t		leftPics;			/**< 当前仍在等待编码的输入图像数 */
	uint32_t		leftStreamBytes;	/**< 当前码流缓存中尚未读取的byte 数 */
	uint32_t		leftStreamFrames;	/**< 当前码流缓存中尚未读取的帧数 */
	uint32_t	curPacks;			/**< 当前帧的码流包个数，仅为查询时刻快照 */
	uint32_t	work_done;			/**< 通道程序运行状态，0：正在运行，1，未运行 */
} IMPEncoderCHNStat;

/**
 * 定义彩转灰(C2G)参数
 */
typedef struct {
	bool	enable;			/**< 开启或关闭彩转灰功能 */
} IMPEncoderColor2GreyCfg;

/**
 * 定义H.264和H.265编码通道设置EnableIDR参数
 */
typedef struct {
	bool	enable;			/**< 是否设置EnableIDR */
} IMPEncoderEnIDRCfg;

/**
 * 定义H.264和H.265编码通道设置gopsize参数
 */
typedef struct {
	int		gopsize;		/**< IDR参数 */
} IMPEncoderGOPSizeCfg;

/**
 * 定义H.264和H.265编码通道设置ROI QP模式
 */
typedef enum {
	IMP_ROI_QPMODE_DISABLE		= 0,	/**< 关闭ROI */
	IMP_ROI_QPMODE_FIXED_QP		= 1,	/**< 绝对ROI */
	IMP_ROI_QPMODE_DELTA		= 2,	/**< 相对ROI */
	IMP_ROI_QPMODE_MAX_ENUM,				/**< ROI QP模式枚举边界值，不可作为有效模式传入 */
} IMPEncoderQPMode;

/**
 * 定义H.264和H.265编码通道设置ROI参数
 */
typedef struct {
	uint32_t	u32Index;	/**< ROI区域索引值，支持0-15 */
	bool		bEnable;	/**< 是否使能本区域ROI功能 */
	bool		bRelatedQp;	/**< 0：绝对ROI，1：相对ROI */
	int			s32Qp;		/**< ROI区域的相对或绝对QP值；相对QP范围[-26, 25]，绝对QP范围[1, 51] */
	IMPRect		rect;		/**< 区域坐标属性，单位pixel；当前实现按16x16宏块粒度量化 */
} IMPEncoderROICfg;

/**
 * 定义H.264和H.265编码通道设置ROI属性
 */
typedef struct {
	IMPEncoderROICfg roi[IMP_ENC_ROI_WIN_COUNT];	/**< 固定IMP_ENC_ROI_WIN_COUNT个ROI槽位的配置 */
} IMPEncoderROIAttr;

/**
 * 定义Map ROI在不同目标时的QP值
 *
 * @attention 间接映射模式下，每个 mapdata byte 使用与直接Map ROI相同的打包格式：
 * bits[7:6]保存 @ref IMPEncoderQPMode，bits[5:0]保存6bit QP值。相对QP使用6bit
 * 补码形式保存，例如 (qp & 0x3f)；相对QP范围[-26, 25]，绝对QP范围[1, 51]。
 */
typedef struct {
	uint8_t *mapdata;	/**< 间接映射时使用的目标QP映射表，调用期间必须保持有效 */
	uint32_t length;	/**< 映射表长度；调用方应按约束含义控制为不超过NR_MAX_MAPPING_CATEGORY */
} IMPEncoderMappingList;

/**
 * 定义Map ROI映射类型
 */
typedef enum {
	IMP_MAPPINGTYPE_DIRECT,		/**< 直接映射 */
	IMP_MAPPINGTYPE_DEVIOUS,	/**< 间接映射 */
	IMP_MAPPINGTYPE_BUTT,		/**< 用于判断参数的有效性，必须小于此值，不可作为有效映射类型传入 */
} IMPEncoderMappingType;

/**
 * 定义H.264和H.265编码通道设置Map ROI属性
 *
 * @remarks 直接模式（IMP_MAPPINGTYPE_DIRECT）要求 map 中每个byte按
 * ((mode & 0x03) << 6) | (qp & 0x3f) 打包，其中 mode 为
 * @ref IMPEncoderQPMode。sample中相对QP如-10使用 (qp & 0x3f) 写入低6bit；
 * 相对QP范围[-26, 25]，绝对QP范围[1, 51]。
 * @remarks 间接模式（IMP_MAPPINGTYPE_DEVIOUS）要求 map 中每个byte为目标/类别索引；
 * 当前实现会先用 list->mapdata[index] 原地替换每个索引，再把map传给编码库。
 * @remarks mapSize 为 map 的byte数。sample按宏块网格计算：
 * ceil(width / 16) * ceil(height / 16)。
 *
 * @attention 普通ROI和Map ROI是两种互斥的ROI配置方式；同一个通道流程不要同时启用。
 */
typedef struct {
	uint8_t*				map;		/**< Map ROI属性数组指针，不能为空；调用期间必须可读写，间接映射会被原地改写 */
	uint32_t				mapSize;	/**< Map ROI属性数组大小，单位byte/元素个数由编码库按map指针解释 */
	IMPEncoderMappingType	type;		/**< Map映射类型，间接映射时会结合IMPEncoderMappingList转换 */
	int32_t					reserved;	/**< 保留参数 */
} IMPEncoderMapRoiCfg;

/**
 * 定义H.264和H.265编码通道设置QpgAI属性
 */
typedef struct {
	uint8_t*				map;			/**< Qpg AI属性数组指针，调用期间必须保持有效 */
	uint32_t				width;			/**< 算法输出宽度 */
	uint32_t				height;			/**< 算法输出高度 */
	uint8_t					foreBackMode;	/**< 智能编码模式,范围:[0,2],0:默认效果,1:节省码率,2:增强质量 */
	uint8_t					markLvl;		/**< 智能编码作用程度,范围:[0,3],仅AVBR、SMART模式有效 */
	int32_t					reserved;		/**< 保留参数 */
} IMPEncoderQpgAICfg;

/**
 * 定义H.264和H.265编码通道码率控制中超大帧处理模式
 */
typedef enum {
	IMP_RC_SUPERFRM_NONE        = 0,    /**< 无特殊策略, 支持 */
	IMP_RC_SUPERFRM_DISCARD     = 1,    /**< 丢弃超大帧, 不支持, 由调用者自己决定是否丢弃 */
	IMP_RC_SUPERFRM_REENCODE    = 2,    /**< 重编超大帧, 支持, 仅在未开启bufShare时生效 */
	IMP_RC_SUPERFRM_BUTT        = 3,    /**< 超大帧处理模式边界值，不可作为有效模式传入 */
} IMPEncoderSuperFrmMode;

/**
 * 定义H.264和H.265编码通道码率控制优先级枚举
 */
typedef enum {
	IMP_RC_PRIORITY_RDO                 = 0,    /**< 目标码率与质量平衡 */
	IMP_RC_PRIORITY_BITRATE_FIRST       = 1,    /**< 目标码率优先 */
	IMP_RC_PRIORITY_FRAMEBITS_FIRST     = 2,    /**< 超大帧阈值优先 */
	IMP_RC_PRIORITY_BUTT                = 3,    /**< 码率控制优先级边界值，不可作为有效优先级传入 */
} IMPEncoderRcPriority;

/**
 * 定义H.264和H.265编码通道超大帧处理策略参数
 */
typedef struct {
	IMPEncoderSuperFrmMode      superFrmMode;       /**< 超大帧处理模式,默认为 IMP_RC_SUPERFRM_NONE */
	uint32_t                    superIFrmBitsThr;   /**< I 帧超大阈值, 默认为bufSize*8 */
	uint32_t                    superPFrmBitsThr;   /**< P 帧超大阈值, 默认为I帧超大阈值除以1.4 */
	uint32_t                    superBFrmBitsThr;   /**< B 帧超大阈值, 默认为P帧超大阈值除以1.3, 暂不支持B帧 */
	IMPEncoderRcPriority        rcPriority;         /**< 码率控制优先级, 默认为 IMP_RC_PRIORITY_RDO */
	uint8_t                     maxReEncodeTimes;   /**< 最大重编次数,仅在IMP_RC_SUPERFRM_REENCODE模式下生效,范围:[1,3] */
} IMPEncoderSuperFrmCfg;

/**
 * 定义 H.264 协议编码通道色度量化结构体
 */
typedef struct {
	int         chroma_qp_index_offset;     /**< 具体含义请参见 H.264 协议, 系统默认值为 0; 取值范围:[-12, 12] */
} IMPEncoderH264TransCfg;

/**
 * 定义 H.265 协议编码通道色度量化结构体
 */
typedef struct {
	int         chroma_cr_qp_offset;     /**< 具体含义请参见 H.265 协议, 系统默认值为 0; 取值范围:[-12, 12] */
	int         chroma_cb_qp_offset;     /**< 具体含义请参见 H.265 协议, 系统默认值为 0; 取值范围:[-12, 12] */
} IMPEncoderH265TransCfg;

/**
 * 定义宏块级编码控制模式结构体
 * @attention 当前Set接口应只传入本枚举定义的值。
 */
typedef enum {
	ENC_MBQP_AUTO        = 0,    /**< 自动选择宏块级编码控制模式(默认) */
	ENC_MBQP_MAD         = 1,    /**< 开启MAD模式 */
	ENC_MBQP_TEXT        = 2,    /**< 开启TEXT模式 */
	ENC_MBQP_ROWRC       = 3,    /**< 开启ROWRC模式 */
	ENC_MBQP_MAD_ROWRC   = 4,    /**< 开启MAD模式和ROWRC模式 */
	ENC_MBQP_TEXT_ROWRC  = 5,    /**< 开启TEXT模式和ROWRC模式 */
} IMPEncoderQpgMode;

/**
 * 定义H.265编码通道 SRD配置结构体
 */
typedef struct {
	bool            enable;     /**< 是否使能SRD功能 */
	uint8_t         level;      /**< SRD功能作用等级,等级越高,静止场景码率越低,范围:[0,3] */
} IMPEncoderSrdCfg;

/**
 * 定义非绑定编码模式输出结构体
 */
typedef struct {
	void *outAddr;			/**< 由调用者提供的码流输出缓冲区，调用期间必须保持有效 */
	uint32_t outLen;		/**< 输入时表示 outAddr 的缓冲区大小，成功返回后表示实际写出的码流 byte 数 */
} IMPEncoderYuvOut;

/**
 * 定义非绑定编码模式输入结构体
 */
typedef struct {
	IMPPayloadType type;			/**< 编码类型，必须为PT_H264或PT_H265 */
	IMPEncoderAttrRcMode mode;		/**< 码率控制模式属性，必须与type匹配 */
	IMPEncoderFrmRate outFrmRate;	/**< 编码输出帧率；为0时当前实现会按25/1兜底，建议调用者显式设置 */
	uint32_t maxGop;				/**< GOP值，必须大于0；当前实现会按输出帧率对齐调整 */
} IMPEncoderYuvIn;

/**
 * 定义内核编码结构体
 */
typedef struct {
	IMPPayloadType		type;			/**< 码流类型，由SDK填写 */
	uint32_t			bufAddr;		/**< 码流buffer的起始虚拟地址，由SDK映射后填写 */
	uint32_t			bufLen;			/**< 码流buffer总长度，单位byte */
	uint32_t			strmCnt;		/**< 当前批次码流总帧数 */
	uint32_t			index;			/**< 当前码流序号 */
	uint32_t			strmAddr;		/**< 当前码流的虚拟地址，Release后失效 */
	uint32_t			strmLen;		/**< 当前码流的长度，单位byte */
	int64_t				timestamp;		/**< 当前码流时间戳，单位us */
	IMPRefType			refType;		/**< 当前码流参考帧类型 */
	IMPEncoderPack		*pack;			/**< 当前帧码流包结构，指向SDK内部静态缓存，同一通道下次GetStream会覆盖 */
	uint32_t			packCount;		/**< 当前码流的所有包的个数 */
} IMPEncoderKernEncOut;

/**
 * 定义H.264和H.265协议编码通道Vui中AspectRatio信息的结构体
 */
typedef struct {
	uint8_t				aspect_ratio_info_present_flag;	/**< 是否存在宽高比信息 */
	uint8_t				aspect_ratio_idc;					/**< 宽高比标识 */
	uint8_t				overscan_info_present_flag;		/**< 是否存在过扫描信息 */
	uint8_t				overscan_appropriate_flag;		/**< 过扫描是否适用标志 */
	uint16_t			sar_width;						/**< 样本宽高比宽度 */
	uint16_t			sar_height;						/**< 样本宽高比高度 */
} IMPEncoderVuiAspectRatio;

/**
 * 定义H.264和H.265协议编码通道Vui中信息的VideoSignal 结构体
 */
typedef struct {
	uint8_t				video_signal_type_present_flag;		/**< 是否存在视频信号类型信息 */
	uint8_t				video_format;						/**< 视频格式 */
	uint8_t				video_full_range_flag;				/**< 是否使用full range视频信号 */
	uint8_t				colour_description_present_flag;	/**< 是否存在色彩描述信息 */
	uint8_t				colour_primaries;					/**< 色彩原色标识 */
	uint8_t				transfer_characteristics;			/**< 传输特性标识 */
	uint8_t				matrix_coefficients;				/**< 矩阵系数标识 */
} IMPEncoderVuiVideoSignal;

/**
 * 定义H.264和H.265协议编码通道Vui中信息的BitstreamRestriction结构体
 */
typedef struct {
	uint8_t				bitstream_restriction_flag;		/**< 是否存在码流限制信息 */
} IMPEncoderVuiBitstreamRestric;

/**
 * 定义H.264协议编码通道Vui中TimeInfo信息的结构体
 */
typedef struct {
	uint8_t				timing_info_present_flag;	/**< 是否存在时序信息 */
	uint8_t				fixed_frame_rate_flag;		/**< 是否为固定帧率 */
	uint32_t			num_units_in_tick;			/**< 一个 tick 内的时间单位数 */
	uint32_t			time_scale;					/**< time scale */
} IMPEncoderH264VuiTimeInfo;

/**
 * 定义H.265协议编码通道Vui中TimeInfo信息的结构体
 */
typedef struct {
	uint32_t			timing_info_present_flag;			/**< 是否存在时序信息 */
	uint32_t			num_units_in_tick;					/**< 一个 tick 内的时间单位数 */
	uint32_t			time_scale;							/**< time scale */
	uint32_t			num_ticks_poc_diff_one_minus1;	/**< POC差值对应 tick 数减一 */
} IMPEncoderH265VuiTimeInfo;

/**
 * 定义H.264协议编码通道Vui结构体
 */
typedef struct {
	IMPEncoderVuiAspectRatio			vuiAspectRatio;			/**< VUI宽高比信息 */
	IMPEncoderH264VuiTimeInfo			vuiTimeInfo;				/**< H.264 VUI时序信息 */
	IMPEncoderVuiVideoSignal			vuiVideoSignal;			/**< VUI视频信号信息 */
	IMPEncoderVuiBitstreamRestric		vuiBitstreamRestric;		/**< VUI码流限制信息 */
} IMPEncoderH264Vui;

/**
 * 定义H.265协议编码通道Vui结构体
 */
typedef struct {
	IMPEncoderVuiAspectRatio			vuiAspectRatio;			/**< VUI宽高比信息 */
	IMPEncoderH265VuiTimeInfo			vuiTimeInfo;				/**< H.265 VUI时序信息 */
	IMPEncoderVuiVideoSignal			vuiVideoSignal;			/**< VUI视频信号信息 */
	IMPEncoderVuiBitstreamRestric		vuiBitstreamRestric;		/**< VUI码流限制信息 */
} IMPEncoderH265Vui;

/**
 * 定义H.264和H.265协议编码通道GDR结构体
 */
typedef struct {
	bool		enable;					/**< true 表示开启GDR模式，false 表示关闭GDR模式 */
	int			gdrCycle;				/**< GDR P帧出现的间隔(类似于GOP size),范围:[3,65535]；开启时越界按120处理 */
	int			gdrFrames;				/**< I帧被拆分为多少个P帧,范围:[2,10]；开启时越界按6处理 */
} IMPEncoderGDRCfg;

/**
 * 定义H.264和H.265协议编码通道Pskip结构体
 */
typedef struct {
	bool		enable;					/**< true 表示开启自适应pskip模式，false 表示关闭自适应pskip模式 */
	int			pskipMaxFrames;			/**< skip模式P帧最大个数；enable为true时必须大于0 */
	int			pskipThr;				/**< pskip阈值,码率超过设定码率的pskipThr/100倍时触发P帧skip模式；enable为true时必须非负 */
} IMPEncoderPskipCfg;

/**
 * 定义H.264和H.265编码通道运动质量优化结构体
 */
typedef struct {
	bool		enable;					/**< true 表示开启运动质量优化，false 表示关闭运动质量优化 */
	int			level;					/**< 运动质量优化等级，enable为true时范围:[0, 3]，等级越高质量越好但帧率可能下降 */
} IMPEncoderMotionQuality;

/**
 * @fn int IMP_Encoder_CreateGroup(int encGroup)
 *
 * 创建编码Group
 *
 * @param[in] encGroup Group号,取值范围:[0, @ref NR_MAX_ENC_GROUPS - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 一路Group仅支持一路分辨率，不同分辨率需启动新的Group。一路Group最多允许
 * 注册 @ref NR_MAX_ENC_CHN_IN_GROUP 个编码channel。
 *
 * @attention 应在 IMP_System_Init 成功之后、IMP_Encoder_RegisterChn
 * 之前调用；一个Group通常对应一条输入分辨率链路，FrameSource/OSD到Encoder的系统绑定应在Group创建后进行。
 * @attention 如果指定的Group已经存在，则返回失败；调用方必须保证
 * 0 <= encGroup < NR_MAX_ENC_GROUPS。
 */
int IMP_Encoder_CreateGroup(int encGroup);

/**
 * @fn int IMP_Encoder_DestroyGroup(int encGroup)
 *
 * 销毁编码Group.
 *
 * @param[in] encGroup Group号,取值范围:[0, @ref NR_MAX_ENC_GROUPS - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 销毁Group前必须保证Group不再参与运行中的绑定链路；建议先停止相关编码通道、
 * 解绑系统链路、反注册通道，再销毁Group。
 *
 * @attention 销毁并不存在的Group，则返回失败。接口不会自动停止或销毁已注册到该Group的编码通道。
 */
int IMP_Encoder_DestroyGroup(int encGroup);

/**
 * @fn int IMP_Encoder_SetDefaultParam(IMPEncoderCHNAttr *chnAttr, IMPEncoderProfile profile, IMPEncoderRcMode rcMode, uint16_t uWidth, uint16_t uHeight, uint32_t frmRateNum, uint32_t frmRateDen, uint32_t uGopLength, uint32_t uBufSize, int iInitialQP, uint32_t uTargetBitRate);
 *
 * 设置编码默认属性
 *
 * @param[out] chnAttr 编码属性结构体
 * @param[in]  profile 编码协议
 * @param[in]  rcMode  码率控制模式
 * @param[in]  uWidth  编码图片宽度，单位pixel
 * @param[in]  uHeight 编码图片高度，单位pixel
 * @param[in]  frmRateNum 编码帧率分子
 * @param[in]  frmRateDen 编码帧率分母，必须非0
 * @param[in]  uGopLength GOP长度，单位frame
 * @param[in]  uBufSize 码流缓冲区大小，单位byte；传0时按默认策略自动计算
 * @param[in]  iInitialQP 初始化QP；JPEG/FIXQP时作为固定QP写入
 * @param[in]  uTargetBitRate 目标码率，单位kbps；JPEG/FIXQP模式不使用该值
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用时会先清零并整体覆盖chnAttr内容；如需保留既有字段，请先自行备份。
 * @remarks 仅支持JPEG/H.264/H.265，以及FIXQP/CBR/VBR/SMART/CVBR/AVBR/QVBR模式；JPEG仅支持FIXQP，QVBR仅PRJ009和PRJ010支持。
 * @remarks H.264/H.265创建通道时会再次约分帧率；如果分子为0或分母为0，创建路径会回退为25/1。
 * @remarks 码流buffer大小、GOP等字段可能在后续 IMP_Encoder_CreateChn 中继续按平台规则调整。
 *
 * @attention chnAttr不能为空，frmRateDen不能为0。
 */
int IMP_Encoder_SetDefaultParam(IMPEncoderCHNAttr *chnAttr, IMPEncoderProfile profile, IMPEncoderRcMode rcMode, uint16_t uWidth, uint16_t uHeight, uint32_t frmRateNum, uint32_t frmRateDen, uint32_t uGopLength, uint32_t uBufSize, int iInitialQP, uint32_t uTargetBitRate);

/**
 * @fn int IMP_Encoder_CreateChn(int encChn, const IMPEncoderCHNAttr *attr)
 *
 * 创建编码通道
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] attr 编码通道属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 编码通道属性由两部分组成，编码器属性和码率控制属性。
 * @remark 编码器属性首先需要选择编码协议，然后分别对各种协议对应的属性进行赋值。
 * @remark 若未通过 IMP_Encoder_SetMaxStreamCnt 预设码流缓存个数，接口对 JPEG 默认使用 1 个buffer，对非JPEG默认使用 @ref NR_MAX_ENC_CHN_STREAM 个buffer。
 * @remark attr->encAttr.bufSize 传0时由内部自动重算；对非JPEG若给定值过小接口会自动调整到可接受范围，部分SoC/配置下JPEG还可能被限制在平台允许的范围内。
 * @remark Motion Quality 相关配置当前仅对 H.265 通道有实际效果。
 * @remark QVBR 模式仅PRJ009和PRJ010支持，其他平台返回IMP_ERR_ENC_NOT_SUPPORT。
 * @remark 接口会整体拷贝 attr 内容，返回后调用方可释放或复用原始结构体。
 *
 * @attention attr 必须有效并逐字段完成初始化；encChn 必须满足
 * 0 <= encChn < NR_MAX_ENC_CHN。
 */
int IMP_Encoder_CreateChn(int encChn, const IMPEncoderCHNAttr *attr);

/**
 * @fn int IMP_Encoder_DestroyChn(int encChn)
 *
 * 销毁编码通道
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 若通道仍在接收图像，接口会先调用 IMP_Encoder_StopRecvPic；若通道仍已注册到Group，
 * 接口会继续调用 IMP_Encoder_UnRegisterChn。
 *
 * @attention 销毁并不存在的通道，则返回失败。调用前仍建议应用主动停止接收、取出并释放已获得码流、
 * 解绑系统链路，再销毁通道；销毁后未释放码流指针全部失效。
 */
int IMP_Encoder_DestroyChn(int encChn);

/**
 * @fn int IMP_Encoder_GetChnAttr(int encChn, IMPEncoderCHNAttr *const attr)
 *
 * 获取编码通道的属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] attr 编码通道属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 返回前会同步读取当前RC模式配置并整体拷贝编码通道属性。
 *
 * @attention attr 必须是有效输出指针，通道必须已经创建。
 */
int IMP_Encoder_GetChnAttr(int encChn, IMPEncoderCHNAttr *const attr);

/**
 * @fn int IMP_Encoder_RegisterChn(int encGroup, int encChn)
 *
 * 注册编码通道到Group
 *
 * @param[in] encGroup 编码Group号,取值范围: [0, @ref NR_MAX_ENC_GROUPS - 1]
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 当前实现会把通道放入Group的第一个空槽位，并增加Group注册通道计数。
 *
 * @attention 注册并不存在的通道，则返回失败。
 * @attention 调用者必须先成功调用 IMP_Encoder_CreateGroup 创建 encGroup；当前实现不显式检查Group是否已创建。
 * @attention 调用者必须保证同一编码通道未注册到其他Group，且目标Group未满；当前实现不显式检查重复注册或Group满。
 * 未满足这些前置条件时可能造成Group状态不一致。
 */
int IMP_Encoder_RegisterChn(int encGroup, int encChn);

/**
 * @fn int IMP_Encoder_UnRegisterChn(int encChn)
 *
 * 反注册编码通道到Group
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 接口主要解除通道与Group的关联并清除registered标志，不应将其视为对编码通道做完整复位或显式清空全部码流缓存。
 * @remark 建议在反注册前先停止接收图像，并通过 IMP_Encoder_Query / IMP_Encoder_GetStream / IMP_Encoder_ReleaseStream 取完或释放所有已产生码流。
 *
 * @attention 注销未创建的通道，则返回失败
 * @attention 接口假定通道已经注册到Group，且调用前应先停止接收图像；未满足这些前置条件时不应调用此接口
 */
int IMP_Encoder_UnRegisterChn(int encChn);

/**
 * @fn int IMP_Encoder_StartRecvPic(int encChn)
 *
 * 开启编码通道接收图像
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 开启编码通道接收图像后才能开始编码；重复调用接口直接返回成功。
 * @remark 接口启动前会沿绑定关系向上检查到 视频源，要求上游链路最终来自 视频源（常见形态为 视频源/OSD -> 编码器）。
 * @remark 成功启动时会重置一次 IDR 请求，并将通道切换到接收状态。
 *
 * @attention 如果通道未创建，则返回失败
 * @attention 调用前必须先将通道注册到Group并完成系统绑定；当前实现会直接使用通道的Group指针，未注册通道不应调用。
 * @attention 如果上游绑定链无法回溯到FS，则启动失败。
 */
int IMP_Encoder_StartRecvPic(int encChn);

/**
 * @fn int IMP_Encoder_StopRecvPic(int encChn)
 *
 * 停止编码通道接收图像
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 此接口并不判断当前是否已停止接收，即允许重复停止接收而不返回错误。
 * @remark 接口会先停止继续接收新图像，再尽量等待编码中的帧收尾，并在内部循环取出/释放剩余旧码流。
 * @remark 如需显式排空并切换到新的输出边界，可在停止后结合 IMP_Encoder_FlushStream 使用。
 *
 * @attention 如果通道未创建，则返回失败
 * @attention 调用前必须确保通道已经注册到Group；当前实现会直接使用通道的Group指针，未注册通道不应调用。
 */
int IMP_Encoder_StopRecvPic(int encChn);

/**
 * @fn int IMP_Encoder_Query(int encChn, IMPEncoderCHNStat *stat)
 *
 * 查询编码通道状态
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] stat 编码通道状态
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 接口只是返回当前的通道状态快照，不会主动同步或刷新硬件状态。
 *
 * @attention stat 必须是有效输出指针；通道必须已经创建。
 */
int IMP_Encoder_Query(int encChn, IMPEncoderCHNStat *stat);

/**
 * @fn int IMP_Encoder_GetStream(int encChn, IMPEncoderStream *stream, bool blockFlag)
 *
 * 获取编码的码流
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] stream 码流结构体指针，不能为NULL
 * @param[in] blockFlag 取出已就绪码流时是否阻塞等待内部信号量，0：短暂重试，1：阻塞
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 每次获取一帧码流的数据。
 * @remark 成功返回时，stream->pack指向编码器内部维护的码流包数组，调用者只读使用，不可自行释放或改写，后续必须原样传回IMP_Encoder_ReleaseStream。
 * @remark 如果用户长时间不获取码流,码流缓冲区就会满。一个编码通道如果发生码流缓冲区满,就会把后 \n
 * 面接收的图像丢掉,直到用户获取码流,从而有足够的码流缓冲可以用于编码时,才开始继续编码。建议用户   \n
 * 获取码流接口调用与释放码流的接口调用成对出现,且尽快释放码流,防止出现由于用户态获取码流,释放不   \n
 * 及时而导致的码流 缓冲区 满,停止编码。
 * @remark 对于H.264和H.265类型码流，一次调用成功获取一帧的码流，这帧码流可能包含多个包。
 * @remark 对于JPEG类型码流，一次调用成功获取一帧的码流，这帧码流通常只包含一个包，这一帧包含了JPEG图片文件的完整信息。
 * @remark 对于非JPEG类型，成功返回时还会填写 stream->refType。
 * @remark 当前实现进入取码流前会先等待通道事件计数变为正；因此仅把
 * blockFlag设为0并不保证此函数立即返回。需要超时语义时应先调用
 * IMP_Encoder_PollingStream 成功后再调用本接口取流。
 * @remark blockFlag为0时，仅在已有事件后获取内部信号量时短暂重试数次，并非完整的非阻塞拉流接口。
 *
 * 示例：
 * @code
 * int ret;
 * ret = IMP_Encoder_PollingStream(ENC_H264_CHANNEL, 1000); //Polling码流Buffer，等待可获取状态
 * if (ret < 0) {
 *     printf("Polling stream timeout\n");
 *     return -1;
 * }
 *
 * IMPEncoderStream stream;
 * ret = IMP_Encoder_GetStream(ENC_H264_CHANNEL, &stream, 1); //获取一帧码流，阻塞方式
 * if (ret < 0) {
 *     printf("Get Stream failed\n");
 *     return -1;
 * }
 *
 * int i, nr_pack = stream.packCount;
 * for (i = 0; i < nr_pack; i++) { //保存这一帧码流的每个包
 *     ret = write(stream_fd, (void *)stream.pack[i].virAddr,
 *                stream.pack[i].length);
 *     if (ret != stream.pack[i].length) {
 *         printf("stream write error:%s\n", strerror(errno));
 *         IMP_Encoder_ReleaseStream(ENC_H264_CHANNEL, &stream);
 *         return -1;
 *     }
 * }
 * IMP_Encoder_ReleaseStream(ENC_H264_CHANNEL, &stream);
 * @endcode
 *
 * @attention 调用者必须传入有效的非空stream指针；
 * @attention 调用者必须在成功获取码流后始终执行 IMP_Encoder_ReleaseStream，包括写文件或网络发送失败的错误路径；
 * @attention 如果通道未创建，则返回失败；
 */
int IMP_Encoder_GetStream(int encChn, IMPEncoderStream *stream, bool blockFlag);

/**
 * @fn int IMP_Encoder_ReleaseStream(int encChn, IMPEncoderStream *stream)
 *
 * 释放码流缓存
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] stream 码流结构体指针，不能为NULL
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 此接口应当和IMP_Encoder_GetStream配对起来使用，\n
 * 用户获取码流后必须及时释放已经获取的码流缓存，否则可能会导致码流buffer满，影响编码器编码。\n
 * 并且用户必须按先获取先释放的顺序释放已经获取的码流缓存。
 * @remark 调用时必须传回由IMP_Encoder_GetStream原样返回的stream->pack指针和对应帧信息，不可自行拼装或复制后释放。
 * @remark 接口要求传入的 stream 与先前成功获取的码流一一对应；错误的 encChn、复制/伪造的 stream 或失配的 pack 指针都会失败。
 * @remark 在编码通道反注册后，所有未释放的码流包均无效，不能再使用或者释放这部分无效的码流缓存。
 *
 * @attention 调用者必须传回与encChn对应且仍然有效的原始stream对象；
 * @attention 如果通道未创建，则返回失败；
 * @attention 释放无效、越序或已失效的码流会返回失败。
 */
int IMP_Encoder_ReleaseStream(int encChn, IMPEncoderStream *stream);

/**
 * @fn int IMP_Encoder_PollingStream(int encChn, uint32_t timeoutMsec)
 *
 * Polling码流缓存
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] timeoutMsec 超时时间，单位：ms；当前实现中0表示一直等待，不是立即返回
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 在获取码流之前可以通过此API进行Polling，当码流缓存不为空时或超时时函数返回。
 * @remark 调用成功表示当前至少有一帧码流可取；超时返回IMP_ERR_ENC_OVERTIME。
 *
 * @attention 通道必须已经创建并注册到Group。
 */
int IMP_Encoder_PollingStream(int encChn, uint32_t timeoutMsec);

/**
 * @fn int IMP_Encoder_GetFd(int encChn)
 *
 * 获取编码通道对应的设备文件句柄
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval >=0 成功, 返回设备文件描述符
 * @retval < 0 失败
 *
 * @remark 在使用IMP_Encoder_PollingStream不合适的场合，比如在同一个地方Polling多个编码channel的编码完成情况时, \n
 * 可以使用此文件句柄调用select, poll等类似函数来阻塞等待编码完成事件
 * @remark 调用此API需要通道已经存在
 *
 * @attention 返回的文件描述符由SDK持有，调用者只用于等待事件，不应关闭。
 */
int IMP_Encoder_GetFd(int encChn);

/**
 * @fn int IMP_Encoder_RequestIDR(int encChn)
 *
 * 请求IDR帧
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 在调用此API后，会在后续最近的编码帧尽快申请一次IDR编码，并非立即输出IDR。
 *
 * @attention 此API只适用于H.264和H.265编码channel；JPEG通道不要调用。
 * @attention 通道必须已经创建。建议在 IMP_Encoder_StartRecvPic 之后、
 * 通道正在接收图像时调用；当前实现只是设置一次IDR请求标志，不保证本函数返回后立即输出IDR帧。
 */
int IMP_Encoder_RequestIDR(int encChn);

/**
 * @fn int IMP_Encoder_FlushStream(int encChn)
 *
 * 清空编码器里残留的旧码流
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 接口会先请求一次IDR，再循环查询并取出/释放当时缓存中尚未读取的旧码流帧，便于后续只处理新的输出。
 *
 * @attention 通道必须已经创建；如通道中存在待取码流，还必须保持已注册到Group，否则内部Polling会失败。
 * @attention 该接口不会释放调用者已经获取但尚未归还的码流。
 */
int IMP_Encoder_FlushStream(int encChn);

/**
 * @fn int IMP_Encoder_SetMaxStreamCnt(int encChn, int nrMaxStream)
 *
 * 设置码流缓存Buffer个数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] nrMaxStream 码流Buffer数,取值范围: [1, @ref NR_MAX_ENC_CHN_STREAM]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 由于码流缓存Buffer个数在通道创建时就已经固定，因此此API需要在通道创建之前调用。
 * @remark 若通道创建之前不调用此API设置码流缓存Buffer个数，接口默认 JPEG 为1个buffer，非JPEG为 @ref NR_MAX_ENC_CHN_STREAM 个buffer。
 *
 * @attention 通道创建后再调用当前接口会返回失败
 */
int IMP_Encoder_SetMaxStreamCnt(int encChn, int nrMaxStream);

/**
 * @fn int IMP_Encoder_GetMaxStreamCnt(int encChn, int *nrMaxStream)
 *
 * 获取码流Buffer数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] nrMaxStream 码流Buffer数变量指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功时返回通道当前配置的码流Buffer个数。
 *
 * @attention nrMaxStream 必须是有效输出指针，不能为NULL。
 * @attention 通道必须已经创建；调用方必须保证 0 <= encChn < NR_MAX_ENC_CHN。
 */
int IMP_Encoder_GetMaxStreamCnt(int encChn, int *nrMaxStream);

/**
 * @fn int IMP_Encoder_SetChnCrop(int encChn, const IMPEncoderCropCfg *pstCropCfg).
 *
 * 设置编码通道裁剪属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstCropCfg 裁剪属性，必须为有效指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的裁剪功能属性，在下一个IDR或者P帧生效。
 * @remark pstCropCfg中的x/y/w/h必须为偶数，且裁剪区域必须满足x+w不超过通道宽度、y+h不超过通道高度。
 * @remark JPEG通道不属于本接口的有效使用范围；本接口仅用于H.264/H.265通道裁剪配置。
 *
 * @attention 当前实现会先解引用pstCropCfg，调用者必须保证非NULL。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnCrop(int encChn, const IMPEncoderCropCfg *pstCropCfg);

/**
 * @fn int IMP_Encoder_GetChnCrop(int encChn, IMPEncoderCropCfg *pstCropCfg).
 *
 * 获取编码通道裁剪属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstCropCfg 裁剪属性，必须为有效输出指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的裁剪功能属性，调用此API需要通道已经存在。
 * @remark JPEG通道不属于本接口的有效查询范围；本接口仅用于H.264/H.265通道裁剪配置查询。
 *
 * @attention 当前实现会直接清零pstCropCfg，调用者必须保证非NULL。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnCrop(int encChn, IMPEncoderCropCfg *pstCropCfg);

/**
 * @fn int IMP_Encoder_SetChnAttrRcMode(int encChn, const IMPEncoderAttrRcMode *pstRcModeCfg).
 *
 * 设置码率控制模式属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstRcModeCfg 码率控制模式属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的码率控制模式属性，下一个IDR生效,调用此API需要通道已经存在。
 * @remark 该接口按 pstRcModeCfg->rcMode 整体覆盖当前RC模式参数；只改个别字段时建议先Get、
 * 修改对应union成员后再Set，避免未初始化字段覆盖当前配置。
 *
 * @attention pstRcModeCfg 不能为空，且 rcMode 仅支持 fixqp/cbr/vbr/avbr/cvbr/smart/qvbr；union成员必须与通道编码类型匹配。
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention 此API可以动态设置码率控制所有参数
 */
int IMP_Encoder_SetChnAttrRcMode(int encChn, const IMPEncoderAttrRcMode *pstRcModeCfg);

/**
 * @fn int IMP_Encoder_GetChnAttrRcMode(int encChn, IMPEncoderAttrRcMode *pstRcModeCfg).
 *
 * 获取码率控制模式属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstRcModeCfg 码率控制模式属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的码率控制模式属性，调用此API需要通道已经存在。
 *
 * @attention pstRcModeCfg 必须是有效输出指针。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnAttrRcMode(int encChn, IMPEncoderAttrRcMode *pstRcModeCfg);

/**
 * @fn int IMP_Encoder_GetChnEncType(int encChn, IMPPayloadType *payLoadType)
 *
 * 获取图像编码协议类型
 *
 * @param[in] encChn 编码通道号, 取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] payLoadType 返回获取图像编码协议类型
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建, 则返回失败
 *
 * @attention payLoadType 必须是有效输出指针。
 */
int IMP_Encoder_GetChnEncType(int encChn, IMPPayloadType *payLoadType);

/**
 * @fn int IMP_Encoder_SetChnFrmRate(int encChn, const IMPEncoderFrmRate *pstFps)
 *
 * 动态设置帧率控制属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstFps 帧率控制属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会重新设置编码器帧率属性，帧率属性在下一个GOP生效，最大延时1秒钟生效，调用此API需要通道已经存在。
 * @remark 通过 IMP_ISP_Tuning_SetSensorFPS() 动态调整 Sensor 帧率时，
 * 应同时调用本接口协调编码器输出帧率，并通过
 * IMP_FrameSource_GetChnAttr() 回读 FrameSource 实际输出帧率。
 * @remark 当前实现会复制入参并约分后保存；不会保存pstFps指针，调用返回后可释放或复用该结构体。
 *
 * @attention pstFps 不能为空，且 frmRateNum 和 frmRateDen 均不能为0。
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention 此API可动态调用
 */
int IMP_Encoder_SetChnFrmRate(int encChn, const IMPEncoderFrmRate *pstFps);

/**
 * @fn int IMP_Encoder_GetChnFrmRate(int encChn, IMPEncoderFrmRate *pstFps)
 *
 * 获取帧率控制属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstFps 帧率控制属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的帧率控制属性，调用此API需要通道已经存在。
 *
 * @attention pstFps 必须是有效输出指针。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnFrmRate(int encChn, IMPEncoderFrmRate *pstFps);

/**
 * @fn int IMP_Encoder_SetChnBitRate(int encChn, int iTargetBitRate, int iMaxBitRate)
 *
 * 动态设置码率控制属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] iTargetBitRate 目标码率，单位是:"kbit/s"，必须大于0。
 * @param[in] iMaxBitRate 最大码率，单位是:"kbit/s"，必须大于0。
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API会重新设置编码器码率属性，码率属性在下一个GOP生效，最大延时1秒钟生效，调用此API需要通道已经存在。
 *
 * @attention 此API无法设置CVBR的长期码率；CBR模式下仅iTargetBitRate有效，其余模式下仅iMaxBitRate有效
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention 此API可动态调用
 */
int IMP_Encoder_SetChnBitRate(int encChn, int iTargetBitRate, int iMaxBitRate);

/**
 * @fn int IMP_Encoder_SetChnQpBounds(int encChn, int iMinQP, int iMaxQP);
 *
 * 动态设置码率控制属性MaxQP和MinQP
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] iMinQP iMinQP值,取值范围: [1, 51]
 * @param[in] iMaxQP iMaxQP值,取值范围: [1, 51]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API会重新设置编码QP范围。
 *          调用此API需要通道已经存在。
 *
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention 必须满足 1 <= iMinQP <= iMaxQP；FIXQP模式和JPEG通道调用会返回失败。
 * @attention 此API可动态调用
 */
int IMP_Encoder_SetChnQpBounds(int encChn, int iMinQP, int iMaxQP);

/**
 * @fn int IMP_Encoder_SetChnQpBoundsPerFrame(int encChn, int iMinQP_I, int iMaxQP_I, int iMinQP_P, int iMaxQP_P)
 *
 * 动态设置码率控制属性I帧和P帧的MaxQP和MinQP
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] iMinQP_I I帧MinQP值,取值范围: [1, 51]
 * @param[in] iMaxQP_I I帧MaxQP值,取值范围: [1, 51]
 * @param[in] iMinQP_P P帧MinQP值,取值范围: [1, 51]
 * @param[in] iMaxQP_P P帧MaxQP值,取值范围: [1, 51]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API会重新设置编码QP范围。
 *          调用此API需要通道已经存在。
 *
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention 必须满足 iMinQP_I <= iMaxQP_I 且 iMinQP_P <= iMaxQP_P；FIXQP模式下要求I帧和P帧各自的MinQP与MaxQP相等。
 * @attention 此API可动态调用
 */
int IMP_Encoder_SetChnQpBoundsPerFrame(int encChn, int iMinQP_I, int iMaxQP_I, int iMinQP_P, int iMaxQP_P);

/**
 * @fn int IMP_Encoder_SetChnMaxPictureSize(int encChn, uint32_t MaxPictureSize_I, uint32_t MaxPictureSize_P)
 *
 * 动态配置I帧和P帧的MaxPictureSize
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] MaxPictureSize_I 最大I帧Size，单位："Kbits"
 * @param[in] MaxPictureSize_P 最大P帧Size，单位："Kbits"
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 此API需要在通道创建之后调用。
 * @remarks MaxPictureSize_I和MaxPictureSize_P必须大于0，单位为Kbits。
 *
 * @attention 此API只适用于H.264和H.265编码channel
 * @attention JPEG通道调用会返回失败。
 * @attention 此API可动态调用
 */
int IMP_Encoder_SetChnMaxPictureSize(int encChn, uint32_t MaxPictureSize_I, uint32_t MaxPictureSize_P);

/**
 * @fn int IMP_Encoder_SetChnROI(int encChn, const IMPEncoderROIAttr *pstVencRoiAttr)
 *
 * 设置通道ROI属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencRoiAttr ROI属性参数，必须为有效指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的ROI属性，调用此API需要通道已经存在。
 * @remark ROI共有16个固定槽位，矩形坐标与宽高按16x16宏块粒度生效。
 * @remark 矩形两个点会先排序再除以16转换为宏块坐标。
 * @remark 接口逐槽位把配置下发到编码库，不保存pstVencRoiAttr指针；调用返回后调用方可释放或复用该结构体。
 *
 * @attention pstVencRoiAttr不能为空；JPEG通道调用返回失败。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnROI(int encChn, const IMPEncoderROIAttr *pstVencRoiAttr);

/**
 * @fn int IMP_Encoder_GetChnROI(int encChn, IMPEncoderROIAttr *pstVencRoiAttr)
 *
 * 获取通道ROI属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstVencRoiAttr ROI属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的ROI属性，调用此API需要通道已经存在。
 * @remark 返回的ROI矩形坐标为编码器内部按16x16宏块粒度量化后的结果。
 *
 * @attention pstVencRoiAttr必须是有效输出指针；JPEG通道调用返回失败。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnROI(int encChn, IMPEncoderROIAttr *pstVencRoiAttr);

/**
 * @fn int IMP_Encoder_SetChnMapRoi(int encChn, IMPEncoderMapRoiCfg *pstVencMapRoiCfg, IMPEncoderMappingList *list)
 *
 * 设置通道Map ROI属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencMapRoiCfg Map ROI属性参数，必须为有效指针
 * @param[in] list 算法输出映射表；仅IMP_MAPPINGTYPE_DEVIOUS时使用
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的Map ROI属性，调用此API需要通道已经存在。
 * @remark pstVencMapRoiCfg->map不能为空；type仅支持IMP_MAPPINGTYPE_DIRECT和IMP_MAPPINGTYPE_DEVIOUS。
 * @remark 当type为IMP_MAPPINGTYPE_DEVIOUS时，会结合list->mapdata进行间接映射转换，且当前实现会原地改写pstVencMapRoiCfg->map内容。
 * @remark 调用期间 pstVencMapRoiCfg->map 必须保持有效，函数返回前调用者不得释放或复用该缓冲区。
 *
 * @attention 当前实现会先解引用pstVencMapRoiCfg，调用者必须保证非NULL；间接映射时list和list->mapdata必须有效。
 * @attention 间接映射时list->length不应超过NR_MAX_MAPPING_CATEGORY，map中的类别索引应小于NR_MAX_MAPPING_CATEGORY；
 * PRJ007/PRJ008/PRJ009/PRJ010平台的NR_MAX_MAPPING_CATEGORY为16，调用方必须避免传入等于边界的类别索引。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnMapRoi(int encChn, IMPEncoderMapRoiCfg *pstVencMapRoiCfg, IMPEncoderMappingList *list);

/**
 * @fn int IMP_Encoder_SetChnQpgAIEnable(int encChn, int enable)
 *
 * 设置通道Qpg AI使能
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] enable AI功能使能开关
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 开启该功能会额外占用rmem内存，详见内存计算表格
 * @remark 必须在通道创建之前调用该接口，该功能默认关闭
 * @remark 必须调用该接口使能后，IMP_Encoder_SetChnQpgAI才能生效
 * @remark enable按布尔值处理，非0会被收敛为1。
 *
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnQpgAIEnable(int encChn, int enable);

/**
 * @fn int IMP_Encoder_SetChnQpgAI(int encChn, IMPEncoderQpgAICfg *pstVencQpgAICfg)
 *
 * 设置通道Qpg AI属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencQpgAICfg AI属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的Qpg AI属性，调用此API需要通道已经存在。
 * @remark 必须先在通道创建前调用IMP_Encoder_SetChnQpgAIEnable使能；否则返回失败。
 * @remark 调用期间 pstVencQpgAICfg->map 必须保持有效，函数返回前调用者不得释放或复用该缓冲区。
 *
 * @attention pstVencQpgAICfg不能为空，pstVencQpgAICfg->map也必须指向有效数据；JPEG通道调用返回失败。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnQpgAI(int encChn, IMPEncoderQpgAICfg *pstVencQpgAICfg);

/**
 * @fn int IMP_Encoder_SetGOPSize(int encChn, const IMPEncoderGOPSizeCfg *pstGOPSizeCfg)
 *
 * 设置通道GOP属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstGOPSizeCfg GOP属性参数，必须为有效指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的GOPSize属性，调用此API需要通道已经存在。
 * @remark gopsize必须大于0；当前实现先暂存请求，编码线程后续按输出帧率换算并生效。
 *
 * @attention 当前实现会先解引用pstGOPSizeCfg，调用者必须保证非NULL。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetGOPSize(int encChn, const IMPEncoderGOPSizeCfg *pstGOPSizeCfg);

/**
 * @fn int IMP_Encoder_GetGOPSize(int encChn, IMPEncoderGOPSizeCfg *pstGOPSizeCfg)
 *
 * 获取通道GOP属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstGOPSizeCfg GOPSize属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的GOPSize属性，调用此API需要通道已经存在。
 *
 * @attention pstGOPSizeCfg必须是有效输出指针；JPEG通道不属于此接口的有效查询范围。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetGOPSize(int encChn, IMPEncoderGOPSizeCfg *pstGOPSizeCfg);

/**
 * @fn int IMP_Encoder_SetChnFrmUsedMode(int encChn, const IMPEncoderAttrFrmUsed *pfrmUsedAttr)
 *
 * 设置通道输入帧使用模式属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pfrmUsedAttr 输入帧使用模式属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道的输入帧使用模式属性，调用此API需要通道已经存在。
 * @remark 接口会保存调用者传入的结构体；重复/丢帧模式下frmUsedTimes应大于0。
 *
 * @attention pfrmUsedAttr不能为空，frmUsedMode必须取EncFrmUsedMode中的有效值。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnFrmUsedMode(int encChn, const IMPEncoderAttrFrmUsed *pfrmUsedAttr);

/**
 * @fn int IMP_Encoder_GetChnFrmUsedMode(int encChn, IMPEncoderAttrFrmUsed *pfrmUsedAttr)
 *
 * 获取通道输入帧使用模式属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pfrmUsedAttr 输入帧使用模式属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道的输入帧使用模式属性，调用此API需要通道已经存在。
 *
 * @attention pfrmUsedAttr必须是有效输出指针。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnFrmUsedMode(int encChn, IMPEncoderAttrFrmUsed *pfrmUsedAttr);

/**
 * @fn int IMP_Encoder_SetChnHSkip(int encChn, const IMPEncoderAttrHSkip *phSkipAttr)
 *
 * 设置通道高级跳帧属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] phSkipAttr 高级跳帧属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道高级跳帧属性，调用此API需要通道已经存在。
 * @remark 若创建通道时设置的高级跳帧类型是 IMP_Encoder_STYPE_N1X 到 IMP_Encoder_STYPE_N2X 中的一个,
 * 此API设置跳帧类型只能为 IMP_Encoder_STYPE_N1X 或 IMP_Encoder_STYPE_N2X 中的任意一个
 * @remark 若创建通道时设置的高级跳帧类型是 IMP_Encoder_STYPE_N4X 到 IMP_Encoder_STYPE_H1M_TRUE 中的一个,
 * 则可以设置为任意一个高级跳帧类型
 *
 * @attention phSkipAttr不能为空；skipType不能超过通道创建时attrHSkip.maxHSkipType对齐后的能力上限。
 * @attention JPEG通道调用当前实现不会配置编码库，调用者不应使用。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnHSkip(int encChn, const IMPEncoderAttrHSkip *phSkipAttr);

/**
 * @fn int IMP_Encoder_GetChnHSkip(int encChn, IMPEncoderAttrHSkip *phSkipAttr)
 *
 * 获取通道高级跳帧属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] phSkipAttr 高级跳帧属性参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会获取通道高级跳帧属性，调用此API需要通道已经存在。
 *
 * @attention phSkipAttr必须是有效输出指针；JPEG通道不属于本接口的有效查询范围。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetChnHSkip(int encChn, IMPEncoderAttrHSkip *phSkipAttr);

/**
 * @fn int IMP_Encoder_SetChnHSkipBlackEnhance(int encChn, const int bBlackEnhance)
 *
 * 设置通道高级跳帧中bBlackEnhance属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] bBlackEnhance 逻辑值，对应IMPEncoderAttrHSkip中bBlackEnhance值
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API会设置通道高级跳帧中bBlackEnhance属性，调用此API需要通道已经存在。
 * @remark bBlackEnhance按布尔值处理，非0会被收敛为1。
 *
 * @attention JPEG通道调用当前实现不会配置编码库，调用者不应使用。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_SetChnHSkipBlackEnhance(int encChn, const int bBlackEnhance);

/**
 * @fn int IMP_Encoder_InsertUserData(int encChn, void *userData, uint32_t userDataLen)
 *
 * 插入用户数据
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] userData 用户数据指针
 * @param[in] userDataLen 用户数据长度, 取值范围:(0, 1024],单位：byte
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 调用此API需要通道已经存在
 * @remark 如果通道未创建,则返回失败
 * @remark 如果userData为空或userDataLen为0,则返回失败
 * @remark 插入用户数据,只支持H.264和H.265编码协议
 * @remark 必须在创建通道时通过encAttr.userData.maxUserDataCnt和maxUserDataSize预留用户数据缓存；
 * maxUserDataCnt当前会被限制到[0, @ref NR_MAX_ENC_CHN_USERDATACNT]，maxUserDataSize会被限制到[16, @ref NR_MAX_ENC_CHN_USERDATASIZE]。
 * @remark 若缓存块已满会返回IMP_ERR_ENC_BUF_FULL；若userDataLen超过创建时预留的单块payload容量会返回失败。
 * @remark 每段用户数据以SEI包的形式被插入到最新的图像码流包之前。在某段用户数据包被编码发送之后,
 * 通道内缓存这段用户数据的内存空间被清零,用于存放新的用户数据
 * @remark 当前实现会在调用时把userData内容复制到SDK内部缓存，成功返回后调用者可释放或复用userData缓冲。
 *
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_InsertUserData(int encChn, void *userData, uint32_t userDataLen);

/**
 * @fn int IMP_Encoder_SetIvpuBsSize(uint32_t ivpuBsSize)
 *
 * 设置ivpu码流buffer的大小
 *
 * @param[in] ivpuBsSize ivpu码流buffer的大小
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该接口可以设置H.264、H.265码流buffer大小
 *
 * @attention 调用此函数必须在IMP_System_Init之前
 * @attention ivpuBsSize必须大于0。
 * @attention 开启分块编码后，内存分配由分块编码属性决定，该接口设置失效
 */
int IMP_Encoder_SetIvpuBsSize(uint32_t ivpuBsSize);

/**
 * @fn int IMP_Encoder_SetJpegBsSize(uint32_t jpegBsSize)
 *
 * 设置jpeg码流buffer的大小
 *
 * @param[in] jpegBsSize jpeg码流buffer的大小
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该接口可以设置jpeg码流buffer大小
 *
 * @attention 调用此函数必须在IMP_System_Init之前
 * @attention jpegBsSize必须大于0。
 */
int IMP_Encoder_SetJpegBsSize(uint32_t jpegBsSize);

/**
 * @fn int IMP_Encoder_SetSuperFrameCfg(int encChn, const IMPEncoderSuperFrmCfg *pstSuperFrmParam)
 *
 * 设置编码超大帧配置
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstSuperFrmParam 编码超大帧配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark pstSuperFrmParam不能为空。
 * @remark 当前实现会把superIFrmBitsThr限制到不超过通道码流buffer扣除内部开销后的bit容量。
 *
 * @attention 调用者必须保证通道已经创建；当前实现不显式检查通道创建状态。
 * @attention JPEG通道不属于此接口的有效使用范围。
 * @attention 此API只适用于H.264和H.265编码channel，直通模式下不能使用
 */
int IMP_Encoder_SetSuperFrameCfg(int encChn, const IMPEncoderSuperFrmCfg *pstSuperFrmParam);

/**
 * @fn int IMP_Encoder_GetSuperFrameCfg(int encChn, IMPEncoderSuperFrmCfg *pstSuperFrmParam)
 *
 * 获取编码超大帧配置
 *
 * @param[in] encChn 编码通道号, 取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstSuperFrmParam 返回编码超大帧配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark pstSuperFrmParam必须是有效输出指针。
 *
 * @attention 调用者必须保证通道已经创建；当前实现不显式检查通道创建状态。
 * @attention JPEG通道不属于此接口的有效查询范围。
 * @attention 此API只适用于H.264和H.265编码channel
 */
int IMP_Encoder_GetSuperFrameCfg(int encChn, IMPEncoderSuperFrmCfg *pstSuperFrmParam);

/**
 * @fn int IMP_Encoder_SetH264TransCfg(int encChn, const IMPEncoderH264TransCfg *pstH264TransCfg)
 *
 * 设置 H.264 协议编码通道的色度量化属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH264TransCfg H.264 协议编码通道的色度量化属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建,则返回失败
 * @remark 此API只适用于H.264
 * @remark 建议在创建编码channel之后，startRecvPic之前调用, 设置时先GetH264TransCfg，然后再SetH264TransCfg
 *
 * @attention pstH264TransCfg 必须有效；调用者必须保证通道已经创建，当前实现不显式检查通道创建状态。
 * @attention 非H.264通道不属于此接口的有效使用范围，不会产生H.264配置效果。
 */
int IMP_Encoder_SetH264TransCfg(int encChn, const IMPEncoderH264TransCfg *pstH264TransCfg);

/**
 * @fn int IMP_Encoder_GetH264TransCfg(int encChn, IMPEncoderH264TransCfg *pstH264TransCfg)
 *
 * 获取 H.264 协议编码通道的色度量化属性
 *
 * @param[in] encChn 编码通道号, 取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH264TransCfg 返回H.264 协议编码通道的色度量化属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建, 则返回失败
 * @remark 此API只适用于H.264
 *
 * @attention pstH264TransCfg 必须是有效输出指针；调用者必须保证通道已经创建，当前实现不显式检查通道创建状态。
 * @attention 非H.264通道不属于此接口的有效查询范围，不会返回有效H.264配置。
 */
int IMP_Encoder_GetH264TransCfg(int encChn, IMPEncoderH264TransCfg *pstH264TransCfg);

/**
 * @fn int IMP_Encoder_SetH265TransCfg(int encChn, const IMPEncoderH265TransCfg *pstH265TransCfg)
 *
 * 设置 H.265 协议编码通道的色度量化属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH265TransCfg H.265 协议编码通道的色度量化属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建,则返回失败
 * @remark 此API只适用于H.265
 * @remark 建议在创建编码channel之后，startRecvPic之前调用, 设置时先GetH265TransCfg，然后再SetH265TransCfg
 *
 * @attention pstH265TransCfg 必须有效；调用者必须保证通道已经创建，当前实现不显式检查通道创建状态。
 * @attention 非H.265通道不属于此接口的有效使用范围，不会产生H.265配置效果。
 */
int IMP_Encoder_SetH265TransCfg(int encChn, const IMPEncoderH265TransCfg *pstH265TransCfg);

/**
 * @fn int IMP_Encoder_GetH265TransCfg(int encChn, IMPEncoderH265TransCfg *pstH265TransCfg)
 *
 * 获取 H.265 协议编码通道的色度量化属性
 *
 * @param[in] encChn 编码通道号, 取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH265TransCfg 返回H.265 协议编码通道的色度量化属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建, 则返回失败
 * @remark 此API只适用于H.265
 *
 * @attention pstH265TransCfg 必须是有效输出指针；调用者必须保证通道已经创建，当前实现不显式检查通道创建状态。
 * @attention 非H.265通道不属于此接口的有效查询范围，不会返回有效H.265配置。
 */
int IMP_Encoder_GetH265TransCfg(int encChn, IMPEncoderH265TransCfg *pstH265TransCfg);

/**
 * @fn int IMP_Encoder_SetQpgMode(int encChn, const IMPEncoderQpgMode *pstQpgMode)
 *
 * 设置宏块级编码模式
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstQpgMode 宏块级编码模式
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建,则返回失败。
 * @remark 该接口支持H.264和H.265通道；JPEG通道不属于此接口的有效使用范围。
 *
 * @attention pstQpgMode 必须有效，取值应为ENC_MBQP_AUTO到ENC_MBQP_TEXT_ROWRC之间的有效枚举。
 */
int IMP_Encoder_SetQpgMode(int encChn, const IMPEncoderQpgMode *pstQpgMode);

/**
 * @fn int IMP_Encoder_GetQpgMode(int encChn, IMPEncoderQpgMode *pstQpgMode)
 *
 * 获取宏块级编码模式
 *
 * @param[in] encChn 编码通道号, 取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstQpgMode 返回宏块级编码模式
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建, 则返回失败。
 * @remark 该接口支持H.264和H.265通道；JPEG通道不属于此接口的有效查询范围。
 *
 * @attention pstQpgMode 必须是有效输出指针。
 */
int IMP_Encoder_GetQpgMode(int encChn, IMPEncoderQpgMode *pstQpgMode);

/**
 * @fn int IMP_Encoder_SetSrdCfg(int encChn, const IMPEncoderSrdCfg *pstSrdCfg)
 *
 * 设置SRD功能配置
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstSrdCfg SRD配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建,则返回失败
 * @remark 目前仅H.265支持该功能
 *
 * @attention pstSrdCfg 必须有效；H.264/JPEG通道调用会返回失败。
 */
int IMP_Encoder_SetSrdCfg(int encChn, const IMPEncoderSrdCfg *pstSrdCfg);

/**
 * @fn int IMP_Encoder_GetSrdCfg(int encChn, IMPEncoderSrdCfg *pstSrdCfg)
 *
 * 获取SRD功能配置
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstSrdCfg 返回SRD配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 如果通道未创建,则返回失败
 * @remark 目前仅H.265支持该功能
 *
 * @attention pstSrdCfg 必须是有效输出指针；H.264/JPEG通道调用会返回失败。
 */
int IMP_Encoder_GetSrdCfg(int encChn, IMPEncoderSrdCfg *pstSrdCfg);

/**
 * @fn int IMP_Encoder_SetJpegQp(int encChn, int jpegQp)
 *
 * 动态设置JpegQp
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] jpegQp jpeg量化Qp值
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 此API必须在通道创建之后调用，且仅适用于JPEG编码通道。
 * @remarks jpegQp取值范围为[0, 98]。
 *
 * @attention encChn 必须满足 0 <= encChn < NR_MAX_ENC_CHN。
 */
int IMP_Encoder_SetJpegQp(int encChn, int jpegQp);

/**
 * @fn int IMP_Encoder_GetJpegQp(int encChn, int *jpegQp)
 *
 * 获取JpegQp
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] jpegQp 返回jpeg量化Qp值
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 此API必须在通道创建之后调用，且仅适用于JPEG编码通道。
 *
 * @attention jpegQp 必须是有效输出指针；当前实现会直接写入。
 */
int IMP_Encoder_GetJpegQp(int encChn, int *jpegQp);

/**
 * @fn int IMP_Encoder_SetPool(int chnNum, int poolID);
 *
 * 将编码通道绑定到内存池。
 *
 * @param[in] chnNum        通道编号
 * @param[in] poolID        内存池编号
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 将编码通道绑定到指定MemPool后，后续内存优先从该MemPool分配；未绑定时从rmem分配。
 *
 * @attention 通道ID必须大于等于0且小于32。
 */
int IMP_Encoder_SetPool(int chnNum, int poolID);

/**
 * @fn int IMP_Encoder_GetPool(int chnNum);
 *
 * 通过channel ID 获取poolID
 *
 * @param[in] chnNum       通道编号
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 通过通道ID获取内存池ID
 *
 * @attention 调用前应先通过 @ref IMP_Encoder_SetPool 绑定通道和内存池；未绑定时返回失败。
 */
int IMP_Encoder_GetPool(int chnNum);

/**
 * @fn int IMP_Encoder_SetRdBufShare(int encChn, int bEnable)
 *
 * 设置编码通道参考和重建buf的共享
 *
 * @param[in] encChn       通道编号
 * @param[in] bEnable      是否使能
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API可设置编码通道参考和重建buf的共享，必须在创建通道之前调用。
 *
 * @attention 默认开启BufShare功能，可以调用该接口关闭。
 */
int IMP_Encoder_SetRdBufShare(int encChn, int bEnable);

/**
 * @fn int IMP_Encoder_SetMultiSectionMode(int mode, int size, int cnt)
 *
 * 设置分块编码功能
 *
 * @param[in] mode       设置分块编码模式
 * @param[in] size       设置分块编码每块码流buffer大小，单位KByte
 * @param[in] cnt        设置分块编码码流buffer个数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 必须在IMP_System_Init之前调用。
 * @remarks 接口只保留关闭(mode=0)和开启(mode=1)两种状态，传入非0的mode会被收敛为1。
 * @remarks 接口内部固定使用2个分块buffer，cnt小于2时会被提升到2，其它取值也会被收敛到2。
 *
 * @attention 默认开启分块编码功能
 * @attention 该接口仅适用于H.264/H.265
 */
int IMP_Encoder_SetMultiSectionMode(int mode, int size, int cnt);

/**
 * @fn void *IMP_Encoder_VbmAlloc(uint32_t size, uint32_t align);
 *
 * 申请一块size大小，align对齐的物理地址连续内存
 *
 * @param[in] size       内存大小
 * @param[in] align      内存对齐
 *
 * @retval  非NULL       成功
 * @retval  NULL         失败
 *
 * @remarks 成功时返回可直接访问的连续内存虚拟地址，失败时返回NULL。
 *
 * @attention 返回的地址必须通过 @ref IMP_Encoder_VbmFree 释放；align 应为有效的非0对齐值。
 */
void *IMP_Encoder_VbmAlloc(uint32_t size, uint32_t align);

/**
 * @fn void IMP_Encoder_VbmFree(void *vaddr);
 *
 * 释放一块vaddr的物理地址连续内存
 *
 * @param[in] vaddr     物理地址连续内存地址
 *
 * @retval 无返回值
 *
 * @remarks 释放由 @ref IMP_Encoder_VbmAlloc 返回的连续内存。
 *
 * @attention 只能传入原始分配返回的地址；传入NULL时不执行释放。
 */
void IMP_Encoder_VbmFree(void *vaddr);

/**
 * @fn intptr_t IMP_Encoder_VbmV2P(intptr_t vaddr);
 *
 * 通过物理地址连续内存虚拟地址获取物理地址
 *
 * @param[in] vaddr  物理地址连续内存虚拟地址
 *
 * @retval  非0      成功
 * @retval  0        失败
 *
 * @remarks 将SDK已映射的连续内存虚拟地址转换为物理地址。
 *
 * @attention 仅用于SDK管理或已映射的连续内存地址；不要对普通用户态地址调用。
 */
intptr_t IMP_Encoder_VbmV2P(intptr_t vaddr);

/**
 * @fn intptr_t IMP_Encoder_VbmP2V(intptr_t paddr);
 *
 * 通过物理地址连续内存物理地址获取虚拟地址
 *
 * @param[in] paddr  物理地址连续内存物理地址
 *
 * @retval  非0      成功
 * @retval  0        失败
 *
 * @remarks 将SDK已映射的连续内存物理地址转换为虚拟地址。
 *
 * @attention 仅用于SDK管理或已映射的连续内存地址；不要对未知物理地址调用。
 */
intptr_t IMP_Encoder_VbmP2V(intptr_t paddr);

/**
 * @fn int IMP_Encoder_YuvInit(void **h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);
 *
 * 编码yuv初始化
 *
 * @param[out] h       返回编码yuv初始化句柄
 * @param[in] inWidth  编码宽
 * @param[in] inHeight 编码高
 * @param[in] encIn    编码属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 创建一个独立的H.264/H.265 YUV编码上下文，并通过 h 返回编码句柄。
 * @remarks 当前辅助接口固定使用NV12输入，宽度需16对齐，高度需2对齐。
 * @remarks 仅支持 encIn->type 为PT_H264或PT_H265；encIn->maxGop 必须大于0。
 * @remarks QVBR模式仅PRJ009和PRJ010支持，其他平台返回IMP_ERR_ENC_NOT_SUPPORT。
 *
 * @attention h 和 encIn 必须非NULL。
 * @attention 编码结束后需通过 IMP_Encoder_YuvExit 释放该句柄；调用失败时不要使用 *h。
 */
int IMP_Encoder_YuvInit(void **h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);

/**
 * @fn int IMP_Encoder_YuvEncode(void *h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);
 *
 * 编码yuv
 *
 * @param[in] h			由 IMP_Encoder_YuvInit 返回的编码上下文
 * @param[in] frame		输入帧信息；frame.virAddr 必须指向连续的NV12帧缓冲，宽高需与初始化时一致
 * @param[in,out] encOut 由调用者提供的输出缓冲和容量；成功返回后 encOut->outLen 会被改写为实际编码 byte 数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 编码结果会直接写入 encOut->outAddr，因此调用前需先分配好足够大的码流缓冲区。
 * @remarks 输入帧尺寸必须与 IMP_Encoder_YuvInit 传入的宽高完全一致。
 * @remarks 当前实现会对输入NV12帧执行cache flush；输入帧缓冲在调用期间必须保持有效。
 *
 * @attention 仅可使用 IMP_Encoder_YuvInit 返回的有效句柄；encOut 和 encOut->outAddr 必须有效。
 * @attention 接口返回后 encOut->outLen 含义会变成实际输出长度，不能再当作旧容量继续复用。
 */
int IMP_Encoder_YuvEncode(void *h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);

/**
 * @fn int IMP_Encoder_YuvExit(void *h);
 *
 * 编码yuv反初始化
 *
 * @param[in] h			编码yuv初始化句柄
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 销毁由 IMP_Encoder_YuvInit 创建的独立YUV编码上下文。
 *
 * @attention h 必须是 IMP_Encoder_YuvInit 成功返回的有效句柄；调用成功后该句柄立即失效，不能重复Exit或继续Encode。
 */
int IMP_Encoder_YuvExit(void *h);

/**
 * @fn int IMP_Encoder_InputJpege(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);
 *
 * 外部输入NV12编码JPEG
 *
 * @param[in] src 源NV12图像地址
 * @param[in] dst 由调用者提供的JPEG码流输出缓冲区
 * @param[in] src_w 输入图像宽度
 * @param[in] src_h 输入图像高度
 * @param[in] q 请求的JPEG质量参数
 * @param[out] stream_length 返回JPEG码流长度，单位：byte
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 当前辅助接口仅支持NV12输入；宽度需16对齐，高度需2对齐。
 * @remarks q小于0时当前实现按10处理，q大于100时按98处理；其它值原样传入编码器。
 * @remarks 如果JPEG输出buffer不足，当前实现会自动提高QP重试；QP超过98时会触发assert，调用前应按图像尺寸预留足够输出空间，必要时先调用 IMP_Encoder_SetJpegBsSize。
 *
 * @attention src、dst 和 stream_length 都必须为有效非NULL指针。
 * @attention 调用前需确保 dst 具备足够的码流输出空间，src 在调用期间保持有效。
 */
int IMP_Encoder_InputJpege(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);

/**
 * @fn int IMP_Encoder_MultiProcessInit(void);
 *
 * 多进程编码初始化
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 启动供子进程编码辅助接口使用的IPC工作线程。
 * @remarks 使用多进程编码时，主进程必须在 IMP_System_Init 之前调用此API。
 * @remarks 当前实现创建4个IPC工作线程；任一线程创建失败会返回失败。
 *
 * @attention 该接口只需在主进程调用一次，且必须早于所有 _Ex 辅助接口。
 */
int IMP_Encoder_MultiProcessInit(void);

/**
 * @fn void IMP_Encoder_MultiProcessExit(void);
 *
 * 多进程编码反初始化
 *
 * @retval 无返回值
 *
 * @remarks 停止由 IMP_Encoder_MultiProcessInit 创建的IPC工作线程。
 * @remarks 使用多进程编码时，主进程退出前应调用此API。
 *
 * @attention 必须先停止所有子进程编码操作，再关闭这些辅助线程；否则子进程 _Ex 调用可能永久等待IPC响应。
 */
void IMP_Encoder_MultiProcessExit(void);

/**
 * @fn void *IMP_Encoder_VbmAlloc_Ex(uint32_t size, uint32_t align);
 *
 * 子进程申请一块按align对齐的物理地址连续内存
 *
 * @param[in] size        内存大小，单位：byte
 * @param[in] align       内存对齐，单位：byte
 *
 * @retval  非NULL 成功
 * @retval  NULL   失败
 *
 * @remarks 子进程通过编码IPC服务向主进程申请一块物理连续内存，并在当前进程返回可访问的虚拟地址。
 *
 * @attention 主进程必须已经调用 IMP_Encoder_MultiProcessInit。
 * @attention 返回的地址必须通过 IMP_Encoder_VbmFree_Ex 释放；align 应为有效的非0对齐值。
 */
void *IMP_Encoder_VbmAlloc_Ex(uint32_t size, uint32_t align);

/**
 * @fn void IMP_Encoder_VbmFree_Ex(void *vaddr);
 *
 * 子进程按虚拟地址释放物理地址连续内存
 *
 * @param[in] vaddr        物理地址连续内存虚拟地址
 *
 * @retval 无返回值
 *
 * @remarks 释放此前通过 IMP_Encoder_VbmAlloc_Ex 申请的物理连续内存。
 *
 * @attention 必须传入 IMP_Encoder_VbmAlloc_Ex 返回的原始指针；传入NULL当前实现不执行释放。
 */
void IMP_Encoder_VbmFree_Ex(void *vaddr);

/**
 * @fn int IMP_Encoder_YuvInit_Ex(int *h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);
 *
 * 次进程编码yuv初始化.
 *
 * @param[out] h       返回编码yuv初始化句柄序号
 * @param[in] inWidth  编码宽
 * @param[in] inHeight 编码高
 * @param[in] encIn    编码属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 这是 IMP_Encoder_YuvInit 的子进程版本，返回的 h 是由主进程维护的IPC句柄编号。
 * @remarks 仍然遵循与 IMP_Encoder_YuvInit 相同的NV12输入和宽高对齐要求。
 * @remarks 当前实现通过System V消息队列同步等待主进程响应，没有超时参数。
 *
 * @attention 主进程必须已经调用 IMP_Encoder_MultiProcessInit；h 和 encIn 必须有效。
 * @attention 若主进程未启动或IPC工作线程退出，接口会失败或一直等待响应。
 */
int IMP_Encoder_YuvInit_Ex(int *h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);

/**
 * @fn int IMP_Encoder_YuvEncode_Ex(int h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);
 *
 * 次进程编码yuv.
 *
 * @param[in] h			由 IMP_Encoder_YuvInit_Ex 返回的编码句柄编号
 * @param[in] frame		输入帧信息；帧缓冲需对子进程和主进程都可见，且宽高必须与初始化时一致
 * @param[in,out] encOut 输出缓冲及容量；成功返回后 encOut->outLen 会被改写为实际输出码流长度
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 这是 IMP_Encoder_YuvEncode 的子进程版本。
 * @remarks encOut->outAddr 应指向SDK能够转换为物理地址的连续内存，通常可使用 IMP_Encoder_VbmAlloc_Ex 申请。
 * @remarks 当前实现通过System V消息队列同步等待主进程响应，没有超时参数。
 *
 * @attention 主进程必须已经调用 IMP_Encoder_MultiProcessInit，且 h 必须是 IMP_Encoder_YuvInit_Ex 返回的有效编号。
 * @attention encOut 和 encOut->outAddr 必须有效；当前实现会直接把 encOut->outAddr 转换为物理地址。
 */
int IMP_Encoder_YuvEncode_Ex(int h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);

/**
 * @fn int IMP_Encoder_YuvExit_Ex(int h);
 *
 * 次进程编码yuv反初始化.
 *
 * @param[in] h			编码yuv初始化句柄序号
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 这是 IMP_Encoder_YuvExit 的子进程版本。
 * @remarks 当前实现通过System V消息队列同步等待主进程响应，没有超时参数。
 *
 * @attention 需传入 IMP_Encoder_YuvInit_Ex 返回的有效句柄编号；成功后该编号不可继续使用。
 */
int IMP_Encoder_YuvExit_Ex(int h);

/**
 * @fn int IMP_Encoder_InputJpege_Ex(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);
 *
 * 次进程外部输入NV12编码JPEG
 *
 * @param[in] src 源NV12图像地址
 * @param[in] dst 由调用者提供的JPEG码流输出缓冲区
 * @param[in] src_w 输入图像宽度
 * @param[in] src_h 输入图像高度
 * @param[in] q 请求的JPEG质量参数
 * @param[out] stream_length 返回JPEG码流长度，单位：byte
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 这是 IMP_Encoder_InputJpege 的子进程版本。
 * @remarks 源/目标缓冲都必须位于SDK能够转换为物理地址的内存中；宽度需16对齐，高度需2对齐。
 * @remarks 当前实现通过System V消息队列同步等待主进程响应，没有超时参数。
 *
 * @attention 主进程必须已经调用 IMP_Encoder_MultiProcessInit，并确保输入输出缓冲位于可被SDK做物理地址转换的内存中。
 * @attention src、dst、stream_length 必须有效；输出缓冲不足风险与 IMP_Encoder_InputJpege 相同。
 */
int IMP_Encoder_InputJpege_Ex(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);

/**
 * @fn int IMP_Encoder_KernEnc_Stop(void)
 *
 * 停止所有内核编码通道
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该接口请求内核编码后端停止所有内核编码通道。
 *
 * @attention 该接口目前仅低功耗使用
 */
int IMP_Encoder_KernEnc_Stop(void);

/**
 * @fn int IMP_Encoder_KernEnc_GetStream(int encChn, IMPEncoderKernEncOut *encOut)
 *
 * 获取内核编码通道码流
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] encOut 输出码流结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功时，encOut 返回内核编码通道的一帧码流信息。
 *
 * @attention 该接口目前仅低功耗使用。encOut 必须是有效非NULL输出指针。
 * @attention 成功返回的 encOut->pack 指向SDK内部静态缓存，同一通道下次调用会覆盖；码流使用结束后必须调用 @ref IMP_Encoder_KernEnc_Release。
 */
int IMP_Encoder_KernEnc_GetStream(int encChn, IMPEncoderKernEncOut *encOut);

/**
 * @fn int IMP_Encoder_KernEnc_Release(int encChn)
 *
 * 释放内核编码通道
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 释放该内核编码通道资源以及该通道持有的已映射码流缓冲区。
 *
 * @attention 该接口目前仅低功耗使用；与成功的 @ref IMP_Encoder_KernEnc_GetStream 成对使用。
 */
int IMP_Encoder_KernEnc_Release(int encChn);

/**
 * @fn int IMP_Encoder_KernEnc_GetStatus(int encChn, int *enable)
 *
 * 获取内核编码通道状态
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] enable 内核编码通道状态,0:未使能,1:使能
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该接口返回当前内核编码通道状态。
 *
 * @attention 该接口目前仅低功耗使用；encChn 必须位于有效范围内，enable 必须是有效非NULL输出指针。
 */
int IMP_Encoder_KernEnc_GetStatus(int encChn, int *enable);

/**
 * @fn int IMP_Encoder_SetH264Vui(int encChn, const IMPEncoderH264Vui *pstH264Vui)
 *
 * 设置H.264协议编码通道的Vui参数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH264Vui H.264协议编码通道的Vui参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该接口会更新H.264编码通道保存的VUI参数，通道必须已经创建。
 *
 * @attention pstH264Vui 必须有效。该接口可以动态调用，下一个I帧生效，建议先调用获取接口后再修改Vui参数。
 * @attention 非H.264通道不属于此接口的有效使用范围；调用者必须保证通道为H.264。
 */
int IMP_Encoder_SetH264Vui(int encChn, const IMPEncoderH264Vui *pstH264Vui);

/**
 * @fn int IMP_Encoder_GetH264Vui(int encChn, IMPEncoderH264Vui *pstH264Vui)
 *
 * 获取H.264协议编码通道的Vui参数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH264Vui H.264协议编码通道的Vui参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功时会把当前H.264 VUI参数写入 pstH264Vui，通道必须已经创建。
 *
 * @attention pstH264Vui 必须是有效输出指针。非H.264通道不属于此接口的有效查询范围，不会填写有效VUI参数；
 * 调用者必须保证通道为H.264。
 */
int IMP_Encoder_GetH264Vui(int encChn, IMPEncoderH264Vui *pstH264Vui);

/**
 * @fn int IMP_Encoder_SetH265Vui(int encChn, const IMPEncoderH265Vui *pstH265Vui)
 *
 * 设置H.265协议编码通道的Vui参数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH265Vui H.265协议编码通道的Vui参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该接口会更新H.265编码通道保存的VUI参数，通道必须已经创建。
 *
 * @attention pstH265Vui 必须有效。该接口可以动态调用，下一个I帧生效，建议先调用获取接口后再修改Vui参数。
 * @attention 非H.265通道不属于此接口的有效使用范围；调用者必须保证通道为H.265。
 */
int IMP_Encoder_SetH265Vui(int encChn, const IMPEncoderH265Vui *pstH265Vui);

/**
 * @fn int IMP_Encoder_GetH265Vui(int encChn, IMPEncoderH265Vui *pstH265Vui)
 *
 * 获取H.265协议编码通道的Vui参数
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH265Vui H.265协议编码通道的Vui参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功时会把当前H.265 VUI参数写入 pstH265Vui，通道必须已经创建。
 *
 * @attention pstH265Vui 必须是有效输出指针。非H.265通道不属于此接口的有效查询范围，不会填写有效VUI参数；
 * 调用者必须保证通道为H.265。
 */
int IMP_Encoder_GetH265Vui(int encChn, IMPEncoderH265Vui *pstH265Vui);

/**
 * @fn int IMP_Encoder_SetAutoVui(int encChn, int bEnable)
 *
 * 设置编码通道自适应Vui使能
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] bEnable 是否使能自适应Vui
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 开启该功能，编码Vui参数可以自适应ISP图像效果
 * @remark 创建通道时若未显式调用本接口，PRJ007/PRJ008默认关闭，PRJ009/PRJ010默认开启。
 *
 * @attention 该接口可以动态调用，bEnable 会被收敛为0或1，通道必须已经创建。
 * @attention 该接口仅对H.264和H.265协议生效；JPEG通道不应调用。
 */
int IMP_Encoder_SetAutoVui(int encChn, int bEnable);

/**
 * @fn int IMP_Encoder_SetGDRCfg(int encChn, const IMPEncoderGDRCfg *pstGDRCfg)
 *
 * 设置GDR属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstGDRCfg GDR参数属性
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks GDR(Gradual Decoding Refresh)可以将I帧拆分为多个P帧，I帧中的Intra块被均匀分散到
 * @remarks P帧中去，这样每帧的大小可以做到相对平均，减小传输时对网络的冲击
 * @remarks 开启GDR模式后，码流中只会存在一个起始I帧，后续所有帧都是P帧
 * @remarks 该接口可以动态调用
 *
 * @attention pstGDRCfg 必须有效，通道必须已经创建。开启时，超出范围的 gdrCycle 或
 * gdrFrames 会分别被替换为SDK默认值120和6；关闭时只更新enable为false。
 */
int IMP_Encoder_SetGDRCfg(int encChn, const IMPEncoderGDRCfg *pstGDRCfg);

/**
 * @fn int IMP_Encoder_GetGDRCfg(int encChn, IMPEncoderGDRCfg *pstGDRCfg)
 *
 * 获取GDR属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstGDRCfg GDR参数属性
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 成功时返回通道当前GDR配置。
 *
 * @attention pstGDRCfg 必须是有效输出指针，通道必须已经创建。
 */
int IMP_Encoder_GetGDRCfg(int encChn, IMPEncoderGDRCfg *pstGDRCfg);

/**
 * @fn int IMP_Encoder_RequestGDR(int encChn, int gdrFrames)
 *
 * 请求GDR帧
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] gdrFrames Intra宏块分散在多少P帧中
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 调用该接口后,会立刻申请Intra宏块分散的一组P帧
 *
 * @attention 通道必须已经创建；gdrFrames 应在支持范围 [2, 10] 内；若超出范围，只有在已有
 * 常规GDR配置可作为回退值时才会继续成功。
 */
int IMP_Encoder_RequestGDR(int encChn, int gdrFrames);

/**
 * @fn int IMP_Encoder_SetPskipCfg(int encChn, const IMPEncoderPskipCfg *pstPskipCfg)
 *
 * 设置P帧skip属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstPskipCfg pskip参数属性
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 开启Pskip模式后,若码率超过设定的阈值,P帧的所有块被设置为skip模式,以降低码率
 * @remarks 该接口可以动态调用
 *
 * @attention pstPskipCfg 必须有效，通道必须已经创建。开启时，pskipMaxFrames 必须大于0，
 * pskipThr 不能为负数。
 */
int IMP_Encoder_SetPskipCfg(int encChn, const IMPEncoderPskipCfg *pstPskipCfg);

/**
 * @fn int IMP_Encoder_GetPskipCfg(int encChn, IMPEncoderPskipCfg *pstPskipCfg)
 *
 * 获取P帧skip属性
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstPskipCfg pskip参数属性
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 成功时返回通道当前Pskip配置。
 *
 * @attention pstPskipCfg 必须是有效输出指针，通道必须已经创建。
 */
int IMP_Encoder_GetPskipCfg(int encChn, IMPEncoderPskipCfg *pstPskipCfg);

/**
 * @fn int IMP_Encoder_RequestPskip(int encChn)
 *
 * 请求pskip帧
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 调用该接口后,会立刻申请一个skip模式的P帧
 *
 * @attention 通道必须已经创建；该请求会在后续编码P帧时被消费。
 */
int IMP_Encoder_RequestPskip(int encChn);

/**
 * @fn int IMP_Encoder_SetJpegMultiSectionMode(int mode, int size, int cnt)
 *
 * 设置JPEG分块编码功能
 *
 * @param[in] mode       设置分块编码模式
 * @param[in] size       设置分块编码每块码流buffer大小，单位KByte
 * @param[in] cnt        设置分块编码码流buffer个数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 必须在IMP_System_Init之前调用。
 * @remarks mode取值范围为[0, 3]，其它取值返回失败；size按KByte保存，当前实现不限制范围。
 * @remarks mode 0:关闭分块编码功能。
 * @remarks mode非0时会开启分块编码功能，但接口会将其统一收敛为mode 1，每次输出仍为完整一帧码流。
 * @remarks 接口内部固定使用2个分块buffer，cnt参数最终会收敛到2。
 *
 * @attention 默认开启JPEG分块编码功能
 * @attention 该接口仅适用于JPEG
 */
int IMP_Encoder_SetJpegMultiSectionMode(int mode, int size, int cnt);

/**
 * @fn int IMP_Encoder_SetMotionQualityEnable(int encChn, int enable)
 *
 * 设置运动场景质量优化功能使能
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] enable 功能开关
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该功能用于剧烈运动场景下的画面质量优化，开启该功能会额外占用rmem内存，详见内存计算表格
 * @remark 必须在通道创建之前调用该接口，该功能默认关闭
 * @remark 必须调用该接口使能后，IMP_Encoder_SetMotionQuality才能生效。
 * @remark 该接口只负责打开能力开关，具体配置通过IMP_Encoder_SetMotionQuality设置。
 * @remark 该功能适用于H.264和H.265编码通道。
 * @remark PRJ007平台不支持H.264运动质量优化，仅支持H.265。
 *
 * @attention 该接口必须在创建编码通道之前调用，enable按布尔值处理，非0会被收敛为1。
 */
int IMP_Encoder_SetMotionQualityEnable(int encChn, int enable);

/**
 * @fn int IMP_Encoder_SetMotionQuality(int encChn, const IMPEncoderMotionQuality *pstMotionQuality)
 *
 * 设置运动质量优化功能配置
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstMotionQuality 运动质量配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 必须调用IMP_Encoder_SetMotionQualityEnable使能后，该接口才能生效。
 * @remark 该接口可以动态调用。
 * @remark enable为true时level取值范围为[0, 3]，enable为false时只关闭运行时配置。
 * @remark 该功能适用于H.264和H.265编码通道。
 * @remark PRJ007平台不支持H.264运动质量优化，仅支持H.265。
 *
 * @attention pstMotionQuality 必须有效，通道必须已经创建，且能力开关必须已在创建通道前使能。
 */
int IMP_Encoder_SetMotionQuality(int encChn, const IMPEncoderMotionQuality *pstMotionQuality);

/**
 * @fn int IMP_Encoder_GetMotionQuality(int encChn, IMPEncoderMotionQuality *pstMotionQuality)
 *
 * 获取运动质量优化功能配置
 *
 * @param[in] encChn 编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstMotionQuality 运动质量配置
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 必须调用IMP_Encoder_SetMotionQualityEnable使能后，该接口才能生效。
 * @remark 该功能适用于H.264和H.265编码通道。
 * @remark PRJ007平台不支持H.264运动质量优化，仅支持H.265。
 *
 * @attention pstMotionQuality 必须是有效输出指针，通道必须已经创建，且能力开关必须已在创建通道前使能。
 */
int IMP_Encoder_GetMotionQuality(int encChn, IMPEncoderMotionQuality *pstMotionQuality);

/**
 * @fn int IMP_Encoder_SetChnRfcRatio(int encChn, int rfc_ratio)
 *
 * 设置编码参考帧与重建帧的压缩率
 *
 * @param[in] encChn        编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] rfc_ratio     编码参考帧与重建帧的压缩率,取值范围: [30, 100]
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks rfc_ratio取值越小,使用的编码内存越小
 * @remarks 当实际编码出的数据量超出内存大小后,超出的部分不会写入内存,
 * 下一帧编码时,超出的部分硬件会强制采用帧内预测模式,此部分的码流会相应增加。
 * @remarks 仅PRJ009和PRJ010支持，当前实现只在通道创建前保存该值，并在H.265创建路径下发该配置。
 *
 * @attention 调用该接口必须在创建通道之前，rfc_ratio范围为[30, 100]。
 * @attention 非PRJ009/PRJ010平台调用返回IMP_ERR_ENC_NOT_SUPPORT；非H.265通道不应依赖该配置产生效果。
 */
int IMP_Encoder_SetChnRfcRatio(int encChn, int rfc_ratio);

/**
 * @fn int IMP_Encoder_GetChnRfcRatio(int encChn, int *rfc_ratio)
 *
 * 获取编码参考帧与重建帧的压缩率
 *
 * @param[in] encChn        编码通道号,取值范围: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] rfc_ratio    编码参考帧与重建帧的压缩率
 *
 * @retval  0 成功
 * @retval  非0 失败
 *
 * @remarks 仅PRJ009和PRJ010支持；当前实现只读取通道保存值，不要求通道已经创建。
 *
 * @attention 非PRJ009/PRJ010平台调用返回IMP_ERR_ENC_NOT_SUPPORT；rfc_ratio 必须是有效输出指针。
 */
int IMP_Encoder_GetChnRfcRatio(int encChn, int *rfc_ratio);
/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_ENCODER_H__ */
