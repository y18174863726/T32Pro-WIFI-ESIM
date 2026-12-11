/*
 * IMP Encoder func header file.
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
 * IMP video encoding header file
 */

/**
 * @defgroup IMP_Encoder
 * @ingroup imp
 * @brief Video encoding modules for JPEG, H.264, and H.265, including channel management and parameter configuration.
 *
 * @section enc_struct 1 module structure
 * Encoder module internal structure:
 * @image html encoder_struct.jpg
 * The encoder module consists of Groups, and each Group contains encoding Channels.
 * Each encoding Channel has an output stream buffer composed of multiple buffers.
 *
 * @section enc_channel 2 Encoder Channel
 * One encoding Channel handles one coding protocol. Each Group can register up to two encoding Channels.
 *
 * @section enc_rc 3 Encoder bitrate control
 * @subsection enc_cbr 3.1 CBR
 * CBR, Constant Bit Rate, keeps the average encoded bitrate stable over the configured statistics interval.
 * For H.264 encoding, maxQp and minQp define the QP quality range, and bitrate defines the target average bitrate.
 * When the encoded bitrate is higher than the target, QP moves toward maxQp. When the encoded bitrate is much lower than the target, QP moves toward minQp.
 * When QP reaches maxQp, QP is clamped at the maximum value and the encoded bitrate can exceed bitrate.
 * When QP reaches minQp, QP is clamped at the minimum value and image quality reaches the configured upper bound.
 *
 * @subsection enc_FixQP 3.2 FixQP
 * Fix Qp fixes the value of Qp. In the rate statistics time, all the Qp value of the coded image is the same, and the image Qp value is adopted by the user.
 *
 * @attention For almost every encChn parameter in this module, the caller must
 * enforce 0 <= encChn < NR_MAX_ENC_CHN.
 * @{
 */

#define IMP_ENC_ROI_WIN_COUNT 16

#define IMP_ENC_AVC_PROFILE_IDC_BASELINE 66
#define IMP_ENC_AVC_PROFILE_IDC_MAIN 77
#define IMP_ENC_AVC_PROFILE_IDC_HIGH 100
#define IMP_ENC_HEVC_PROFILE_IDC_MAIN 1

/**
* Define the return value
*/
enum
{
	IMP_OK_ENC_ALL					= 0x0 ,			/* Runs fine */
	/* Encoder */
	IMP_ERR_ENC_CHNID				= 0x80040001,	/* Channel ID out of legal range */ /* Encoder */
	IMP_ERR_ENC_PARAM				= 0x80040002, 	/* Parameter out of legal range */
	IMP_ERR_ENC_EXIST				= 0x80040004, 	/* Attempted to request or create a device, channel, or resource that already exists */
	IMP_ERR_ENC_UNEXIST				= 0x80040008, 	/* Attempted to use or destroy a non-existing device, channel or resource */
	IMP_ERR_ENC_NULL_PTR			= 0x80040010, 	/* Null pointer in function parameter */
	IMP_ERR_ENC_NOT_CONFIG			= 0x80040020, 	/* Not configured before use */
	IMP_ERR_ENC_NOT_SUPPORT			= 0x80040040, 	/* Unsupported parameter or function */
	IMP_ERR_ENC_PERM				= 0x80040080, 	/* Operation not allowed */
	IMP_ERR_ENC_NOMEM				= 0x80040100, 	/* Failed to allocate memory */
	IMP_ERR_ENC_NOBUF 				= 0x80040200, 	/* Failed to allocate buffer */
	IMP_ERR_ENC_BUF_EMPTY			= 0x80040400, 	/* No data in buffer */
	IMP_ERR_ENC_BUF_FULL			= 0x80040800, 	/* Buffer full */
	IMP_ERR_ENC_BUF_SIZE 			= 0x80041000, 	/* Insufficient space in buffer */
	IMP_ERR_ENC_SYS_NOTREADY		= 0x80042000, 	/* System is not initialized or corresponding module is not loaded */
	IMP_ERR_ENC_OVERTIME			= 0x80044000, 	/* Wait for timeout */
	IMP_ERR_ENC_RESOURCE_REQUEST	= 0x80048000, 	/* Resource creation, request failure */
};

/**
 * Define the Encoding Channel Stream Profile.
 * @attention IMP_Encoder_SetDefaultParam currently supports only the JPEG/H.264/H.265 profiles defined by this enum.
 */
typedef enum {
	IMP_ENC_PROFILE_AVC_BASELINE    = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_BASELINE)),	/**< H.264 Baseline Profile */
	IMP_ENC_PROFILE_AVC_MAIN        = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_MAIN)),		/**< H.264 Main Profile */
	IMP_ENC_PROFILE_AVC_HIGH        = ((PT_H264 << 24) | (IMP_ENC_AVC_PROFILE_IDC_HIGH)),		/**< H.264 High Profile */
	IMP_ENC_PROFILE_HEVC_MAIN       = ((PT_H265 << 24) | (IMP_ENC_HEVC_PROFILE_IDC_MAIN)),		/**< H.265 Main Profile */
	IMP_ENC_PROFILE_JPEG            = (PT_JPEG << 24),						/**< JPEG Profile */
} IMPEncoderProfile;

/**
 * Define the Coding Channel code rate controller mode.
 */
typedef enum {
	ENC_RC_MODE_FIXQP               = 0,	/**< Fixqp mode */
	ENC_RC_MODE_CBR                 = 1,	/**< CBR mode */
	ENC_RC_MODE_VBR                 = 2,	/**< VBR mode */
	ENC_RC_MODE_SMART               = 3,	/**< Smart mode */
	ENC_RC_MODE_CVBR                = 4,	/**< CVBR Mode */
	ENC_RC_MODE_AVBR                = 5,	/**< AVBR mode */
	ENC_RC_MODE_QVBR                = 6,	/**< QVBR mode, supported only on PRJ009 and PRJ010 */
	ENC_RC_MODE_INV                 = 7,	/**< Invalid boundary value; current APIs do not support it as a valid RC mode */
} IMPEncoderRcMode;

/**
 * Define the video encoding Channel frame-rate structure.
 * After reducing frmRateNum and frmRateDen by their greatest common divisor, their least common multiple must not exceed 64.
 * @attention When used as a create or dynamic-set parameter, both frmRateNum and frmRateDen should be non-zero. The create path currently falls back to 25/1 when they are zero, while the dynamic-set path fails.
 */
typedef struct {
	uint32_t	frmRateNum;				/**< the tick num in one second, the numerator of framerate */
	uint32_t	frmRateDen;				/**< the tick num in one frame, the denominator of framerate */
} IMPEncoderFrmRate;

/**
 * Define the FixQp ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint32_t			IQp;			/**< I frame QP value */
	uint32_t			PQp;			/**< P frame QP value */
	uint32_t			BQp;			/**< B-frame QP value, B-frame is not supported yet */
	bool				blkQpEn;		/**< This determines whether the QP value applies to block QP. */
} IMPEncoderAttrH264FixQP;

/**
 * Define the CBR ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			outBitRate;			/**< Encoder output bitrate in kbps */
	int8_t				iBiasLvl;			/**< Adjust the I-frame QP offset to adjust the I-frame image quality and its stream size, range:[-10,10] */
	uint16_t			IPfrmQPDelta;		/**< IP frame QP change step, range [0,15] */
	uint16_t			PPfrmQPDelta;		/**< PP frame QP change step, range [0,15] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint8_t				flucLvl;			/**< Fluctuation level, limit code rate fluctuation range, range:[0,8] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase stream fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH264CBR;

/**
 * Define the VBR ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH264VBR;

/**
 * Define the Smart ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t 			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t 			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t 			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint8_t				minStillRate;		/**< Minimum target bit rate percentage for stationary scene,range:[1,100] */
	uint8_t				maxStillQp;			/**< Maximum QP value of I-frame for still scene, range: [1,51] */
	bool				superSmartEn;		/**< Still scene super low bit rate enable */
	uint8_t 			supSmtStillLvl;		/**< Still scene level, the higher the level the more likely it is to be judged as a still scene, only valid in superSmart mode, range:[0,10] */
	uint8_t				supSmtStillRateLvl;	/**< Still scene super low bit rate level, the higher the level the lower the bit rate, only superSmart mode is valid, range:[0,3] */
	uint8_t 			maxSupSmtStillRate;	/**< Percentage of maximum target bitrate for stationary scene, only valid in superSmart mode, range: [1,100] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH264Smart;

/**
 * Define the CVBR ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum encoder bit rate in kbps */
	uint32_t			longMaxBitRate;		/**< Long term Maximum bit rate of encoder output, in kbps */
	uint32_t			longMinBitRate;		/**< Encoder's long term minimum bitrate in kbps */
	int8_t				iBiasLvl;			/**< Adjust the QP offset value of I-frame to adjust the image quality of I-frame and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range:[50, 100] */
	uint32_t 			shortStatTime;		/**< Short StatTime, in seconds, the bitrate will be stabilized in the stat time, range [1,60] */
	uint32_t 			longStatTime;		/**< Long StatTime, in seconds, bitrate is stable during the statistic time, range [1, 1440] */
	uint32_t 			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t 			maxIprop;			/**< Maximum IP ratio, range [1,100] */
	uint32_t 			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint16_t 			extraBitRate;		/**< Encoder output stream maximum overdrawable bits as a percentage of the long term maximum bit rate,range:[0,1000] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH264CVBR;

/**
 * Define the AVBR ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range:[1,maxIprop] */
	uint8_t				minStillRate;		/**< Minimum target bit rate percentage for stationary scene,range:[1,100] */
	uint8_t				maxStillQp;			/**< Maximum I-frame QP for still scene, range:[1,51] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH264AVBR;

/**
 * Define the QVBR ratecontrol attribute of H.264 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint8_t				maxReEncodeTimes;	/**< Maximum Re-Encode Times */
	uint32_t			targetBitrate;		/**< Target bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
	uint16_t			maxbrPct;			/**< Maximum bitrate multiplier, range:[120,500], default 200 */
	uint16_t			maxPsnr;			/**< 100x maximum PSNR, range:[2000,6000], default 4500 */
	uint16_t			minPsnr;			/**< 100x minimum PSNR, range:[2000,6000], default 2500 */
	uint16_t			targetPsnr;			/**< 100x target PSNR; higher values prefer higher image quality, range:[2000,6000], default 3500 */
} IMPEncoderAttrH264QVBR;

/**
 * Define the FixQp ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint32_t			IQp;			/**< I frame Qp value */
	uint32_t			PQp;			/**< P frame Qp value */
	uint32_t			BQp;			/**< B-frame Qp value, B-frame is not supported yet */
	bool				blkQpEn;		/**< This determines whether the QP value applies to block QP. */
} IMPEncoderAttrH265FixQP;

/**
 * Define the CBR ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			outBitRate;			/**< Encoder output bitrate in kbps */
	int8_t				iBiasLvl;			/**< Adjust the I-frame QP offset to adjust the I-frame image quality and its stream size, range:[-10,10] */
	uint16_t			IPfrmQPDelta;		/**< IP frame QP change step, range [0,15] */
	uint16_t			PPfrmQPDelta;		/**< PP frame QP change step, range [0,15] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint8_t				flucLvl;			/**< fluctuation level, limit code rate fluctuation range, range:[0,8] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase stream fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH265CBR;

/**
 * Define the VBR ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH265VBR;

/**
 * Define the Smart ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t 			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t 			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t 			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint8_t				minStillRate;		/**< Minimum target bit rate percentage for stationary scene,range:[1,100] */
	uint8_t				maxStillQp;			/**< Maximum QP value of I-frame for still scene, range: [1,51] */
	bool				superSmartEn;		/**< Still scene super low bit rate enable */
	uint8_t 			supSmtStillLvl;		/**< Still scene level, the higher the level the more likely it is to be judged as a still scene, only valid in superSmart mode, range:[0,10] */
	uint8_t				supSmtStillRateLvl;	/**< Still scene super low bit rate level, the higher the level the lower the bit rate, only superSmart mode is valid, range:[0,3] */
	uint8_t 			maxSupSmtStillRate;	/**< Percentage of maximum target bitrate for stationary scene, only valid in superSmart mode, range: [1,100] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH265Smart;

/**
 * Define the CVBR ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum encoder bit rate in kbps */
	uint32_t			longMaxBitRate;		/**< Long term Maximum bit rate of encoder output, in kbps */
	uint32_t			longMinBitRate;		/**< Encoder's long term minimum bitrate in kbps */
	int8_t				iBiasLvl;			/**< Adjust the QP offset value of I-frame to adjust the image quality of I-frame and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range:[50, 100] */
	uint32_t 			shortStatTime;		/**< Short StatTime, in seconds, the bitrate will be stabilized in the stat time, range [1,60] */
	uint32_t 			longStatTime;		/**< Long StatTime, in seconds, bitrate is stable during the statistic time, range [1, 1440] */
	uint32_t 			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t 			maxIprop;			/**< Maximum IP ratio, range [1,100] */
	uint32_t 			minIprop;			/**< Minimum IP ratio, range: [1,maxIprop] */
	uint16_t 			extraBitRate;		/**< Encoder output stream maximum overdrawable bits as a percentage of the long term maximum bit rate,range:[0,1000] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH265CVBR;

/**
 * Define the AVBR ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	bool				blkQpEn;			/**< This determines whether the QP value range applies to block QP. */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint32_t			maxBitRate;			/**< Maximum bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			changePos;			/**< Ratio of bitrate to maximum bitrate when VBR starts to adjust Qp, range: [50, 100] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			qualityLvl;			/**< Quality level, range [0,7]; higher levels improve image quality and increase bitrate fluctuation */
	uint32_t			maxIprop;			/**< Maximum IP ratio, range[1,100] */
	uint32_t			minIprop;			/**< Minimum IP ratio, range:[1,maxIprop] */
	uint8_t				minStillRate;		/**< Minimum target bit rate percentage for stationary scene,range:[1,100] */
	uint8_t				maxStillQp;			/**< Maximum I-frame QP for still scene, range:[1,51] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
} IMPEncoderAttrH265AVBR;

/**
 * Define the QVBR ratecontrol attribute of H.265 channel
 */
typedef struct {
	uint8_t				maxQp;				/**< Maximum QP of image supported by encoder */
	uint8_t				minQp;				/**< Minimum QP of image supported by encoder */
	uint8_t				initialQp;			/**< First frame QP of image supported by encoder */
	uint8_t				maxIQp;				/**< Maximum I-frame QP of image supported by encoder */
	uint8_t				minIQp;				/**< Minimum I-frame QP of image supported by encoder */
	uint8_t				maxReEncodeTimes;	/**< Maximum Re-Encode Times */
	uint32_t			targetBitrate;		/**< Target bit rate of encoder output in kbps */
	int8_t				iBiasLvl;			/**< Adjust I-frame QP offset value to adjust I-frame image quality and its stream size, range:[-10,10] */
	uint32_t			staticTime;			/**< Static time, in seconds, the bit rate is stabilized during the statistic time, range [1,60] */
	uint32_t			maxIPictureSize;	/**< Maximum I-frame picture size, unit: "Kbits" */
	uint32_t			maxPPictureSize;	/**< Maximum P-frame picture size, unit: "Kbits" */
	uint16_t			maxbrPct;			/**< Maximum bitrate multiplier, range:[120,500], default 200 */
	uint16_t			maxPsnr;			/**< 100x maximum PSNR, range:[2000,6000], default 4500 */
	uint16_t			minPsnr;			/**< 100x minimum PSNR, range:[2000,6000], default 2500 */
	uint16_t			targetPsnr;			/**< 100x target PSNR; higher values prefer higher image quality, range:[2000,6000], default 3500 */
} IMPEncoderAttrH265QVBR;

/**
 * Define the FixQP ratecontrol attribute of jpeg channel
 */
typedef struct {
	uint32_t			qp;			/**< qp value, range:[0,98] */
} IMPEncoderAttrJPEGFixQP;

/**
 * Define denoise attributes for H.264 and H.265 Channels. The enable member
 * is fixed after Channel creation; other members can be updated after creation.
 */
typedef struct {
	bool			enable;			/**< whether denoise function is enabled/disabled , 0:disable, 1:enable */
	int				dnType;			/**< denoise type,0:NONE-no denoise, 1:IP-loss info most, 2:II-loss info less */
	int				dnIQp;			/**< I slice quantization parameter */
	int				dnPQp;			/**< P slice quantization parameter */
} IMPEncoderAttrDenoise;

/**
 * Define the input frame usage mode of H.264 and H.265 channel
 * @attention Set APIs must use only the values defined by this enum.
 */
typedef enum {
	ENC_FRM_BYPASS	= 0,		/**< Sequential full use mode - default mode */
	ENC_FRM_REUSED	= 1,		/**< repeat use of a frame mode*/
	ENC_FRM_SKIP	= 2,		/**< Frame loss mode */
} EncFrmUsedMode;

/**
 * Define the input frame usage mode attribute of H.264 and H.265 channel
 */
typedef struct {
	bool				enable;			/**< whether enale/disable input frame usage mode */
	EncFrmUsedMode		frmUsedMode;	/**< input frame usage mode variable */
	uint32_t			frmUsedTimes;	/**< the frame interval (repeat or skip mode) */
} IMPEncoderAttrFrmUsed;

/**
 * Define the encode skip type of H.264 and H.265 channel
 * @attention attrHSkip.maxHSkipType at channel creation determines the maximum dynamic skip capability later.
 */
typedef enum {
	IMP_Encoder_STYPE_N1X       = 0,	/**< 1 time (skip frame reference) */
	IMP_Encoder_STYPE_N2X       = 1,	/**< 2 times (skip frame reference) */
	IMP_Encoder_STYPE_N4X       = 2,	/**< 4 times (skip frame reference) */
	IMP_Encoder_STYPE_HN1_FALSE = 3,	/**< high skip frame reference mode:N1 open skip frame */
	IMP_Encoder_STYPE_HN1_TRUE	= 4,	/**< high skip frame reference mode:N1 close skip frame */
	IMP_Encoder_STYPE_H1M_FALSE = 5,	/**< high skip frame reference mode:1M open skip frame */
	IMP_Encoder_STYPE_H1M_TRUE  = 6,	/**< high skip frame reference mode:1M close skip frame */
} IMPSkipType;

/**
 * Define the encode ref type of H.264 and H.265 channel
 * @attention It is mainly returned by the SDK in stream output; JPEG streams do not guarantee this field is meaningful.
 */
typedef enum {
	IMP_Encoder_FSTYPE_IDR		= 0,	/**< the idr frame in high skip frame reference mode */
	IMP_Encoder_FSTYPE_LBASE	= 1,	/**< the long base(p) frame in high skip frame reference mode */
	IMP_Encoder_FSTYPE_SBASE	= 2,	/**< the short base(p) frame in high skip frame reference mode */
	IMP_Encoder_FSTYPE_ENHANCE	= 3,	/**< the enhance(p) frame in high skip frame reference mode */
} IMPRefType;

/**
 * Define high skip frame type structure of H.264 and H.265 channel
 */
typedef struct {
	IMPSkipType	skipType;           /**< skip type */
	int			m;                  /**< enhance frame interval */
	int			n;                  /**< base frame interval */
	int			maxSameSceneCnt;    /**< one scene over gop num, only effect to H1M skip type, when set more than 1, m no effect */
	int			bEnableScenecut;    /**< is enable scenecut? 0: not, 1: yes, only effect to H1M Skip type, only effect to SMART rc mode */
	int			bBlackEnhance;      /**< be made to use black coded bitstream to enhance frame? */
} IMPEncoderAttrHSkip;

/**
 * Define high skip frame type init structure of H.264 and H.265 channel
 */
typedef struct {
	IMPEncoderAttrHSkip	hSkipAttr;	  /**< high skip frame type attr */
	IMPSkipType			maxHSkipType; /**< Maximum skip type. N1X to N2X require 2 reference reconstruction frames; N4X to H1M_TRUE require 3 */
} IMPEncoderAttrInitHSkip;

/**
 * Define the H.264, H.265 and jpeg encoder channel ratecontroller mode attribute
 * @attention When using this union, select exactly one member according to the
 * encoding type and rcMode: H.264 uses attrH264*, H.265 uses attrH265*, and JPEG
 * currently supports only rcMode=ENC_RC_MODE_FIXQP with attrJPEGFixQp.
 * @attention When filling this structure directly, zero-initialize it first.
 * IMP_Encoder_SetDefaultParam clears the whole channel attribute before filling defaults.
 */
typedef struct {
	IMPEncoderRcMode rcMode;						/**< ratecontrol mode */
	union {
		IMPEncoderAttrH264FixQP	 attrH264FixQp;		/**< the H.264 protocol FixQp ratecontrol attribute  */
		IMPEncoderAttrH264CBR	 attrH264Cbr;		/**< the H.264 protocol CBR ratecontrol attribute */
		IMPEncoderAttrH264VBR	 attrH264Vbr;		/**< the H.264 protocol VBR ratecontrol attribute */
		IMPEncoderAttrH264Smart	 attrH264Smart;		/**< the H.264 protocol Smart ratecontrol attribute */
		IMPEncoderAttrH264CVBR   attrH264CVbr; 		/**< the H.264 protocol CVBR ratecontrol attribute */
		IMPEncoderAttrH264AVBR   attrH264AVbr; 		/**< the H.264 protocol AVBR ratecontrol attribute */
		IMPEncoderAttrH264QVBR   attrH264QVbr; 		/**< the H.264 protocol QVBR ratecontrol attribute */

		IMPEncoderAttrH265FixQP	 attrH265FixQp;		/**< the H.265 protocol FixQp ratecontrol attribute  */
		IMPEncoderAttrH265CBR	 attrH265Cbr;		/**< the H.265 protocol CBR ratecontrol attribute */
		IMPEncoderAttrH265VBR	 attrH265Vbr;		/**< the H.265 protocol VBR ratecontrol attribute */
		IMPEncoderAttrH265Smart	 attrH265Smart;		/**< the H.265 protocol Smart ratecontrol attribute */
		IMPEncoderAttrH265CVBR   attrH265CVbr; 		/**< the H.265 protocol CVBR ratecontrol attribute */
		IMPEncoderAttrH265AVBR   attrH265AVbr; 		/**< the H.265 protocol AVBR ratecontrol attribute */
		IMPEncoderAttrH265QVBR   attrH265QVbr; 		/**< the H.265 protocol QVBR ratecontrol attribute */

		IMPEncoderAttrJPEGFixQP	 attrJPEGFixQp;		/**< the JPEG protocol Fixqp ratecontrol attribute */
	};
} IMPEncoderAttrRcMode;

/**
 * Define the H.264, H.265 and jpeg encoder channel ratecontroller attribute
 * @attention For H.264/H.265 channel creation, initialize this structure explicitly.
 * For JPEG, only attrRcMode.attrJPEGFixQp is used, but the whole IMPEncoderCHNAttr
 * should still be zero-initialized to avoid stale reserved fields.
 */
typedef struct {
	IMPEncoderFrmRate           outFrmRate;		/**< Output frame rate; it must not exceed the input frame rate */
	uint32_t			        maxGop;			/**< GOP length; recommended as an integer multiple of the frame rate */
    IMPEncoderAttrRcMode        attrRcMode;     /**< ratecontrol mode attribute */
	IMPEncoderAttrFrmUsed	    attrFrmUsed;	/**< input frame usage mode attribute */
	IMPEncoderAttrDenoise	    attrDenoise;	/**< denoise attribute */
	IMPEncoderAttrInitHSkip	    attrHSkip;		/**< high skip frame type attribute */
} IMPEncoderRcAttr;

/**
 * H.264 stream NAL unit type codes
 */
typedef enum {
	IMP_H264_NAL_UNKNOWN	= 0,	/**< Unspecified */
	IMP_H264_NAL_SLICE		= 1,	/**< Coded slice of a non-IDR picture  */
	IMP_H264_NAL_SLICE_DPA	= 2,	/**< Coded slice data partition A */
	IMP_H264_NAL_SLICE_DPB	= 3,	/**< Coded slice data partition B */
	IMP_H264_NAL_SLICE_DPC	= 4,	/**< Coded slice data partition C */
	IMP_H264_NAL_SLICE_IDR	= 5,	/**< Coded slice of an IDR picture */
	IMP_H264_NAL_SEI		= 6,	/**< Supplemental enhancement information(SEI) */
	IMP_H264_NAL_SPS		= 7,	/**< Sequence parameter set */
	IMP_H264_NAL_PPS		= 8,	/**< Picture parameter set */
	IMP_H264_NAL_AUD		= 9,	/**< Access unit delimiter */
	IMP_H264_NAL_FILLER		= 12,	/**< Filler data */
} IMPEncoderH264NaluType;

/**
 * H.265 stream NAL unit type codes
 */
typedef enum {
    IMP_H265_NAL_SLICE_TRAIL_N      = 0,        /**< Coded slice segment of a non-TSA, non-STSA trailing picture, none reference */
    IMP_H265_NAL_SLICE_TRAIL_R      = 1,        /**< Coded slice segment of a non-TSA, non-STSA trailing picture, with reference */
    IMP_H265_NAL_SLICE_TSA_N        = 2,        /**< Coded slice segment of a temporal sub-layer access picture, none reference */
    IMP_H265_NAL_SLICE_TSA_R        = 3,        /**< Coded slice segment of a temporal sub-layer access picture, with reference */
    IMP_H265_NAL_SLICE_STSA_N       = 4,        /**< Coded slice segment of a step-wise temporal sub-layer access picture, none reference */
    IMP_H265_NAL_SLICE_STSA_R       = 5,        /**< Coded slice segment of a step-wise temporal sub-layer access picture, with reference */
    IMP_H265_NAL_SLICE_RADL_N       = 6,        /**< Coded slice segment of a random access decodable leading picture, none reference */
    IMP_H265_NAL_SLICE_RADL_R       = 7,        /**< Coded slice segment of a random access decodable leading picture, with reference */
    IMP_H265_NAL_SLICE_RASL_N       = 8,        /**< Coded slice segment of a random access skipped leading picture, none reference*/
    IMP_H265_NAL_SLICE_RASL_R       = 9,        /**< Coded slice segment of a random access skipped leading picture, with reference */
    IMP_H265_NAL_SLICE_BLA_W_LP     = 16,       /**< Coded slice segment of a broken link access picture, with leading picture */
    IMP_H265_NAL_SLICE_BLA_W_RADL   = 17,       /**< Coded slice segment of a broken link access picture, with leading RADL */
    IMP_H265_NAL_SLICE_BLA_N_LP     = 18,       /**< Coded slice segment of a broken link access picture, none leading picture */
    IMP_H265_NAL_SLICE_IDR_W_RADL   = 19,       /**< Coded slice segment of an instantaneous decoding refresh picture, with RADL */
    IMP_H265_NAL_SLICE_IDR_N_LP     = 20,       /**< Coded slice segment of an instantaneous decoding refresh picture, none leading picture */
    IMP_H265_NAL_SLICE_CRA          = 21,       /**< Coded slice segment of a clean random access picture, with leading picture */
    IMP_H265_NAL_VPS                = 32,       /**< video parameter set */
    IMP_H265_NAL_SPS                = 33,       /**< sequence parameter set */
    IMP_H265_NAL_PPS                = 34,       /**< picture parameter set */
    IMP_H265_NAL_AUD                = 35,       /**< access unit delimiter */
    IMP_H265_NAL_EOS                = 36,       /**< end of sequence */
    IMP_H265_NAL_EOB                = 37,       /**< end of bitstream */
    IMP_H265_NAL_FILLER_DATA        = 38,       /**< filler data */
    IMP_H265_NAL_PREFIX_SEI         = 39,       /**< prefix supplemental enhancement information */
    IMP_H265_NAL_SUFFIX_SEI         = 40,       /**< suffix supplemental enhancement information */
    IMP_H265_NAL_INVALID            = 64,       /**< invalid nal unit type */
} IMPEncoderH265NaluType;

/**
 * Define the H.264 and H.265 bitstream nal type
 */
typedef union {
	IMPEncoderH264NaluType		h264Type;		/**< H.264 stream NAL unit type code */
	IMPEncoderH265NaluType		h265Type;		/**< H.265 stream NAL unit type code */
} IMPEncoderDataType;

/**
 * Define frame bitstream packet structure
 */
typedef struct {
	uint32_t	phyAddr;			/**< bitstream packet physical address, filled by the SDK and invalid after ReleaseStream */
	uint32_t	virAddr;			/**< bitstream packet virtual address, filled by the SDK and invalid after ReleaseStream */
	uint32_t	length;				/**< bitstream packet length in bytes */
	int64_t		timestamp;			/**< timestamp, unit: us */
	bool		frameEnd;			/**< whether this packet is the last packet of the current encoded frame */
	IMPEncoderDataType	dataType;	/**< NAL unit type of this packet; only valid for H.264/H.265, undefined for JPEG */
} IMPEncoderPack;

/**
 * Define the bitstream structure of one frame
 */
typedef struct {
	IMPEncoderPack  *pack;			/**< pointer to the internal packet array returned by IMP_Encoder_GetStream; pass it back unchanged to IMP_Encoder_ReleaseStream and do not free or modify it */
	uint32_t        packCount;		/**< number of packets that belong to the current frame */
	uint32_t        seq;			/**< bitstream sequence number of the current frame */
    IMPRefType      refType;		/**< reference type of the current frame; only meaningful for H.264/H.265 and undefined for JPEG */
} IMPEncoderStream;

/**
 * Define the encoder crop attribute(crop first, scaler second)
 */
typedef struct {
	bool	enable;			/**< whether enable/disable crop, false:disable, true: enable */
	uint32_t	x;			/**< left-top x-coordinate in pixels; Set requires an even value */
	uint32_t	y;			/**< left-top y-coordinate in pixels; Set requires an even value */
	uint32_t	w;			/**< crop width in pixels; Set requires an even value and x+w not exceeding channel width */
	uint32_t	h;			/**< crop height in pixels; Set requires an even value and y+h not exceeding channel height */
} IMPEncoderCropCfg;

/**
 * Define insert user data attribute of H.264 and H.265 channel
 */
typedef struct {
	uint32_t			maxUserDataCnt;		/**< User's Maximum number of insert data cache, range:0-2 */
	uint32_t			maxUserDataSize;	/**< User's Maximum size of insert data cache, range:16-1024 */
} IMPEncoderUserDataCfg;

/**
 * Define encoder attribute structure
 */
typedef struct {
	IMPPayloadType			enType;			/**< encode protocol type; the current create path supports only PT_JPEG, PT_H264, and PT_H265 */
	uint32_t				bufSize;		/**< configured stream buffer size; it is usually no smaller than width*height*3/2, IMP auto-calculates it when this field is set to 0, and the API raises undersized non-JPEG values into an acceptable range */
	uint32_t				profile;		/**< codec profile; for H.264 use 0/1/2 for baseline/main/high, for H.265 use the codec profile value, and JPEG ignores it */
	uint32_t				picWidth;		/**< frame width in pixels */
	uint32_t				picHeight;		/**< frame height in pixels */
	IMPEncoderCropCfg		crop;			/**< crop attribute; the encoder crops first and scales later */
	IMPEncoderUserDataCfg	userData;		/**< user-data insertion attribute, only for H.264 and H.265 */
} IMPEncoderAttr;

/**
 * Define encoder channel attribute structure
 * @attention As input to IMP_Encoder_CreateChn, every used field must be initialized.
 * Prefer memset-to-zero followed by IMP_Encoder_SetDefaultParam or complete
 * protocol-specific filling. The current implementation copies this structure
 * and does not retain the caller's pointer.
 */
typedef struct {
	IMPEncoderAttr      encAttr;     /**< encoder attribute */
	IMPEncoderRcAttr    rcAttr;      /**< ratecontrol attribute, only for H.264 and H.265 */
	bool                bEnableIvdc; /**< Enable ISP VPU Direct Connect */
} IMPEncoderCHNAttr;

/**
 * Define encode channel state attribute structure
 */
typedef struct {
	bool		registered;			/**< registered to group variable, 0:no,1:yes */
	uint32_t		leftPics;			/**< number of input pictures still waiting to be encoded */
	uint32_t		leftStreamBytes;	/**< unread bytes currently kept in the internal stream buffer */
	uint32_t		leftStreamFrames;	/**< unread frames currently kept in the internal stream buffer */
	uint32_t	curPacks;			/**< Number of packets in current frame; snapshot at query time only */
	uint32_t	work_done;			/**< Work state, 0: running, 1: stopped */
} IMPEncoderCHNStat;

/**
 * Define color to grey parameter
 */
typedef struct {
    bool	enable;			/**< variable to enable color to grey, 0: no, 1: yes */
} IMPEncoderColor2GreyCfg;

/**
 * Define the H.264 and H.265 channel IDR enable parameter
 */
typedef struct {
    bool	enable;			/**< Configuration of EnableIDR, 0:disable, 1:enable */
} IMPEncoderEnIDRCfg;

/**
 * Define the H.264 and H.265 channel gopsize parameter
 */
typedef struct {
	int		gopsize;		/**< IDR parameters */
} IMPEncoderGOPSizeCfg;

/**
 * Define H.264 and H.265 channel ROI QP mode
 */
typedef enum {
	IMP_ROI_QPMODE_DISABLE		= 0,	/**< Disable ROI */
	IMP_ROI_QPMODE_FIXED_QP		= 1,	/**< Absolute ROI */
	IMP_ROI_QPMODE_DELTA		= 2,	/**< Relative ROI */
	IMP_ROI_QPMODE_MAX_ENUM,				/**< ROI QP mode boundary value; not a valid mode */
} IMPEncoderQPMode;

/**
 * Define H.264 and H.265 channel ROI parameters
 */
typedef struct {
	uint32_t	u32Index;	/**< ROI region index value, support 0-15 */
	bool		bEnable;	/**< Whether to enable the ROI function of this region */
	bool		bRelatedQp;	/**< 0: absolute ROI, 1: relative ROI */
	int			s32Qp;		/**< Relative or absolute QP value of the ROI region; relative QP range is [-26, 25], absolute QP range is [1, 51] */
	IMPRect		rect;		/**< region coordinates in pixels; the current implementation quantizes them to 16x16 macroblocks */
} IMPEncoderROICfg;

/**
 * Define the H.264 and H.265 channel ROI attribute
 */
typedef struct {
	IMPEncoderROICfg roi[IMP_ENC_ROI_WIN_COUNT];	/**< configuration of the fixed 16 ROI slots */
} IMPEncoderROIAttr;

/**
 * Define the Map ROI QP values at different targets
 *
 * @attention In indirect mapping mode, each mapdata byte uses the same
 * packed format as direct Map ROI: bits[7:6] store @ref IMPEncoderQPMode and
 * bits[5:0] store the 6-bit QP value. For relative QP, store the signed value
 * in 6-bit two's-complement form, for example (qp & 0x3f). Use relative QP
 * in [-26, 25] and absolute QP in [1, 51].
 */
typedef struct {
	uint8_t *mapdata;	/**< target QP mapping table used by indirect mapping; must remain valid during the call */
	uint32_t length;	/**< mapping table length; callers should keep it no greater than NR_MAX_MAPPING_CATEGORY according to the constraint meaning */
} IMPEncoderMappingList;

/**
 * Define the Map ROI type of mapping
 */
typedef enum {
	IMP_MAPPINGTYPE_DIRECT,		/**< Direct mapping */
	IMP_MAPPINGTYPE_DEVIOUS,	/**< Devious mapping */
	IMP_MAPPINGTYPE_BUTT,		/**< Boundary value; valid parameters must be less than this value and this value is not a valid mapping type */
} IMPEncoderMappingType;

/**
 * Define H.264 and H.265 channel Map ROI attribute
 *
 * @remarks Direct mode (IMP_MAPPINGTYPE_DIRECT) expects every byte in map
 * to be packed as ((mode & 0x03) << 6) | (qp & 0x3f), where mode is one of
 * @ref IMPEncoderQPMode. The sample code uses relative QP values such as -10 by
 * storing (qp & 0x3f). Use relative QP in [-26, 25] and absolute QP in
 * [1, 51].
 * @remarks Indirect mode (IMP_MAPPINGTYPE_DEVIOUS) expects every byte in
 * map to be a target/category index. The implementation replaces each index
 * with list->mapdata[index] before passing the map to the codec library.
 * @remarks mapSize is the number of bytes in map. The sample computes it
 * from the macroblock grid (ceil(width / 16) * ceil(height / 16)).
 *
 * @attention Direct ROI and Map ROI are alternative ways to configure ROI; do
 * not enable both for the same channel workflow.
 */
typedef struct {
	uint8_t*				map;		/**< pointer to the Map ROI attribute array; it must not be NULL and must be readable/writable during the call; indirect mapping rewrites it in place */
	uint32_t				mapSize;	/**< Map ROI attribute array size; interpreted by the codec library together with map */
	IMPEncoderMappingType	type;		/**< mapping type; indirect mapping is translated with IMPEncoderMappingList */
	int32_t					reserved;	/**< Reserved parameters */
} IMPEncoderMapRoiCfg;

/**
 * Define H.264 and H.265 channel QpgAI attribute
 */
typedef struct {
	uint8_t*				map;			/**< Pointer to Qpg AI attribute array; must remain valid during the call */
	uint32_t				width;			/**< Algorithm output width */
	uint32_t				height;			/**< Algorithm output height */
	uint8_t					foreBackMode;	/**< Intelligent encoding mode, range: [0,2], 0:default effect, 1:save bitrate, 2:enhance quality */
	uint8_t					markLvl;		/**< Intelligent encoding mode, range: [0,3], only AVBR, SMART mode */
	int32_t					reserved;		/**< Reserved parameter */
} IMPEncoderQpgAICfg;

/**
 * Define H.264 and H.265 channel process strategy of ratecontrol super frame
 */
typedef enum {
    IMP_RC_SUPERFRM_NONE        = 0,    /**< no strategy (supported) */
    IMP_RC_SUPERFRM_DISCARD     = 1,    /**< drop super frame; unsupported */
    IMP_RC_SUPERFRM_REENCODE    = 2,    /**< reencoder super frame (supported), default, and only effective when bufShare is not enabled */
    IMP_RC_SUPERFRM_BUTT        = 3,    /**< Super-frame mode boundary value; not a valid mode */
} IMPEncoderSuperFrmMode;

/**
 * Define H.264 and H.265 channel priority type of ratecontrol
 */
typedef enum {
    IMP_RC_PRIORITY_RDO                 = 0,    /**< rdo priority */
    IMP_RC_PRIORITY_BITRATE_FIRST       = 1,    /**< target frame rate first */
    IMP_RC_PRIORITY_FRAMEBITS_FIRST     = 2,    /**< super frame threshold first */
    IMP_RC_PRIORITY_BUTT                = 3,    /**< Rate-control priority boundary value; not a valid priority */
} IMPEncoderRcPriority;

/**
 * Define H.264 and H.265 channel Paramete of super frame process strategy
 */
typedef struct {
    IMPEncoderSuperFrmMode      superFrmMode;       /**< super frame process strategy, default:IMP_RC_SUPERFRM_NONE  */
    uint32_t                    superIFrmBitsThr;   /**< super I frame threshold, default: bufSize*8 */
    uint32_t                    superPFrmBitsThr;   /**< super P frame threadhold, default:super I frame threshold divide by 1.4 */
    uint32_t                    superBFrmBitsThr;   /**< super B frame threadhold, default:super P frame threshold divide by 1.3 */
    IMPEncoderRcPriority        rcPriority;         /**< priority of ratecontrol, default: RDO */
	uint8_t 					maxReEncodeTimes; 	/**< maximum Re-Encode Times, only valid in IMP_RC_SUPERFRM_REENCODE mode, range:[1,3] */
} IMPEncoderSuperFrmCfg;

/**
 * Define H.264 encoder channel chroma quantization struct
 */
typedef struct {
    int         chroma_qp_index_offset;     /**< refer to  H.264 prococol, system default value is 0; range:[-12, 12] */
} IMPEncoderH264TransCfg;

/**
 * Define H.265 encoder channel chroma quantization struct
 */
typedef struct {
    int         chroma_cr_qp_offset;     /**< refer to  H.265 prococol, system default value is 0; range:[-12, 12] */
    int         chroma_cb_qp_offset;     /**< refer to  H.265 prococol, system default value is 0; range:[-12, 12] */
} IMPEncoderH265TransCfg;

/**
 * Define macroblock ratecontrol mode struct
 * @attention Pass only the values defined by this enum to the current Set API.
 */
typedef enum {
	ENC_MBQP_AUTO        = 0,    /**< Automatically select macroblock level encoding control mode (default) */
	ENC_MBQP_MAD         = 1,    /**< Enable MAD mode */
	ENC_MBQP_TEXT        = 2,    /**< Enable TEXT mode */
	ENC_MBQP_ROWRC       = 3,    /**< Enable ROWRC mode */
	ENC_MBQP_MAD_ROWRC   = 4,    /**< Enable MAD mode and ROWRC mode */
	ENC_MBQP_TEXT_ROWRC  = 5,    /**< Enables TEXT mode and ROWRC mode */
} IMPEncoderQpgMode;

/**
 * Define the H.265 channel SRD configuration structure
 */
typedef struct {
	bool            enable; 	/**< Whether to enable SRD function */
	uint8_t         level;		/**< SRD function level, the higher the level, the lower the bitrate of static scene, range: [0,3] */
} IMPEncoderSrdCfg;

/**
 * Define unbound encoding mode output structure
 */
typedef struct {
	void *outAddr;			/**< Caller-provided destination buffer for the encoded bitstream; must remain valid during the call */
	uint32_t outLen;		/**< Input: size of outAddr in bytes; Output: encoded stream length written */
} IMPEncoderYuvOut;

/**
 * Define the unbound encoding mode input structure
 */
typedef struct {
	IMPPayloadType type;			/**< Encoding type; must be PT_H264 or PT_H265 */
	IMPEncoderAttrRcMode mode;		/**< Rate-control mode; must match type */
	IMPEncoderFrmRate outFrmRate;	/**< Output frame rate; if zero, the current implementation falls back to 25/1, but callers should set it explicitly */
	uint32_t maxGop;				/**< GOP length; must be greater than 0 and is aligned by the current implementation to the output frame rate */
} IMPEncoderYuvIn;

/**
 * Define kernel decode struct
 */
typedef struct {
	IMPPayloadType		type;			/**< Stream type, filled by the SDK */
	uint32_t			bufAddr;		/**< Mapped virtual address of the stream buffer, filled by the SDK */
	uint32_t			bufLen;			/**< Total stream buffer length in bytes */
	uint32_t			strmCnt;		/**< Total frame count in the current batch */
	uint32_t			index;			/**< Current stream index */
	uint32_t			strmAddr;		/**< Current stream virtual address; invalid after Release */
	uint32_t			strmLen;		/**< Current stream length in bytes */
	int64_t				timestamp;		/**< Current stream timestamp, uint: us */
	IMPRefType			refType;		/**< Current stream ref type */
	IMPEncoderPack		*pack;			/**< Current stream packet structure; points to SDK static storage and is overwritten by the next GetStream on the same channel */
	uint32_t			packCount;		/**< Number of all packets in the current bitstream */
} IMPEncoderKernEncOut;

/**
 * Define H.264 and H.265 Vui AspectRatio struct
 */
typedef struct {
	uint8_t				aspect_ratio_info_present_flag;	/**< Aspect-ratio information present flag */
	uint8_t				aspect_ratio_idc;					/**< Aspect-ratio identifier */
	uint8_t				overscan_info_present_flag;		/**< Overscan information present flag */
	uint8_t				overscan_appropriate_flag;		/**< Overscan appropriate flag */
	uint16_t			sar_width;						/**< Sample aspect-ratio width */
	uint16_t			sar_height;						/**< Sample aspect-ratio height */
} IMPEncoderVuiAspectRatio;

/**
 * Define H.264 and H.265 Vui VideoSignal struct
 */
typedef struct {
	uint8_t				video_signal_type_present_flag;		/**< Video signal type present flag */
	uint8_t				video_format;						/**< Video format */
	uint8_t				video_full_range_flag;				/**< Full-range video signal flag */
	uint8_t				colour_description_present_flag;	/**< Colour description present flag */
	uint8_t				colour_primaries;					/**< Colour primaries identifier */
	uint8_t				transfer_characteristics;			/**< Transfer characteristics identifier */
	uint8_t				matrix_coefficients;				/**< Matrix coefficients identifier */
} IMPEncoderVuiVideoSignal;

/**
 * Define H.264 and H.265 Vui BitstreamRestriction struct
 */
typedef struct {
	uint8_t				bitstream_restriction_flag;		/**< Bitstream restriction present flag */
} IMPEncoderVuiBitstreamRestric;

/**
 * Define H.264 Vui TimeInfo struct
 */
typedef struct {
	uint8_t				timing_info_present_flag;	/**< Timing information present flag */
	uint8_t				fixed_frame_rate_flag;		/**< Fixed frame-rate flag */
	uint32_t			num_units_in_tick;			/**< Number of time units in one tick */
	uint32_t			time_scale;					/**< Time scale */
} IMPEncoderH264VuiTimeInfo;

/**
 * Define H.265 Vui TimeInfo struct
 */
typedef struct {
	uint32_t			timing_info_present_flag;			/**< Timing information present flag */
	uint32_t			num_units_in_tick;					/**< Number of time units in one tick */
	uint32_t			time_scale;							/**< Time scale */
	uint32_t			num_ticks_poc_diff_one_minus1;	/**< Number of ticks for POC difference minus 1 */
} IMPEncoderH265VuiTimeInfo;

/**
 * Define H.264 Vui struct
 */
typedef struct {
	IMPEncoderVuiAspectRatio			vuiAspectRatio;			/**< VUI aspect-ratio information */
	IMPEncoderH264VuiTimeInfo			vuiTimeInfo;				/**< H.264 VUI timing information */
	IMPEncoderVuiVideoSignal			vuiVideoSignal;			/**< VUI video-signal information */
	IMPEncoderVuiBitstreamRestric		vuiBitstreamRestric;		/**< VUI bitstream restriction information */
} IMPEncoderH264Vui;

/**
 * Define H.265 Vui struct
 */
typedef struct {
	IMPEncoderVuiAspectRatio			vuiAspectRatio;			/**< VUI aspect-ratio information */
	IMPEncoderH265VuiTimeInfo			vuiTimeInfo;				/**< H.265 VUI timing information */
	IMPEncoderVuiVideoSignal			vuiVideoSignal;			/**< VUI video-signal information */
	IMPEncoderVuiBitstreamRestric		vuiBitstreamRestric;		/**< VUI bitstream restriction information */
} IMPEncoderH265Vui;

/**
 * Define H.264 and H.265 GDR struct
 */
typedef struct {
	bool		enable;					/**< true:enable GDR mode,false:disable GDR mode */
	int			gdrCycle;				/**< The interval between GDR P frames (similar to GOP size), range:[3,65535]; when enabled, out-of-range values are replaced with 120 */
	int			gdrFrames;				/**< The number of P-frames split from I-frames, range:[2,10]; when enabled, out-of-range values are replaced with 6 */
} IMPEncoderGDRCfg;

/**
 * Define H.264 and H.265 Pskip struct
 */
typedef struct {
	bool		enable;					/**< true:enable adaptive pskip mode,false:disable adaptive pskip mode */
	int			pskipMaxFrames;			/**< Maximum P-frame count in skip mode; must be greater than 0 when enable is true */
	int			pskipThr;				/**< Pskip threshold; when enable is true, must be non-negative */
} IMPEncoderPskipCfg;

/**
 * Define the H.264 and H.265 motion-quality optimization config
 */
typedef struct {
	bool		enable;					/**< true: enable motion quality optimization, false: disable motion quality optimization */
	int			level;					/**< Motion quality optimization level; when enable is true, range:[0, 3]; higher levels improve quality and can reduce frame rate */
} IMPEncoderMotionQuality;

/**
 * @fn int IMP_Encoder_CreateGroup(int encGroup)
 *
 * Create encode Group
 *
 * @param[in] encGroup Group number,range:[0, @ref NR_MAX_ENC_GROUPS - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark One group supports only one resolution. A group can hold at most
 * @ref NR_MAX_ENC_CHN_IN_GROUP encoder channels.
 *
 * @attention Call this after IMP_System_Init succeeds and before
 * IMP_Encoder_RegisterChn. One group normally corresponds to one input
 * resolution path, and the system binding from FrameSource/OSD to Encoder should
 * be created after the group exists.
 * @attention The call fails if the specified group already exists. The caller
 * must enforce 0 <= encGroup < NR_MAX_ENC_GROUPS; the current implementation
 * checks only the upper bound, so a negative group ID can cause invalid array
 * access.
 */
int IMP_Encoder_CreateGroup(int encGroup);

/**
 * @fn int IMP_Encoder_DestroyGroup(int encGroup)
 *
 * destroy the encoding Group
 *
 * @param[in] encGroup Group number,range:[0, @ref NR_MAX_ENC_GROUPS - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Before destroying a group, make sure it is no longer part of a running
 * binding path. The recommended sequence is to stop related encoder channels,
 * unbind the system path, unregister channels, and then destroy the group.
 *
 * @attention The group must have been created, otherwise the call fails. This API
 * does not automatically stop or destroy channels registered to the group.
 */
int IMP_Encoder_DestroyGroup(int encGroup);

/**
 * @fn int IMP_Encoder_SetDefaultParam(IMPEncoderCHNAttr *chnAttr, IMPEncoderProfile profile, IMPEncoderRcMode rcMode, uint16_t uWidth, uint16_t uHeight, uint32_t frmRateNum, uint32_t frmRateDen, uint32_t uGopLength, uint32_t uBufSize, int iInitialQP, uint32_t uTargetBitRate);
 *
 * Set encoding default properties.
 *
 * @param[out] chnAttr struct for encoding.
 * @param[in]  profile encoding profile.
 * @param[in]  rcMode  rate control mode.
 * @param[in]  uWidth  encoding width in pixels.
 * @param[in]  uHeight encoding height in pixels.
 * @param[in]  frmRateNum encoding fps num.
 * @param[in]  frmRateDen encoding fps den; must be non-zero.
 * @param[in]  uGopLength GOP length in frames.
 * @param[in]  uBufSize stream buf size in bytes; pass 0 to let IMP choose the default size.
 * @param[in]  iInitialQP initialize QP; used as the fixed QP for JPEG/FIXQP.
 * @param[in]  uTargetBitRate target bitrate in kbps; unused for JPEG/FIXQP.
 *
 * @retval 0 success.
 * @retval not 0 failure.
 *
 * @remarks The function clears and overwrites the whole chnAttr object with a default template; back up existing fields first if they must be preserved.
 * @remarks Only JPEG/H.264/H.265 and FIXQP/CBR/VBR/SMART/CVBR/AVBR/QVBR are supported here; JPEG supports FIXQP only, and QVBR is supported only on PRJ009 and PRJ010.
 * @remarks H.264/H.265 channel creation reduces the frame-rate fraction again; if the numerator or denominator is 0, the create path falls back to 25/1.
 * @remarks Stream-buffer size, GOP, and related fields may still be adjusted later by IMP_Encoder_CreateChn according to platform rules.
 *
 * @attention chnAttr must not be NULL, and frmRateDen must not be 0.
 */
int IMP_Encoder_SetDefaultParam(IMPEncoderCHNAttr *chnAttr, IMPEncoderProfile profile, IMPEncoderRcMode rcMode, uint16_t uWidth, uint16_t uHeight, uint32_t frmRateNum, uint32_t frmRateDen, uint32_t uGopLength, uint32_t uBufSize, int iInitialQP, uint32_t uTargetBitRate);

/**
 * @fn int IMP_Encoder_CreateChn(int encChn, const IMPEncoderCHNAttr *attr)
 *
 * create encoding channel
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] attr encode channel attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark An encoder channel contains encoder attributes and rate-control attributes.
 * @remark Choose the payload type first, then fill the matching codec-specific fields.
 * @remark If the stream-buffer count is not preset with IMP_Encoder_SetMaxStreamCnt, the API defaults to 1 buffer for JPEG and @ref NR_MAX_ENC_CHN_STREAM buffers for non-JPEG channels.
 * @remark When attr->encAttr.bufSize is 0, IMP recalculates it internally; for non-JPEG channels an undersized value is raised into an acceptable range, and on some SoC/configuration paths JPEG may still be capped by platform limits.
 * @remark Motion-quality related configuration currently has practical effect only on H.265 channels.
 * @remark QVBR is supported only on PRJ009 and PRJ010; other platforms return IMP_ERR_ENC_NOT_SUPPORT.
 * @remark The API copies the whole attr object, so the caller may release or
 * reuse the original structure after the call returns.
 *
 * @attention attr must be valid and fully initialized field by field.
 * encChn must satisfy 0 <= encChn < NR_MAX_ENC_CHN.
 */
int IMP_Encoder_CreateChn(int encChn, const IMPEncoderCHNAttr *attr);

/**
 * @fn int IMP_Encoder_DestroyChn(int encChn)
 *
 * destroy encode Channel
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark If the channel is still receiving pictures, the API first calls
 * IMP_Encoder_StopRecvPic; if the channel is still registered to a group, it
 * then calls IMP_Encoder_UnRegisterChn.
 *
 * @attention Destroying an uncreated channel fails. Applications should still
 * explicitly stop receiving, drain and release obtained streams, unbind the
 * system path, and then destroy the channel. Any unreleased stream pointers
 * become invalid after destruction.
 */
int IMP_Encoder_DestroyChn(int encChn);

/**
 * @fn int IMP_Encoder_GetChnAttr(int encChn, IMPEncoderCHNAttr *const attr)
 *
 * get encode channel attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] attr encode channel attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Before returning, the API synchronizes the current RC-mode settings
 * and copies the whole channel attribute object.
 *
 * @attention attr must be a valid output pointer, and the channel must
 * already be created.
 */
int IMP_Encoder_GetChnAttr(int encChn, IMPEncoderCHNAttr *const attr);

/**
 * @fn int IMP_Encoder_RegisterChn(int encGroup, int encChn)
 *
 * register encode channel to Group
 *
 * @param[in] encGroup encode group num, range:[0, @ref NR_MAX_ENC_GROUPS - 1]
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The current implementation inserts the channel into the first empty
 * slot of the group and increments the group's registered-channel count.
 *
 * @attention Registering an uncreated channel fails.
 * @attention The caller must successfully create encGroup with
 * IMP_Encoder_CreateGroup first; the current implementation does not explicitly
 * check whether the group has been created.
 * @attention The caller must ensure the channel is not already registered to
 * another group and the target group is not full; the current implementation
 * does not explicitly check duplicate registration or a full group. Violating
 * these preconditions can leave group state inconsistent.
 */

int IMP_Encoder_RegisterChn(int encGroup, int encChn);
/**
 * @fn int IMP_Encoder_UnRegisterChn(int encChn)
 *
 * unregister encode channel from group
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The API mainly detaches the channel from its group and clears the registered flag; do not treat it as a full channel reset or an explicit flush of every buffered stream frame.
 * @remark Stop receiving pictures first, then use IMP_Encoder_Query / IMP_Encoder_GetStream / IMP_Encoder_ReleaseStream to drain or release all generated streams before unregistering.
 *
 * @attention To unregister uncreated channel will return failure.
 * @attention The API assumes the channel is already registered to a group and no longer receiving pictures; do not call this API before those preconditions are met.
 */
int IMP_Encoder_UnRegisterChn(int encChn);

/**
 * @fn int IMP_Encoder_StartRecvPic(int encChn)
 *
 * start encode channel to receive frames
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The channel can encode only after receiving is enabled; repeated calls currently return success directly.
 * @remark Before starting, the API walks the upstream binding relationship and expects it to resolve to a FrameSource node, typically in a FrameSource/OSD -> Encoder pipeline.
 * @remark A successful start also resets one pending IDR request and switches the channel into receiving state.
 *
 * @attention uncreated channel will cause failure
 * @attention The channel must be registered to a group and the system binding
 * path must already be configured before this call; the current implementation
 * directly uses the channel group pointer, so do not call this for an
 * unregistered channel.
 * @attention Starting fails if the upstream binding relationship cannot be
 * traced back to FrameSource.
 */
int IMP_Encoder_StartRecvPic(int encChn);

/**
 * @fn int IMP_Encoder_StopRecvPic(int encChn)
 *
 * stop encode channel to receive frames
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark This API can be called repeatedly without reporting an error for an already stopped channel.
 * @remark The API stops accepting new input first, then tries to wait for in-flight encoding to finish and internally drains remaining old streams.
 * @remark For a clearer boundary before consuming only fresh output, call IMP_Encoder_FlushStream after stopping.
 *
 * @attention stop uncreated channel will cause failure
 * @attention Call this only after the channel has been registered to a group;
 * the current implementation directly uses the channel group pointer, so do not
 * call this for an unregistered channel.
 */
int IMP_Encoder_StopRecvPic(int encChn);

/**
 * @fn int IMP_Encoder_Query(int encChn, IMPEncoderCHNStat *stat)
 *
 * query encode channel state
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] stat encode channel stat pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The API returns a snapshot of the current channel status; it does not actively refresh hardware state.
 *
 * @attention stat must be a valid output pointer, and the channel must
 * already be created.
 */
int IMP_Encoder_Query(int encChn, IMPEncoderCHNStat *stat);

/**
 * @fn int IMP_Encoder_GetStream(int encChn, IMPEncoderStream *stream, bool blockFlag)
 *
 * Get encode bitstream
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] stream Bitstream structure pointer; must not be NULL.
 * @param[in] blockFlag Whether to block when taking an already-ready stream from the internal semaphore path. 0: short retry, 1: block.
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Each successful call returns one encoded frame.
 * @remark On success, stream->pack points to an internal packet array managed by the encoder. Treat it as read-only and pass it back unchanged to IMP_Encoder_ReleaseStream.
 * @remark If the user does not fetch streams for a long time, the internal stream buffer becomes full and later input pictures are dropped until enough buffered data is released.
 * @remark For H.264 and H.265, one frame may contain multiple packets.
 * @remark For JPEG, one frame usually contains a single packet with the complete JPEG file.
 * @remark For non-JPEG channels, a successful call also fills stream->refType.
 * @remark The current implementation first waits until the channel event count
 * becomes positive. Therefore, setting blockFlag to 0 alone does
 * not guarantee an immediate return. If timeout semantics are required, call
 * IMP_Encoder_PollingStream successfully first, then call this API.
 * @remark When blockFlag is 0, only the internal semaphore acquisition after an
 * event is already present uses a few short retries; this is not a complete
 * non-blocking stream-get API.
 *
 * Example:
 * @code
 * int ret;
 * ret = IMP_Encoder_PollingStream(ENC_H264_CHANNEL, 1000); //Polling the bitstream buffer
 * if (ret < 0) {
 *     printf("Polling stream timeout\n");
 *     return -1;
 * }
 *
 * IMPEncoderStream stream;
 * ret = IMP_Encoder_GetStream(ENC_H264_CHANNEL, &stream, 1); //get a frame stream; block mode
 * if (ret < 0) {
 *     printf("Get Stream failed\n");
 *     return -1;
 * }
 *
 * int i, nr_pack = stream.packCount;
 * for (i = 0; i < nr_pack; i++) {        //save each package of the frame stream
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
 * @attention The caller must pass a valid non-NULL stream pointer.
 * @attention Always call IMP_Encoder_ReleaseStream after a successful
 * acquisition, including error paths where writing or sending the stream fails.
 * @attention If the channel has not been created, the call fails.
 */
int IMP_Encoder_GetStream(int encChn, IMPEncoderStream *stream, bool blockFlag);

/**
 * @fn int IMP_Encoder_ReleaseStream(int encChn, IMPEncoderStream *stream)
 *
 * release the bitstream buffer
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] stream Bitstream structure pointer; must not be NULL.
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark This API must be paired with IMP_Encoder_GetStream. Release the obtained stream promptly, otherwise the internal stream buffer may become full and stall later encoding.
 * @remark Release in FIFO order and pass back the original stream->pack pointer and matching frame information exactly as returned by IMP_Encoder_GetStream; do not synthesize or copy a temporary stream object for release.
 * @remark The API expects the supplied stream to match a previously fetched stream one-to-one; using the wrong channel, a copied/synthetic stream, or a mismatched pack pointer fails.
 * @remark After the channel is unregistered, every unreleased stream becomes invalid and must no longer be used or released.
 *
 * @attention Pass back the original still-valid stream object that belongs to encChn.
 * @attention If the channel has not been created, the call fails.
 * @attention Releasing an invalid, stale, or out-of-order stream fails.
 */
int IMP_Encoder_ReleaseStream(int encChn, IMPEncoderStream *stream);

/**
 * @fn int IMP_Encoder_PollingStream(int encChn, uint32_t timeoutMsec)
 *
 * Polling bitstream buffer
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] timeoutMsec Polling timeout in ms; in the current implementation, 0 waits forever rather than returning immediately.
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Call this API before IMP_Encoder_GetStream to wait until at least one frame is available.
 * @remark Timeout returns IMP_ERR_ENC_OVERTIME.
 *
 * @attention The channel must already be created and registered to a group.
 */
int IMP_Encoder_PollingStream(int encChn, uint32_t timeoutMsec);

/**
 * @fn int IMP_Encoder_GetFd(int encChn)
 *
 * Get encode channel's device file descriptor handler
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval >=0 success, return the file descriptor
 * @retval <0  failure
 *
 * @remark when getting mult channel's bitstream in one place, IMP_Encoder_PollingStream may be not suitable,
 * the descriptor can be used with select, poll, or an equivalent mechanism to wait for encoding completion.
 * @remark uncreated channel will cause failure
 *
 * @attention The returned descriptor is owned by the SDK. Use it only for
 * waiting; do not close it in application code.
 */
int IMP_Encoder_GetFd(int encChn);

/**
 * @fn int IMP_Encoder_RequestIDR(int encChn)
 *
 * Request an IDR frame
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark This requests an IDR for a near-future encoded frame; it does not force an immediate IDR output.
 *
 * @attention Use this API only for H.264 and H.265 channels; do not call it for
 * JPEG channels.
 * @attention The channel must already be created. Prefer calling it after
 * IMP_Encoder_StartRecvPic while the channel is receiving pictures. The current
 * implementation only sets one pending IDR request flag and does not guarantee an
 * immediate IDR frame after this function returns.
 */
int IMP_Encoder_RequestIDR(int encChn);

/**
 * @fn int IMP_Encoder_FlushStream(int encChn)
 *
 * Flush old bitstream buffered in the encoder
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The API first requests an IDR, then repeatedly queries, gets, and releases the unread buffered frames that existed at that time so later processing can continue from fresh output.
 *
 * @attention The channel must already be created. If unread stream frames exist,
 * the channel must also remain registered to a group, otherwise the internal
 * polling path fails.
 * @attention This API does not release streams already obtained by the caller
 * and not yet returned.
 */
int IMP_Encoder_FlushStream(int encChn);

/**
 * @fn int IMP_Encoder_SetMaxStreamCnt(int encChn, int nrMaxStream)
 *
 * Set bitstream buffer number
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] nrMaxStream bitstream buffer num,range:[1, @ref NR_MAX_ENC_CHN_STREAM]
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark The number of stream buffers is fixed when the channel is created, so this API must be called before IMP_Encoder_CreateChn.
 * @remark If this API is not called first, the API defaults to 1 buffer for JPEG and @ref NR_MAX_ENC_CHN_STREAM buffers for non-JPEG channels.
 *
 * @attention Calling this after the channel has been created fails.
 */
int IMP_Encoder_SetMaxStreamCnt(int encChn, int nrMaxStream);

/**
 * @fn int IMP_Encoder_GetMaxStreamCnt(int encChn, int *nrMaxStream)
 *
 * Get bitstream buffer number
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] nrMaxStream bitstream buffer num pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @attention nrMaxStream must be a valid non-NULL output pointer.
 * @attention The channel must already be created, and callers must guarantee
 * 0 <= encChn < NR_MAX_ENC_CHN.
 */
int IMP_Encoder_GetMaxStreamCnt(int encChn, int *nrMaxStream);

/**
 * @fn int IMP_Encoder_SetChnCrop(int encChn, const IMPEncoderCropCfg *pstCropCfg).
 *
 * Set encoding channel clipping properties
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstCropCfg Crop properties; must be a valid pointer.
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Calling this API will set the cropping function properties of the channel, which will take effect in the next IDR or P frame.
 * @remark x, y, w, and h must be even, and the crop rectangle must satisfy x + w <= channel width and y + h <= channel height.
 * @remark JPEG channels are outside the valid scope of this API; use it only for H.264/H.265 channel crop configuration.
 *
 * @attention pstCropCfg must be a non-NULL pointer.
 * @attention This API is only applicable to H.264 and H.265 encoded channels
 */
int IMP_Encoder_SetChnCrop(int encChn, const IMPEncoderCropCfg *pstCropCfg);

/**
 * @fn int IMP_Encoder_GetChnCrop(int encChn, IMPEncoderCropCfg *pstCropCfg).
 *
 * Get encoding channel clipping properties
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstCropCfg Crop properties; must be a valid output pointer.
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark Calling this API will obtain the cropping function properties of the channel, and calling this API requires that the channel already exists.
 * @remark JPEG channels are outside the valid query scope of this API; use it only to query H.264/H.265 channel crop configuration.
 *
 * @attention pstCropCfg must be a non-NULL output pointer.
 * @attention This API is only applicable to H.264 and H.265 encoded channels
 */
int IMP_Encoder_GetChnCrop(int encChn, IMPEncoderCropCfg *pstCropCfg);

/**
 * @fn int IMP_Encoder_SetChnAttrRcMode(int encChn, const IMPEncoderAttrRcMode *pstRcModeCfg).
 *
 * Set encoding channel rate controller mode attribute(s)
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstRcModeCfg encode channel rate-control mode attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark This function configures the current Channel rate controller attribute(s) until it is deactivated,  \n
 * the channel should be created before calling this function.
 * @remark This API overwrites the current RC-mode parameters according to
 * pstRcModeCfg->rcMode. To change only a few fields, call Get first, modify the
 * matching union member, then Set, otherwise uninitialized fields can overwrite
 * the current configuration.
 *
 * @attention pstRcModeCfg must be valid, rcMode supports only fixqp/cbr/vbr/avbr/cvbr/smart/qvbr, and the union member must match the channel's encoding type.
 * @attention this API only used to H.264 and H.265 channel
 * @attention this API can set all rc parameters dynamically
 */
int IMP_Encoder_SetChnAttrRcMode(int encChn, const IMPEncoderAttrRcMode *pstRcModeCfg);

/**
 * @fn int IMP_Encoder_GetChnAttrRcMode(int encChn, IMPEncoderAttrRcMode *pstRcModeCfg).
 *
 * Get encode channel rate controller mode attribute(s)
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstRcModeCfg encode channel rate-control mode attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark this function gets the mode attribute(s) of the current Channel rate controller. \n
 * The channel must have been created before calling this function.
 *
 * @attention pstRcModeCfg must be a valid output pointer.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetChnAttrRcMode(int encChn, IMPEncoderAttrRcMode *pstRcModeCfg);

/**
 * @fn int IMP_Encoder_GetChnEncType(int encChn, IMPPayloadType *payLoadType)
 *
 * Get encode channel protocol type
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] payLoadType return encode channel protocol type
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 *
 * @attention payLoadType must be a valid output pointer.
 */
int IMP_Encoder_GetChnEncType(int encChn, IMPPayloadType *payLoadType);

/**
 * @fn int IMP_Encoder_SetChnFrmRate(int encChn, const IMPEncoderFrmRate *pstFps)
 *
 * Set encode channel framerate controlled attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstFps framerate control attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark this function can reset encode frame rate attribute(s), and it will take effect at the next GOP(delay to be effective:1s).
 * @remark When changing the Sensor frame rate at runtime through
 * IMP_ISP_Tuning_SetSensorFPS(), coordinate the encoder output frame rate
 * through this API and call IMP_FrameSource_GetChnAttr() to verify the
 * effective FrameSource output frame rate.
 * @remark The channel must have been created before calling this function.
 * @remark The current implementation copies and reduces the input value, then
 * stores it; it does not retain pstFps, so the caller may release or reuse it
 * after return.
 *
 * @attention pstFps must be valid, and both frmRateNum and frmRateDen must be non-zero.
 * @attention this API only used to H.264 and H.265 channel
 * @attention this API can use dynamically
 */
int IMP_Encoder_SetChnFrmRate(int encChn, const IMPEncoderFrmRate *pstFps);

/**
 * @fn int IMP_Encoder_GetChnFrmRate(int encChn, IMPEncoderFrmRate *pstFps)
 *
 * Get encode channel framerate controlled attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstFps framerate control attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark this function gets the Channel 's frame rate control attribute(s). The channel must have been created before calling this function
 *
 * @attention pstFps must be a valid output pointer.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetChnFrmRate(int encChn, IMPEncoderFrmRate *pstFps);

/**
 * @fn int IMP_Encoder_SetChnBitRate(int encChn, int iTargetBitRate, int iMaxBitRate)
 *
 * Dynamically set bit rate control properties
 *
 * @param[in] encChn encoding channel number, value range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] iTargetBitRate target bitrate in "kbit/s"; must be greater than 0.
 * @param[in] iMaxBitRate maximum bitrate in "kbit/s"; must be greater than 0.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks Calling this API will reset the encoder bitrate attribute, the bitrate attribute will take effect at the next GOP, with a maximum delay of 1 second to take effect, calling this API requires that the channel already exists.
 *
 * @attention This API cannot set the CVBR long-term bitrate. Only
 * iTargetBitRate is valid in CBR mode, and only iMaxBitRate is valid in other
 * RC modes.
 * @attention This API applies only to H.264 and H.265 encoding channels.
 * @attention This API can be called dynamically.
 */
int IMP_Encoder_SetChnBitRate(int encChn, int iTargetBitRate, int iMaxBitRate);

/**
 * @fn int IMP_Encoder_SetChnQpBounds(int encChn, int iMinQP, int iMaxQP);
 *
 * Dynamically sets the bitrate control attributes MaxQP and MinQP.
 *
 * @param[in] encChn encoding channel number, value range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[in] iMinQP MinQP value, range: [1, 51].
 * @param[in] iMaxQP MaxQP value, range: [1, 51]
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks Calling this API resets frame QP range.Calling this API requires that the channel already exists.
 *
 * @attention This API is only available for H.264 and H.265 encoding channels.
 * @attention 1 <= iMinQP <= iMaxQP is required; FIXQP mode and JPEG channels fail.
 * @attention This API can use dynamically
 */
int IMP_Encoder_SetChnQpBounds(int encChn, int iMinQP, int iMaxQP);

/**
 * @fn int IMP_Encoder_SetChnQpBoundsPerFrame(int encChn, int iMinQP_I, int iMaxQP_I, int iMinQP_P, int iMaxQP_P)
 *
 * Dynamically set the MaxQP and MinQP of the I and P frames.
 *
 * @param[in] encChn Encoding Channel number, range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] iMinQP_I I-frame MinQP value, range: [1, 51].
 * @param[in] iMaxQP_I I-frame MaxQP value, range: [1, 51].
 * @param[in] iMinQP_P P-frame MinQP value, range: [1, 51].
 * @param[in] iMaxQP_P P-frame MaxQP value, range: [1, 51].
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks Calling this API resets frame QP range.Calling this API requires that the channel already exists.
 *
 * @attention This API is only available for H.264 and H.265 encoding channels.
 * @attention iMinQP_I <= iMaxQP_I and iMinQP_P <= iMaxQP_P are required; in FIXQP mode, each frame type requires MinQP and MaxQP to be equal.
 * @attention This API can use dynamically
 */
int IMP_Encoder_SetChnQpBoundsPerFrame(int encChn, int iMinQP_I, int iMaxQP_I, int iMinQP_P, int iMaxQP_P);

/**
 * @fn int IMP_Encoder_SetChnMaxPictureSize(int encChn, uint32_t MaxPictureSize_I, uint32_t MaxPictureSize_P)
 *
 * Dynamically configure MaxPictureSize for I and P frames.
 *
 * @param[in] encChn Encoded Channel number, value range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[in] MaxPictureSize_I Maximum I-frame Size in "Kbits".
 * @param[in] MaxPictureSize_P Maximum P-frame size in "Kbits".
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks This API needs to be called after the channel is created.
 * @remarks MaxPictureSize_I and MaxPictureSize_P must be greater than 0, in Kbits.
 *
 * @attention This API is only available for H.264 and H.265 encoding channels.
 * @attention JPEG channels return failure.
 * @attention This API can use dynamically
 */
int IMP_Encoder_SetChnMaxPictureSize(int encChn, uint32_t MaxPictureSize_I, uint32_t MaxPictureSize_P);

/**
 * @fn int IMP_Encoder_SetChnROI(int encChn, const IMPEncoderROIAttr *pstVencRoiAttr)
 *
 * Set encoder channel ROI attribute
 *
 * @param[in] encChn encode channel number, range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencRoiAttr ROI attribute parameter; must be a valid pointer.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Calling this API sets the ROI attribute of the channel, and the channel must already exist.
 * @remark The encoder exposes 16 fixed ROI slots, and ROI rectangles take effect at 16x16 macroblock granularity.
 * @remark Rectangle points are sorted and divided by 16 before being passed as macroblock coordinates.
 * @remark This API pushes each ROI slot into the codec library and does not
 * retain pstVencRoiAttr; the caller may release or reuse the structure after return.
 *
 * @attention pstVencRoiAttr must not be NULL. JPEG channels return failure.
 * @attention This API only applies to H.264 and H.265 encoding channels.
 */
int IMP_Encoder_SetChnROI(int encChn, const IMPEncoderROIAttr *pstVencRoiAttr);

/**
 * @fn int IMP_Encoder_GetChnROI(int encChn, IMPEncoderROIAttr *pstVencRoiAttr)
 *
 * Get channel ROI attribute
 *
 * @param[in] encChn Encoded Channel number, value range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstVencRoiAttr ROI attribute parameter.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Calling this API gets the ROI attribute of the channel, and the channel must already exist.
 * @remark Returned ROI rectangles are the encoder's macroblock-aligned values.
 *
 * @attention pstVencRoiAttr must be a valid output pointer. JPEG channels return failure.
 * @attention This API is only available for H.264 and H.265 encoding channels.
 */
int IMP_Encoder_GetChnROI(int encChn, IMPEncoderROIAttr *pstVencRoiAttr);

/**
 * @fn int IMP_Encoder_SetChnMapRoi(int encChn, IMPEncoderMapRoiCfg *pstVencMapRoiCfg, IMPEncoderMappingList *list)
 *
 * Set the channel Map ROI attribute
 *
 * @param[in] encChn encode channel number, range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencMapRoiCfg Map ROI attribute parameter; must be a valid pointer.
 * @param[in] list Algorithm output mapping table; used only with IMP_MAPPINGTYPE_DEVIOUS.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Calling this API sets the Map ROI attribute of the channel, and the channel must already exist.
 * @remark pstVencMapRoiCfg->map must not be NULL. type supports only IMP_MAPPINGTYPE_DIRECT and IMP_MAPPINGTYPE_DEVIOUS.
 * @remark When type is IMP_MAPPINGTYPE_DEVIOUS, the map is translated through list->mapdata, and the current implementation rewrites pstVencMapRoiCfg->map in place.
 * @remark pstVencMapRoiCfg->map must remain valid during the call; do not
 * release or reuse the buffer before this function returns.
 *
 * @attention pstVencMapRoiCfg must be non-NULL. For indirect mapping, list and list->mapdata must be valid.
 * @attention For indirect mapping, list->length should not exceed
 * NR_MAX_MAPPING_CATEGORY, and every category index in map should be less than
 * NR_MAX_MAPPING_CATEGORY. On PRJ007/PRJ008/PRJ009/PRJ010 platforms,
 * NR_MAX_MAPPING_CATEGORY is 16; callers must avoid passing the boundary value
 * itself.
 * @attention This API is only available for H.264 and H.265 encoding channels.
 */
int IMP_Encoder_SetChnMapRoi(int encChn, IMPEncoderMapRoiCfg *pstVencMapRoiCfg, IMPEncoderMappingList *list);

/**
 * @fn int IMP_Encoder_SetChnQpgAIEnable(int encChn, int enable)
 *
 * Set channel Qpg AI enable
 *
 * @param[in] encChn encoding Channel number, range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] enable AI function enable
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Enabling this function will occupy additional rmem memory; for details, refer to the Memory Calculation Table.
 * @remark This interface must be called before channel creation, and this function is disabled by default.
 * @remark IMP_Encoder_SetChnQpgAI can only take effect after this interface is called to enable it.
 * @remark enable is treated as a boolean; any non-zero value is collapsed to 1.
 *
 * @attention This API only applies to H.264 and H.265 encoding channels.
 */
int IMP_Encoder_SetChnQpgAIEnable(int encChn, int enable);

/**
 * @fn int IMP_Encoder_SetChnQpgAI(int encChn, IMPEncoderQpgAICfg *pstVencQpgAICfg)
 *
 * Set the channel Qpg AI attribute
 *
 * @param[in] encChn encoding Channel number, range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstVencQpgAICfg QpgAI attribute parameter
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Calling this API sets the Qpg AI attribute of the channel, calling this API requires that the channel already exists.
 * @remark IMP_Encoder_SetChnQpgAIEnable must have been called before channel creation; otherwise this API returns failure.
 * @remark pstVencQpgAICfg->map must remain valid during the call; do not
 * release or reuse the buffer before this function returns.
 *
 * @attention pstVencQpgAICfg must not be NULL, and pstVencQpgAICfg->map must point to valid data. JPEG channels return failure.
 * @attention This API is only available for H.264 and H.265 encoding channels.
 */
int IMP_Encoder_SetChnQpgAI(int encChn, IMPEncoderQpgAICfg *pstVencQpgAICfg);

/**
 * @fn int IMP_Encoder_SetGOPSize(int encChn, const IMPEncoderGOPSizeCfg *pstGOPSizeCfg)
 *
 * Set encoder channel gop attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstGOPSizeCfg GOPSize attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It sets the channel's GOPSize attribute(s), and the channel must have been created before calling this function.
 * @remark gopsize must be greater than 0. The current implementation stores the request first; the encoder thread later converts it according to output frame rate and applies it.
 *
 * @attention pstGOPSizeCfg must be non-NULL.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_SetGOPSize(int encChn, const IMPEncoderGOPSizeCfg *pstGOPSizeCfg);

/**
 * @fn int IMP_Encoder_GetGOPSize(int encChn, IMPEncoderGOPSizeCfg *pstGOPSizeCfg)
 *
 * Get encoder channel GOP attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstGOPSizeCfg GOPSize attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It gets the channel's GOPSize attribute(s), and the channel must have been created before calling this function.
 *
 * @attention pstGOPSizeCfg must be a valid output pointer. JPEG channels are
 * outside the effective query scope of this API.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetGOPSize(int encChn, IMPEncoderGOPSizeCfg *pstGOPSizeCfg);

/**
 * @fn int IMP_Encoder_SetChnFrmUsedMode(int encChn, const IMPEncoderAttrFrmUsed *pfrmUsedAttr)
 *
 * Set encoder channel input frame usage mode attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pfrmUsedAttr input frame usage mode attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It sets the channel's input frame usage mode attribute(s), and the channel must have been created before calling this function.
 * @remark The API stores the supplied structure. In reused/skip modes, frmUsedTimes should be greater than 0.
 *
 * @attention pfrmUsedAttr must not be NULL, and frmUsedMode must be a valid EncFrmUsedMode value.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_SetChnFrmUsedMode(int encChn, const IMPEncoderAttrFrmUsed *pfrmUsedAttr);

/**
 * @fn int IMP_Encoder_GetChnFrmUsedMode(int encChn, IMPEncoderAttrFrmUsed *pfrmUsedAttr)
 *
 * Get encoder channel input frame usage mode attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pfrmUsedAttr input frame usage mode attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It gets the channel's input frame usage mode attribute(s), and the channel must have been created before calling this function.
 *
 * @attention pfrmUsedAttr must be a valid output pointer.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetChnFrmUsedMode(int encChn, IMPEncoderAttrFrmUsed *pfrmUsedAttr);

/**
 * @fn int IMP_Encoder_SetChnHSkip(int encChn, const IMPEncoderAttrHSkip *phSkipAttr)
 *
 * Set encode channel high skip reference attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] phSkipAttr high skip reference attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It sets the Channel's high skip reference attribute(s), and the channel must have been created before calling this function.
 * @remark If the Channel's created high skip reference type is one of IMP_Encoder_STYPE_N1X or IMP_Encoder_STYPE_N2X,
 * this function only be permited to set to be IMP_Encoder_STYPE_N1X or IMP_Encoder_STYPE_N2X;
 * @remark If the Channel's created high skip reference type is one of the type from IMP_Encoder_STYPE_N4X to
 * IMP_Encoder_STYPE_H1M_TRUE, then this function can set any one enum skip type of IMPSkipType;
 *
 * @attention phSkipAttr must not be NULL. skipType must not exceed the capability limit aligned from attrHSkip.maxHSkipType at channel creation.
 * @attention For JPEG channels, the current implementation does not configure the codec library; do not call this API for JPEG.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_SetChnHSkip(int encChn, const IMPEncoderAttrHSkip *phSkipAttr);

/**
 * @fn int IMP_Encoder_GetChnHSkip(int encChn, IMPEncoderAttrHSkip *phSkipAttr)
 *
 * Get encode channel high skip reference attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] phSkipAttr high skip reference attribute pointer
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It gets the channel's high skip reference attribute(s), and the channel must have been created.
 *
 * @attention phSkipAttr must be a valid output pointer. JPEG channels are outside the valid query scope of this API.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetChnHSkip(int encChn, IMPEncoderAttrHSkip *phSkipAttr);

/**
 * @fn int IMP_Encoder_SetChnHSkipBlackEnhance(int encChn, const int bBlackEnhance)
 *
 * Set encode channel'bBlackEnhance in high skip reference attribute
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] bBlackEnhance bool value, mean to bBlackEnhance in IMPEncoderAttrHSkip attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark It sets the Channel' bBlackEnhance in high skip reference attribute(s), and the channel must have been created
 * before calling this function.
 * @remark bBlackEnhance is treated as a boolean; any non-zero value is collapsed to 1.
 *
 * @attention For JPEG channels, the current implementation does not configure the codec library; do not call this API for JPEG.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_SetChnHSkipBlackEnhance(int encChn, const int bBlackEnhance);

/**
 * @fn int IMP_Encoder_InsertUserData(int encChn, void *userData, uint32_t userDataLen)
 *
 * insert userdata
 *
 * @param[in] encChn encode channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] userData userdata virtual address pointer
 * @param[in] userDataLen user data length, range:(0, 1024], unit:byte
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before call this function, otherwise it will return a failure value.
 * @remark if userData is null or userDataLen is 0, then return a failure value
 * @remark this function only supports H.264 and H.265 protocol
 * @remark User-data cache must be reserved at channel creation through encAttr.userData.maxUserDataCnt and maxUserDataSize.
 * maxUserDataCnt is clipped to [0, @ref NR_MAX_ENC_CHN_USERDATACNT], and maxUserDataSize is clipped to [16, @ref NR_MAX_ENC_CHN_USERDATASIZE].
 * @remark If all cache blocks are busy, the API returns IMP_ERR_ENC_BUF_FULL. If userDataLen exceeds the payload capacity reserved at channel creation, the API fails.
 * @remark Each user data in SEI package is inserted into the previous new image codestream package.  After a user data package is encoded and transmitted, the H.264 and H.265 channel customer data in the cache memory space is cleared for new user data storage.
 * @remark The current implementation copies userData into an SDK-owned cache during this call; after success, the caller may release or reuse the source buffer.
 *
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_InsertUserData(int encChn, void *userData, uint32_t userDataLen);

/**
 * @fn int IMP_Encoder_SetIvpuBsSize(uint32_t ivpuBsSize)
 *
 * Set the size of the ivpu encoding stream buffer.
 *
 * @param[in] ivpuBsSize ivpu encoding stream buffer size
 *
 * @retval 0 success
 * @retval non-zero failure
 *
 * @remarks this interface can set the bitstream buffer size for H.264 and H.265.
 *
 * @attention Calls to this function must be made before IMP_System_Init.
 * @attention ivpuBsSize must be greater than 0.
 * @attention After enabling multi-section encoding, memory allocation is determined by the multi-section encoding attribute, and this interface setting is invalid.
 */
int IMP_Encoder_SetIvpuBsSize(uint32_t ivpuBsSize);

/**
 * @fn int IMP_Encoder_SetJpegBsSize(uint32_t jpegBsSize)
 *
 * Set the size of the jpeg encoding stream buffer.
 *
 * @param[in] jpegBsSize jpeg encoding stream buffer size
 *
 * @retval 0 success
 * @retval non-zero failure
 *
 * @remarks this interface can set the bitstream buffer size for jpeg.
 *
 * @attention Calls to this function must be made before IMP_System_Init.
 * @attention jpegBsSize must be greater than 0.
 */
int IMP_Encoder_SetJpegBsSize(uint32_t jpegBsSize);

/**
 * @fn int IMP_Encoder_SetSuperFrameCfg(int encChn, const IMPEncoderSuperFrmCfg *pstSuperFrmParam)
 *
 * Set video coded super-frame configuration
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstSuperFrmParam video coded super-frame configuration
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark pstSuperFrmParam must not be NULL.
 * @remark The current implementation caps superIFrmBitsThr to the channel bitstream-buffer capacity after subtracting internal overhead.
 *
 * @attention The caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention JPEG channels are outside the effective scope of this API.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_SetSuperFrameCfg(int encChn, const IMPEncoderSuperFrmCfg *pstSuperFrmParam);

/**
 * @fn int IMP_Encoder_GetSuperFrameCfg(int encChn, IMPEncoderSuperFrmCfg *pstSuperFrmParam)
 *
 * Get video coded super-frame configuration
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstSuperFrmParam return video coded super-frame configuration
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark pstSuperFrmParam must be a valid output pointer.
 *
 * @attention The caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention JPEG channels are outside the effective query scope of this API.
 * @attention this API only used to H.264 and H.265 channel
 */
int IMP_Encoder_GetSuperFrameCfg(int encChn, IMPEncoderSuperFrmCfg *pstSuperFrmParam);

/**
 * @fn int IMP_Encoder_SetH264TransCfg(int encChn, const IMPEncoderH264TransCfg *pstH264TransCfg)
 *
 * Set H.264 encode channel chroma quantization attribute
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH264TransCfg H.264 encode channel chroma quantization attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark this api only used by H.264;
 * @remark advice used after IMP_Encoder_CreateChn and before IMP_Encoder_StartRecvPic function, should GetH264TransCfg first, \n
 * and then use this API to set H.264 transform configuration
 *
 * @attention pstH264TransCfg must be valid, and the caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention Non-H.264 channels are outside the effective scope of this API and
 * do not get H.264 transform configuration.
 */
int IMP_Encoder_SetH264TransCfg(int encChn, const IMPEncoderH264TransCfg *pstH264TransCfg);

/**
 * @fn int IMP_Encoder_GetH264TransCfg(int encChn, IMPEncoderH264TransCfg *pstH264TransCfg)
 *
 * Get H.264 encode channel chroma quantization attribute
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH264TransCfg returned H.264 encode channel chroma quantization attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark this api only used by H.264;
 *
 * @attention pstH264TransCfg must be a valid output pointer, and the caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention Non-H.264 channels are outside the effective query scope of this
 * API and do not return valid H.264 transform configuration.
 */
int IMP_Encoder_GetH264TransCfg(int encChn, IMPEncoderH264TransCfg *pstH264TransCfg);

/**
 * @fn int IMP_Encoder_SetH265TransCfg(int encChn, const IMPEncoderH265TransCfg *pstH265TransCfg)
 *
 * Set H.265 encode channel chroma quantization attribute
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH265TransCfg H.265 encode channel chroma quantization attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark this api only used by H.265;
 * @remark advice used after IMP_Encoder_CreateChn and before IMP_Encoder_StartRecvPic function, should GetH265TransCfg first,
 * and then use this API to set H.265 transform configuration
 *
 * @attention pstH265TransCfg must be valid, and the caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention Non-H.265 channels are outside the effective scope of this API and
 * do not get H.265 transform configuration.
 */
int IMP_Encoder_SetH265TransCfg(int encChn, const IMPEncoderH265TransCfg *pstH265TransCfg);

/**
 * @fn int IMP_Encoder_GetH265TransCfg(int encChn, IMPEncoderH265TransCfg *pstH265TransCfg)
 *
 * Get H.265 encode channel chroma quantization attribute
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH265TransCfg returned H.265 encode channel chroma quantization attribute
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark this api only used by H.265;
 *
 * @attention pstH265TransCfg must be a valid output pointer, and the caller must ensure the channel has already been created; the current implementation does not explicitly check channel creation state.
 * @attention Non-H.265 channels are outside the effective query scope of this
 * API and do not return valid H.265 transform configuration.
 */
int IMP_Encoder_GetH265TransCfg(int encChn, IMPEncoderH265TransCfg *pstH265TransCfg);

/**
 * @fn int IMP_Encoder_SetQpgMode(int encChn, const IMPEncoderQpgMode *pstQpgMode)
 *
 * Set macroblock encode mode
 *
 * @param[in] encChn encode channel num,range: [0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstQpgMode macroblock encode mode
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark This API supports H.264 and H.265 channels; JPEG channels are outside
 * its effective scope.
 *
 * @attention pstQpgMode must be valid and should be a valid value from ENC_MBQP_AUTO through ENC_MBQP_TEXT_ROWRC.
 */
int IMP_Encoder_SetQpgMode(int encChn, const IMPEncoderQpgMode *pstQpgMode);

/**
 * @fn int IMP_Encoder_GetQpgMode(int encChn, IMPEncoderQpgMode *pstQpgMode)
 *
 * Get macroblock encode mode
 *
 * @param[in] encChn encode channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstQpgMode returned macroblock encode mode
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remark the channel must have been created before calling this function.
 * @remark This API supports H.264 and H.265 channels; JPEG channels are outside
 * its effective query scope.
 *
 * @attention pstQpgMode must be a valid output pointer.
 */
int IMP_Encoder_GetQpgMode(int encChn, IMPEncoderQpgMode *pstQpgMode);

/**
 * @fn int IMP_Encoder_SetSrdCfg(int encChn, const IMPEncoderSrdCfg *pstSrdCfg)
 *
 * Set SRD function configuration
 *
 * @param[in] encChn encoder channel number, range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[in] pstSrdCfg SRD configuration.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark Returns failure if channel not created.
 * @remark Only H.265 support this function.
 *
 * @attention pstSrdCfg must be valid. H.264 and JPEG channels return failure.
 */
int IMP_Encoder_SetSrdCfg(int encChn, const IMPEncoderSrdCfg *pstSrdCfg);

/**
 * @fn int IMP_Encoder_GetSrdCfg(int encChn, IMPEncoderSrdCfg *pstSrdCfg)
 *
 * Get SRD function configuration
 *
 * @param[in] encChn encoder channel number, range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[out] pstSrdCfg return SRD configuration.
 *
 * @retval 0 success.
 * @retval Non-0 failure
 *
 * @remark Returns failure if channel is not created.
 * @remark Only H.265 support this function.
 *
 * @attention pstSrdCfg must be a valid output pointer. H.264 and JPEG
 * channels return failure.
 */
int IMP_Encoder_GetSrdCfg(int encChn, IMPEncoderSrdCfg *pstSrdCfg);

/**
 * @fn int IMP_Encoder_SetJpegQp(int encChn, int jpegQp)
 *
 * Dynamically set JpegQp
 *
 * @param[in] encChn encoder channel number, range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[in] jpegQp jpeg quantizedQp value
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks This API must be called after the channel has been created, and it only applies to JPEG channels.
 * @remarks The valid range of jpegQp is [0, 98].
 *
 * @attention encChn must satisfy 0 <= encChn < NR_MAX_ENC_CHN.
 */
int IMP_Encoder_SetJpegQp(int encChn, int jpegQp);

/**
 * @fn int IMP_Encoder_GetJpegQp(int encChn, int *jpegQp)
 *
 * GetJpegQp
 *
 * @param[in] encChn encoder channel number, range: [0, @ref NR_MAX_ENC_CHN - 1].
 * @param[out] jpegQp Returns the jpeg quantized Qp value.
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remarks This API must be called after the channel has been created, and it only applies to JPEG channels.
 *
 * @attention jpegQp must be a valid output pointer; the current implementation writes it directly.
 */
int IMP_Encoder_GetJpegQp(int encChn, int *jpegQp);

/**
 * @fn int IMP_Encoder_SetPool(int chnNum, int poolID);
 *
 * Bind the encoder channel to a memory pool.
 *
 * @param[in] chnNum		Channel ID
 * @param[in] poolID		Pool ID
 *
 * @retval 0				success
 * @retval other values		Failure, error code returned
 *
 * @remarks Bind the encoder channel to the corresponding MemPool to reduce rmem
 * fragmentation. Without this binding, the encoder allocates from rmem directly.
 *
 * @attention chnNum must be in the range [0, 31].
 */
int IMP_Encoder_SetPool(int chnNum, int poolID);

/**
 * @fn int IMP_Encoder_GetPool(int chnNum);
 *
 * Get pool ID by channel ID
 *
 * @param[in] chnNum		Channel ID
 *
 * @retval  >=0 && < 32     success
 * @retval other values		Failure, error code returned
 *
 * @remarks Return the pool ID bound to the specified channel.
 *
 * @attention Call @ref IMP_Encoder_SetPool first to bind the channel to a
 * memory pool. If the channel is not bound to a pool, this API returns failure.
 */
int IMP_Encoder_GetPool(int chnNum);

/**
 * @fn int IMP_Encoder_SetRdBufShare(int encChn, int bEnable)
 *
 * Set the encoding channel reference and reconstruction buf share
 *
 * @param[in] encChn Channel number
 * @param[in] bEnable Whether to enable
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remarks Call this API before channel creation to configure whether the reference and reconstruction buffers are shared.
 * @attention Buffer sharing is enabled by default; call this API to disable it before IMP_Encoder_CreateChn.
 */
int IMP_Encoder_SetRdBufShare(int encChn, int bEnable);

/**
 * @fn int IMP_Encoder_SetMultiSectionMode(int mode, int size, int cnt)
 *
 * Set multi section encoding function
 *
 * @param[in] mode       multi section encoding mode
 * @param[in] size       multi section encoding buffer size, unit:KByte
 * @param[in] cnt        multi section encoding buffer cnt
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remarks Call this API before IMP_System_Init.
 * @remarks The API only keeps two states: mode = 0 disables the feature, and any non-zero mode is collapsed to mode = 1.
 * @remarks The API always uses 2 section buffers internally; cnt < 2 is raised to 2 and any other value is also collapsed to 2.
 *
 * @attention By default, multi section encoding is turned on
 * @attention This function is only applicable to H.264/H.265
 */
int IMP_Encoder_SetMultiSectionMode(int mode, int size, int cnt);

/**
 * @fn void *IMP_Encoder_VbmAlloc(uint32_t size, uint32_t align);
 *
 * Allocate physically contiguous memory with the requested alignment.
 *
 * @param[in] size       Memory size in bytes.
 * @param[in] align      Alignment in bytes.
 *
 * @retval non-NULL success
 * @retval NULL failure
 *
 * @remarks Allocates physically contiguous memory and returns an aligned
 * virtual address.
 *
 * @attention Release the returned address with @ref IMP_Encoder_VbmFree.
 * align should be a valid non-zero alignment value.
 */
void *IMP_Encoder_VbmAlloc(uint32_t size, uint32_t align);

/**
 * @fn void IMP_Encoder_VbmFree(void *vaddr);
 *
 * Free physically contiguous memory by virtual address.
 *
 * @param[in] vaddr        Virtual address of contiguous memory.
 *
 * @retval void
 *
 * @remarks Releases contiguous memory previously allocated by
 * @ref IMP_Encoder_VbmAlloc.
 *
 * @attention Pass the original address returned by @ref IMP_Encoder_VbmAlloc.
 * A NULL address leaves existing allocations unchanged.
 */
void IMP_Encoder_VbmFree(void *vaddr);

/**
 * @fn intptr_t IMP_Encoder_VbmV2P(intptr_t vaddr);
 *
 * Convert a virtual address to a physical address.
 *
 * @param[in] vaddr        Virtual address of contiguous memory.
 *
 * @retval non-0 physical address
 * @retval 0 conversion failure or unmapped address
 *
 * @remarks Converts an SDK-managed contiguous-memory virtual address to a
 * physical address.
 *
 * @attention Use this only for SDK-managed or already mapped contiguous memory;
 * do not pass ordinary user-space addresses.
 */
intptr_t IMP_Encoder_VbmV2P(intptr_t vaddr);

/**
 * @fn intptr_t IMP_Encoder_VbmP2V(intptr_t paddr);
 *
 * Convert a physical address to a virtual address.
 *
 * @param[in] paddr        Physical address of contiguous memory.
 *
 * @retval non-0 virtual address
 * @retval 0 conversion failure or unmapped address
 *
 * @remarks Converts an SDK-managed contiguous-memory physical address to a
 * virtual address.
 *
 * @attention Use this only for SDK-managed or already mapped contiguous memory;
 * do not pass unknown physical addresses.
 */
intptr_t IMP_Encoder_VbmP2V(intptr_t paddr);

/**
 * @fn int IMP_Encoder_YuvInit(void **h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);
 *
 * Encode init
 *
 * @param[out] h       Returned encoder context handle
 * @param[in] inWidth  Width
 * @param[in] inHeight Height
 * @param[in] encIn    Encode attr
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remarks Create a standalone H.264/H.265 YUV encoder context and return it through h.
 * @remarks The helper expects NV12 input. Width must be aligned to 16 pixels and height must be aligned to 2 pixels.
 * @remarks Only PT_H264 and PT_H265 are supported. encIn->maxGop must be greater than 0.
 * @remarks QVBR is supported only on PRJ009 and PRJ010; other platforms return IMP_ERR_ENC_NOT_SUPPORT.
 *
 * @attention h and encIn must both be non-NULL.
 * @attention Release the returned handle with IMP_Encoder_YuvExit when encoding is complete; do not use *h after a failed init.
 */
int IMP_Encoder_YuvInit(void **h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);

/**
 * @fn int IMP_Encoder_YuvEncode(void *h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);
 *
 * Encode process
 *
 * @param[in] h			Encoder context returned by IMP_Encoder_YuvInit
 * @param[in] frame		Input frame metadata. frame.virAddr must point to a contiguous NV12 buffer whose width and height match the values used at init time.
 * @param[in,out] encOut User-provided output buffer and capacity. On success, encOut->outLen is overwritten with the encoded byte count.
 *
 * @retval  0 success
 * @retval  not 0 failure
 *
 * @remarks The output bitstream is written directly into encOut->outAddr; allocate that buffer before calling this API.
 * @remarks The input frame dimensions must exactly match the width and height passed to IMP_Encoder_YuvInit.
 * @remarks The current implementation flushes cache for the input NV12 frame, which must remain valid during the call.
 *
 * @attention Use only a valid handle returned by IMP_Encoder_YuvInit; encOut and encOut->outAddr must be valid.
 * @attention Do not reuse encOut->outLen as a stale capacity after the call because it becomes the produced stream length.
 */
int IMP_Encoder_YuvEncode(void *h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);

/**
 * @fn int IMP_Encoder_YuvExit(void *h);
 *
 * Encode exit
 *
 * @param[in] h			Encode interface
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remarks Destroy the standalone YUV encoder context created by IMP_Encoder_YuvInit.
 *
 * @attention h must be a valid handle returned by a successful IMP_Encoder_YuvInit; after success, the handle becomes invalid and must not be encoded or exited again.
 */
int IMP_Encoder_YuvExit(void *h);

/**
 * @fn int IMP_Encoder_InputJpege(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);
 *
 * External input NV12 for encoding JPEG
 *
 * @param[in] src Pointer to the source NV12 frame
 * @param[in] dst Caller-provided destination buffer for the JPEG bitstream
 * @param[in] src_w Input image width
 * @param[in] src_h Input image height
 * @param[in] q Requested JPEG quality level
 * @param[out] stream_length Encoded JPEG length in bytes
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks This helper accepts NV12 only. Width must be aligned to 16 pixels and height must be aligned to 2 pixels.
 * @remarks q < 0 is treated as 10, q > 100 is treated as 98, and other values are passed through.
 * @remarks If the JPEG output buffer is too small, the current implementation raises QP and retries; if QP exceeds 98 it triggers an assert, so reserve enough output space and call IMP_Encoder_SetJpegBsSize when needed.
 *
 * @attention src, dst, and stream_length must all be valid non-NULL pointers.
 * @attention Allocate dst large enough for the expected JPEG stream before calling this API, and keep src valid during the call.
 */
int IMP_Encoder_InputJpege(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);

/**
 * @fn int IMP_Encoder_MultiProcessInit(void);
 *
 * Multi process encoding initialization
 *
 * @retval 0 success
 * @retval not 0 failure
 *
 * @remarks Start the IPC worker threads used by the secondary-process encoder helpers.
 * @remarks When multi-process encoding is used, the main process must call this API before IMP_System_Init.
 * @remarks The current implementation creates four IPC worker threads; failure to create any thread makes the API fail.
 *
 * @attention Call this once in the main process before any _Ex helper is used by secondary processes.
 */
int IMP_Encoder_MultiProcessInit(void);

/**
 * @fn void IMP_Encoder_MultiProcessExit(void);
 *
 * Multi process encoding deinit
 *
 * @retval void
 *
 * @remarks Stop the IPC worker threads started by IMP_Encoder_MultiProcessInit.
 * @remarks When multi-process encoding is used, call this before the main process exits.
 *
 * @attention Shut down secondary-process encoder activity before tearing the helpers down, otherwise secondary _Ex calls may wait forever for an IPC reply.
 */
void IMP_Encoder_MultiProcessExit(void);

/**
 * @fn void *IMP_Encoder_VbmAlloc_Ex(uint32_t size, uint32_t align);
 *
 * Allocate physically contiguous memory from a secondary process with the requested alignment.
 *
 * @param[in] size       Memory size in bytes.
 * @param[in] align      Alignment in bytes.
 *
 * @retval non-NULL success
 * @retval NULL failure
 *
 * @remarks Secondary-process helper for requesting physically contiguous memory from the main process through the encoder IPC service.
 *
 * @attention The main process must already have called IMP_Encoder_MultiProcessInit.
 * @attention Release the returned address with IMP_Encoder_VbmFree_Ex; align should be a valid non-zero alignment value.
 */
void *IMP_Encoder_VbmAlloc_Ex(uint32_t size, uint32_t align);

/**
 * @fn void IMP_Encoder_VbmFree_Ex(void *vaddr);
 *
 * Free secondary-process physically contiguous memory by virtual address.
 *
 * @param[in] vaddr        Virtual address of contiguous memory.
 *
 * @retval void
 *
 * @remarks Secondary-process helper that frees memory previously allocated by IMP_Encoder_VbmAlloc_Ex.
 *
 * @attention Pass the exact pointer returned by IMP_Encoder_VbmAlloc_Ex; a NULL address leaves existing allocations unchanged.
 */
void IMP_Encoder_VbmFree_Ex(void *vaddr);

/**
 * @fn int IMP_Encoder_YuvInit_Ex(int *h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);
 *
 * Secondary process Encode init
 *
 * @param[out] h       Returned integer encoder token
 * @param[in] inWidth  Width
 * @param[in] inHeight Height
 * @param[in] encIn    Encode attr
 *
 * @retval  0 success
 * @retval  not 0 failure
 *
 * @remarks Secondary-process variant of IMP_Encoder_YuvInit. The returned integer handle is an IPC token managed by the main process.
 * @remarks The same NV12 and width/height alignment requirements as IMP_Encoder_YuvInit apply here.
 * @remarks The current implementation waits synchronously on a System V message queue and has no timeout parameter.
 *
 * @attention The main process must already have called IMP_Encoder_MultiProcessInit; h and encIn must be valid.
 * @attention If the main process is not running or the IPC workers have exited, this API fails or waits indefinitely for a reply.
 */
int IMP_Encoder_YuvInit_Ex(int *h, int inWidth, int inHeight, IMPEncoderYuvIn *encIn);

/**
 * @fn int IMP_Encoder_YuvEncode_Ex(int h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);
 *
 * Secondary process Encode process
 *
 * @param[in] h			Integer encoder token returned by IMP_Encoder_YuvInit_Ex
 * @param[in] frame		Input frame metadata. The frame buffer must remain accessible to the main process and match the dimensions used at init time.
 * @param[in,out] encOut Output bitstream buffer and capacity. On success, encOut->outLen is replaced with the produced stream length.
 *
 * @retval  0 success
 * @retval  not 0 failure
 *
 * @remarks Secondary-process variant of IMP_Encoder_YuvEncode.
 * @remarks encOut->outAddr should point to physically contiguous memory that the SDK can translate to a physical address, typically memory allocated by IMP_Encoder_VbmAlloc_Ex.
 * @remarks The current implementation waits synchronously on a System V message queue and has no timeout parameter.
 *
 * @attention The main process must already have called IMP_Encoder_MultiProcessInit, and h must be a valid token returned by IMP_Encoder_YuvInit_Ex.
 * @attention encOut and encOut->outAddr must be valid; the current implementation translates encOut->outAddr directly to a physical address.
 */
int IMP_Encoder_YuvEncode_Ex(int h, IMPFrameInfo frame, IMPEncoderYuvOut *encOut);

/**
 * @fn int IMP_Encoder_YuvExit_Ex(int h);
 *
 * Secondary process Encode exit
 *
 * @param[in] h			Encode interface
 *
 * @retval  0 success
 * @retval  not 0 failure
 *
 * @remarks Secondary-process variant of IMP_Encoder_YuvExit.
 * @remarks The current implementation waits synchronously on a System V message queue and has no timeout parameter.
 *
 * @attention Pass a valid token returned by IMP_Encoder_YuvInit_Ex; after success, the token must not be used again.
 */
int IMP_Encoder_YuvExit_Ex(int h);

/**
 * @fn int IMP_Encoder_InputJpege_Ex(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);
 *
 * Sub-process external input NV12 for encoding JPEG
 *
 * @param[in] src Pointer to the source NV12 frame
 * @param[in] dst Caller-provided destination buffer for the JPEG bitstream
 * @param[in] src_w Input image width
 * @param[in] src_h Input image height
 * @param[in] q Requested JPEG quality level
 * @param[out] stream_length Encoded JPEG length in bytes
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Secondary-process variant of IMP_Encoder_InputJpege.
 * @remarks The source and destination buffers must be reachable through the SDK's physical-address translation path; width must be aligned to 16 pixels and height must be aligned to 2 pixels.
 * @remarks The current implementation waits synchronously on a System V message queue and has no timeout parameter.
 *
 * @attention The main process must already have called IMP_Encoder_MultiProcessInit, and the source and destination buffers should be allocated from memory that the SDK can translate to physical addresses.
 * @attention src, dst, and stream_length must be valid; output-buffer shortage risk is the same as IMP_Encoder_InputJpege.
 */
int IMP_Encoder_InputJpege_Ex(uint8_t *src, uint8_t *dst, int src_w, int src_h, int q, int *stream_length);

/**
 * @fn int IMP_Encoder_KernEnc_Stop(void)
 *
 * Stop all kernel encoding channels
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark This API requests the kernel encoding backend to stop all kernel
 * encoding channels.
 *
 * @attention This interface is currently only used for low-power products.
 */
int IMP_Encoder_KernEnc_Stop(void);

/**
 * @fn int IMP_Encoder_KernEnc_GetStream(int encChn, IMPEncoderKernEncOut *encOut)
 *
 * Get kernal encoding stream
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] encOut struct of output stream
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark On success, encOut describes one encoded frame from the kernel
 * encoding channel.
 *
 * @attention This interface is currently only used for low-power products.
 * encOut must be a valid non-NULL output pointer.
 * @attention On success, encOut->pack points to SDK static storage and is overwritten by the next GetStream on the same channel.
 * Call @ref IMP_Encoder_KernEnc_Release after the stream data is no longer needed.
 */
int IMP_Encoder_KernEnc_GetStream(int encChn, IMPEncoderKernEncOut *encOut);

/**
 * @fn int IMP_Encoder_KernEnc_Release(int encChn)
 *
 * Release kernal encoding channel
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark Releases the kernel encoding channel resources and mapped stream
 * buffer held by this channel.
 *
 * @attention This interface is currently only used for low-power products.
 * Pair it with a successful @ref IMP_Encoder_KernEnc_GetStream.
 */
int IMP_Encoder_KernEnc_Release(int encChn);

/**
 * @fn int IMP_Encoder_KernEnc_GetStatus(int encChn, int *enable)
 *
 * Get kernel encoding channel status
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] enable kernel encoding channel status, 0:disabled, 1:enabled
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark On success, this API writes the kernel encoding enable state to
 * enable.
 *
 * @attention This interface is currently only used for low-power products.
 * encChn must be in range and enable must be a valid non-NULL output pointer.
 */
int IMP_Encoder_KernEnc_GetStatus(int encChn, int *enable);

/**
 * @fn int IMP_Encoder_SetH264Vui(int encChn, const IMPEncoderH264Vui *pstH264Vui)
 *
 * Set Vui parameters for H.264 protocol encoding channels
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH264Vui Vui parameters for H.264 protocol encoding channels
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark This API updates the VUI parameters stored by the H.264 encoder
 * channel, which must already have been created.
 *
 * @attention pstH264Vui must be valid. This interface can be dynamically called, and the next I-frame will take effect.
 * It is recommended to call and obtain the interface first before modifying the Vui parameters.
 * @attention Non-H.264 channels are outside the effective scope of this API;
 * callers must ensure the channel is H.264.
 */
int IMP_Encoder_SetH264Vui(int encChn, const IMPEncoderH264Vui *pstH264Vui);

/**
 * @fn int IMP_Encoder_GetH264Vui(int encChn, IMPEncoderH264Vui *pstH264Vui)
 *
 * Get Vui parameters for H.264 protocol encoding channels
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH264Vui Vui parameters for H.264 protocol encoding channels
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark On success, this API writes the current H.264 VUI parameters to
 * pstH264Vui, and the channel must already have been created.
 *
 * @attention pstH264Vui must be a valid output pointer. Non-H.264 channels
 * are outside the effective query scope; callers must ensure the channel is H.264.
 */
int IMP_Encoder_GetH264Vui(int encChn, IMPEncoderH264Vui *pstH264Vui);

/**
 * @fn int IMP_Encoder_SetH265Vui(int encChn, const IMPEncoderH265Vui *pstH265Vui)
 *
 * Set Vui parameters for H.265 protocol encoding channels
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstH265Vui Vui parameters for H.265 protocol encoding channels
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark This API updates the VUI parameters stored by the H.265 encoder
 * channel, which must already have been created.
 *
 * @attention pstH265Vui must be valid. This interface can be dynamically called, and the next I-frame will take effect.
 * It is recommended to call and obtain the interface first before modifying the Vui parameters.
 * @attention Non-H.265 channels are outside the effective scope of this API;
 * callers must ensure the channel is H.265.
 */
int IMP_Encoder_SetH265Vui(int encChn, const IMPEncoderH265Vui *pstH265Vui);

/**
 * @fn int IMP_Encoder_GetH265Vui(int encChn, IMPEncoderH265Vui *pstH265Vui)
 *
 * Get Vui parameters for H.265 protocol encoding channels
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstH265Vui Vui parameters for H.265 protocol encoding channels
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark On success, this API writes the current H.265 VUI parameters to
 * pstH265Vui, and the channel must already have been created.
 *
 * @attention pstH265Vui must be a valid output pointer. For non-H.265 channels,
 * non-H.265 channels are outside the effective query scope and do not return
 * valid VUI parameters; callers must ensure the channel is H.265.
 */
int IMP_Encoder_GetH265Vui(int encChn, IMPEncoderH265Vui *pstH265Vui);

/**
 * @fn int IMP_Encoder_SetAutoVui(int encChn, int bEnable)
 *
 * Enable automatic VUI for the encoder channel
 *
 * @param[in] encChn encoder channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] bEnable Whether to enable automatic VUI
 *
 * @retval 0 success
 * @retval Non-0 failure
 *
 * @remark When this function is enabled, the encoded VUI parameters can adapt to the ISP image effect
 * @remark If this API is not called explicitly before channel creation, PRJ007/PRJ008 default to disabled and PRJ009/PRJ010 defaults to enabled.
 *
 * @attention This interface can be dynamically called, bEnable is collapsed to 0 or 1, and the channel must already have been created.
 * @attention This interface only takes effect for H.264 and H.265 protocols; do not call it for JPEG channels.
 */
int IMP_Encoder_SetAutoVui(int encChn, int bEnable);

/**
 * @fn int IMP_Encoder_SetGDRCfg(int encChn, const IMPEncoderGDRCfg *pstGDRCfg)
 *
 * Set GDR config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstGDRCfg GDR config
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks GDR (Gradual Decoding Refresh) can split an I-frame into multiple P-frames,
 * @remarks and the Intra blocks in the I-frame are evenly distributed into the P-frames,
 * @remarks so that the size of each frame can be relatively even, reducing the impact on
 * @remarks the network during transmission.
 * @remarks After enabling GDR mode, there will only be one starting I-frame in the stream,
 * @remarks and all subsequent frames will be P-frames.
 * @remarks This interface can be dynamically called.
 *
 * @attention pstGDRCfg must be valid, and the channel must already have been created.
 * When enabled, out-of-range gdrCycle and gdrFrames values are replaced with SDK defaults 120 and 6 respectively; when disabled, only enable is set to false.
 */
int IMP_Encoder_SetGDRCfg(int encChn, const IMPEncoderGDRCfg *pstGDRCfg);

/**
 * @fn int IMP_Encoder_GetGDRCfg(int encChn, IMPEncoderGDRCfg *pstGDRCfg)
 *
 * Get GDR config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstGDRCfg GDR config
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks On success, this API returns the channel's current GDR
 * configuration.
 *
 * @attention pstGDRCfg must be a valid output pointer, and the channel must already have been created.
 */
int IMP_Encoder_GetGDRCfg(int encChn, IMPEncoderGDRCfg *pstGDRCfg);

/**
 * @fn int IMP_Encoder_RequestGDR(int encChn, int gdrFrames)
 *
 * Request GDR frame
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] gdrFrames the number of P-frames splited from I-frames
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks After calling this interface, it will immediately apply for a set
 * @remarks of P frames dispersed within the intra macro block.
 *
 * @attention The channel must already have been created. gdrFrames must be in the supported range [2, 10], unless a
 * normal GDR configuration already provides a fallback frame count.
 */
int IMP_Encoder_RequestGDR(int encChn, int gdrFrames);

/**
 * @fn int IMP_Encoder_SetPskipCfg(int encChn, const IMPEncoderPskipCfg *pstPskipCfg)
 *
 * Set P frame skip config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstPskipCfg pskip config
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks After enabling Pskip mode, if the bitrate exceeds the set threshold,
 * @remarks all blocks of the P frame are set to skip mode to reduce the bitrate.
 * @remarks This interface can be dynamically called.
 *
 * @attention pstPskipCfg must be valid, and the channel must already have been created. When enabled, pskipMaxFrames must
 * be greater than 0 and pskipThr must be non-negative.
 */
int IMP_Encoder_SetPskipCfg(int encChn, const IMPEncoderPskipCfg *pstPskipCfg);

/**
 * @fn int IMP_Encoder_GetPskipCfg(int encChn, IMPEncoderPskipCfg *pstPskipCfg)
 *
 * Get P frame skip config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstPskipCfg pskip config
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks On success, this API returns the channel's current Pskip
 * configuration.
 *
 * @attention pstPskipCfg must be a valid output pointer, and the channel must already have been created.
 */
int IMP_Encoder_GetPskipCfg(int encChn, IMPEncoderPskipCfg *pstPskipCfg);

/**
 * @fn int IMP_Encoder_RequestPskip(int encChn)
 *
 * Request pskip frame
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 *
 * @retval  0 success
 * @retval  non-0 failure
 *
 * @remarks After calling this interface, a skip mode P frame will be immediately applied for.
 *
 * @attention The channel must already be created; the request is consumed by a
 * later encoded P frame.
 */
int IMP_Encoder_RequestPskip(int encChn);

/**
 * @fn int IMP_Encoder_SetJpegMultiSectionMode(int mode, int size, int cnt)
 *
 * Set JPEG multi section encoding function
 *
 * @param[in] mode       multi section encoding mode
 * @param[in] size       multi section encoding buffer size, unit:KByte
 * @param[in] cnt        multi section encoding buffer cnt
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remarks Call this API before IMP_System_Init.
 * @remarks mode must be in [0, 3]; other values fail. size is stored in KByte and is not range-checked by the current implementation.
 * @remarks mode = 0 disables JPEG multi-section encoding.
 * @remarks Any non-zero mode enables the feature, but the API collapses it to a single enabled mode that still outputs a complete frame each time.
 * @remarks The API always uses 2 section buffers internally, so cnt is effectively collapsed to 2.
 *
 * @attention By default, JPEG multi section encoding is turned on
 * @attention This function is only applicable to JPEG
 */
int IMP_Encoder_SetJpegMultiSectionMode(int mode, int size, int cnt);

/**
 * @fn int IMP_Encoder_SetMotionQualityEnable(int encChn, int enable)
 *
 * Set motion quality optimization function enable
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] enable non-zero to enable, 0 to disable
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remark This function is used for image quality optimization in high-intensity motion scenarios.
 * @remark Enabling this function will occupy additional rmem memory; for details, refer to the Memory Calculation Table.
 * @remark Call this interface before creating the channel; the function is disabled by default.
 * @remark This API only switches the capability on or off; IMP_Encoder_SetMotionQuality configures the runtime behavior.
 * @remark IMP_Encoder_SetMotionQuality takes effect only after this API enables the capability.
 * @remark This capability applies to H.264 and H.265 encoder channels.
 * @remark PRJ007 supports this capability for H.265 only; H.264 is not supported.
 *
 * @attention Call this API before creating the encoder channel. enable is treated as a boolean and any non-zero value is collapsed to 1.
 */
int IMP_Encoder_SetMotionQualityEnable(int encChn, int enable);

/**
 * @fn int IMP_Encoder_SetMotionQuality(int encChn, const IMPEncoderMotionQuality *pstMotionQuality)
 *
 * Set motion quality optimization config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] pstMotionQuality motion quality optimization config
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remark This interface takes effect only after IMP_Encoder_SetMotionQualityEnable has enabled the capability.
 * @remark This interface can be called dynamically.
 * @remark When enable is true, level is valid in the range [0, 3]; when enable is false, the API only disables the runtime config.
 * @remark This capability applies to H.264 and H.265 encoder channels.
 * @remark PRJ007 supports this capability for H.265 only; H.264 is not supported.
 *
 * @attention pstMotionQuality must be valid, the channel must already have been created, and the capability must have been enabled before channel creation.
 */
int IMP_Encoder_SetMotionQuality(int encChn, const IMPEncoderMotionQuality *pstMotionQuality);

/**
 * @fn int IMP_Encoder_GetMotionQuality(int encChn, IMPEncoderMotionQuality *pstMotionQuality)
 *
 * Get motion quality optimization config
 *
 * @param[in] encChn encoder channel num,range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] pstMotionQuality motion quality optimization config
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remark This interface can only take effect after the IMP_Encoder_SetMotionQualityEnable is called to enable it.
 * @remark This capability applies to H.264 and H.265 encoder channels.
 * @remark PRJ007 supports this capability for H.265 only; H.264 is not supported.
 *
 * @attention pstMotionQuality must be a valid output pointer, the channel must already have been created, and the capability must have been enabled before channel creation.
 */
int IMP_Encoder_GetMotionQuality(int encChn, IMPEncoderMotionQuality *pstMotionQuality);

/**
 * @fn int IMP_Encoder_SetChnRfcRatio(int encChn, int rfc_ratio)
 *
 * Set the compression ratio for encoded reference and reconstructed frames
 *
 * @param[in] encChn        encoder channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[in] rfc_ratio     compression ratio for encoded reference and reconstructed frames, range: [30, 100]
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remarks The smaller the rfc_ratio value, the smaller the encoding memory usage.
 * @remarks When the actual encoded data exceeds the memory size, the excess portion is not written to memory.
 * During the next frame encoding, hardware forcibly uses intra prediction for that excess portion, increasing the bitstream size.
 * @remarks This API is supported only on PRJ009 and PRJ010. The value is saved before channel creation and applied by the H.265 creation path.
 *
 * @attention Calls to this function must be made before IMP_Encoder_CreateChn, and rfc_ratio must be in [30, 100].
 * @attention Platforms other than PRJ009/PRJ010 return IMP_ERR_ENC_NOT_SUPPORT; non-H.265 channels must not rely on this configuration.
 */
int IMP_Encoder_SetChnRfcRatio(int encChn, int rfc_ratio);

/**
 * @fn int IMP_Encoder_GetChnRfcRatio(int encChn, int *rfc_ratio)
 *
 * Get the compression ratio for encoded reference and reconstructed frames
 *
 * @param[in] encChn        encoder channel num, range:[0, @ref NR_MAX_ENC_CHN - 1]
 * @param[out] rfc_ratio    compression ratio for encoded reference and reconstructed frames
 *
 * @retval 0 success
 * @retval Non-zero failure
 *
 * @remarks This API is supported only on PRJ009 and PRJ010. It reads the saved channel value and does not require the channel to have been created.
 *
 * @attention Platforms other than PRJ009/PRJ010 return IMP_ERR_ENC_NOT_SUPPORT; rfc_ratio must be a valid output pointer.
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
