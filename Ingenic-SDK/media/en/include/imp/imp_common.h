/*
 * IMP common data structure header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_COMMON_H__
#define __IMP_COMMON_H__

#include <stdint.h>
#include <pthread.h>
#include <linux/videodev2.h>
#include <stdio.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * SDK-T15 Public data structure header file
 */

/**
 * IMP Device ID enumeration definition
 */
typedef enum {
	DEV_ID_FS,			/**< Video Source */
	DEV_ID_ENC,			/**< Encoder */
	DEV_ID_DEC,			/**< Decoder */
	DEV_ID_IVS,			/**< Algorithm */
	DEV_ID_OSD,			/**< Image Overlay */
	DEV_ID_FG1DIRECT,		/**< FB FG1Direct */
	DEV_ID_RESERVED_START,	/**< Reserved device ID range start */
	DEV_ID_RESERVED_END = 23,	/**< Reserved device ID range end */
	NR_MAX_DEVICES,			/**< Maximum number of devices */
} IMPDeviceID;

/**
 * IMPCell structure definition.
 *
 * @attention SDK APIs usually read the IMPCell contents only during the call
 * and do not keep the caller's structure pointer; the structure can be reused
 * after the call returns. Valid ranges for groupID and outputID are defined
 * by the module selected by deviceID; do not apply one fixed bound to every
 * device type.
 */
typedef struct {
	IMPDeviceID	deviceID;		/**< Device ID; must be a module supported by the current API, not a reserved ID */
	int			groupID;		/**< Group ID; valid range depends on the module selected by deviceID */
	int			outputID;		/**< Output ID; for a source node it is the output port, while for a destination node it is usually 0 */
} IMPCell;

/**
 * Fixed buffer structure definition.
 * @attention This structure is only for the IMP_FrameSource_CreateChn_Ext call
 * to support fixed buffer for creating channels, rather than using a memory pool.
 */
typedef struct {
	uint32_t fixed_paddr;		/**< Fixed physical address; */
	uint32_t fixed_vaddr;		/**< Fixed virtual address; */
	uint32_t fixed_size;		/**< Fixed buffer size; */
} IMPFixedBufPool;

/**
 * IMP frame image information definition
 *
 * @attention In most flows this structure is returned and maintained by the SDK.
 * Do not free resources associated with phyAddr, virAddr, pool, or
 * priv; return the frame with the matching Release API required by the Get
 * API. After Release, the addresses and priv metadata are invalid.
 * @attention priv[0] is a flexible trailing metadata placeholder. Only frames
 * allocated by the SDK may have enough trailing storage; application code must
 * not access or write priv on a stack-allocated IMPFrameInfo.
 */
typedef struct {
	int index;			/**< frame index; maintained by the module that produced the frame */
	int pool_idx;			/**< frame-buffer pool index; SDK-maintained, do not modify in applications */

	uint32_t width;			/**< frame width in pixels; some modules may return aligned stride width */
	uint32_t height;		/**< frame height in pixels; some modules may return aligned line count */
	uint32_t pixfmt;		/**< frame image format; see @ref IMPPixelFormat, but each module supports only a subset */
	uint32_t size;			/**< frame occupied space in bytes; not always equal to visible width/height converted by pixel format */

	uint32_t phyAddr;		/**< physical address of frame data, valid until the frame is released */
	uint32_t virAddr;		/**< virtual address of frame data, valid until the frame is released */
	uint32_t direct_phyAddr;	/**< physical address used by direct/IVDC frames, usually 0 for normal frames */

	void* pool;			/**< SDK-maintained frame-pool handle; applications should treat it as an opaque field */
	int64_t timeStamp;		/**< frame timestamp in us */
	uint32_t priv[0];		/**< SDK-maintained trailing metadata; applications must not read or write it */
} IMPFrameInfo;

/**
 * IMP Frame time parameter.
 */
typedef struct {
	uint64_t ts;						/**< target timestamp in us */
	uint64_t minus;						/**< Reserved field; not used for frame matching, recommended to set it to 0 */
	uint64_t plus;						/**< Reserved field; not used for frame matching, recommended to set it to 0 */
} IMPFrameTimestamp;

/**
 * Encoding and decoding protocol type
 *
 * @attention This enum has no *_BUTT boundary value, so validity cannot be
 * checked with a < BUTT rule. Supported values are API-specific: decoder
 * currently supports only PT_JPEG, while encoder-channel support is defined
 * by APIs such as IMP_Encoder_CreateChn.
 */
typedef enum {
	PT_JPEG,					/**< JPEG image protocol type */
	PT_H264,					/**< H.264 video protocol type*/
	PT_H265,					/**< H.265 video protocol type*/
} IMPPayloadType;

/**
 * IMP image format definition.
 */
typedef enum {
	PIX_FMT_YUV420P,   /**< planar YUV 4:2:0, 12bpp, (1 Cr & Cb sample per 2x2 Y samples) */
	PIX_FMT_YUYV422,   /**< packed YUV 4:2:2, 16bpp, Y0 Cb Y1 Cr */
	PIX_FMT_UYVY422,   /**< packed YUV 4:2:2, 16bpp, Cb Y0 Cr Y1 */
	PIX_FMT_YUV422P,   /**< planar YUV 4:2:2, 16bpp, (1 Cr & Cb sample per 2x1 Y samples) */
	PIX_FMT_YUV444P,   /**< planar YUV 4:4:4, 24bpp, (1 Cr & Cb sample per 1x1 Y samples) */
	PIX_FMT_YUV410P,   /**< planar YUV 4:1:0,  9bpp, (1 Cr & Cb sample per 4x4 Y samples) */
	PIX_FMT_YUV411P,   /**< planar YUV 4:1:1, 12bpp, (1 Cr & Cb sample per 4x1 Y samples) */
	PIX_FMT_GRAY8,     /**<	   Y	    ,  8bpp */
	PIX_FMT_MONOWHITE, /**<	   Y	    ,  1bpp, 0 is white, 1 is black, in each byte pixels are ordered from the msb to the lsb */
	PIX_FMT_MONOBLACK, /**<	   Y	    ,  1bpp, 0 is black, 1 is white, in each byte pixels are ordered from the msb to the lsb */

	PIX_FMT_NV12,      /**< planar YUV 4:2:0, 12bpp, 1 plane for Y and 1 plane for the UV components, which are interleaved (first byte U and the following byte V) */
	PIX_FMT_NV21,      /**< as above, but U and V bytes are swapped */

	PIX_FMT_RGB24,     /**< packed RGB 8:8:8, 24bpp, RGBRGB... */
	PIX_FMT_BGR24,     /**< packed RGB 8:8:8, 24bpp, BGRBGR... */

	PIX_FMT_ARGB,      /**< packed ARGB 8:8:8:8, 32bpp, ARGBARGB... */
	PIX_FMT_RGBA,	   /**< packed RGBA 8:8:8:8, 32bpp, RGBARGBA... */
	PIX_FMT_ABGR,	   /**< packed ABGR 8:8:8:8, 32bpp, ABGRABGR... */
	PIX_FMT_BGRA,	   /**< packed BGRA 8:8:8:8, 32bpp, BGRABGRA... */

	PIX_FMT_RGB565BE,  /**< packed RGB 5:6:5, 16bpp, (msb)	  5R 6G 5B(lsb), big-endian */
	PIX_FMT_RGB565LE,  /**< packed RGB 5:6:5, 16bpp, (msb)	  5R 6G 5B(lsb), little-endian */
	PIX_FMT_RGB555BE,  /**< packed RGB 5:5:5, 16bpp, (msb)1A 5R 5G 5B(lsb), big-endian, most significant bit to 0 */
	PIX_FMT_RGB555LE,  /**< packed RGB 5:5:5, 16bpp, (msb)1A 5R 5G 5B(lsb), little-endian, most significant bit to 0 */

	PIX_FMT_BGR565BE,  /**< packed BGR 5:6:5, 16bpp, (msb)	 5B 6G 5R(lsb), big-endian */
	PIX_FMT_BGR565LE,  /**< packed BGR 5:6:5, 16bpp, (msb)	 5B 6G 5R(lsb), little-endian */
	PIX_FMT_BGR555BE,  /**< packed BGR 5:5:5, 16bpp, (msb)1A 5B 5G 5R(lsb), big-endian, most significant bit to 1 */
	PIX_FMT_BGR555LE,  /**< packed BGR 5:5:5, 16bpp, (msb)1A 5B 5G 5R(lsb), little-endian, most significant bit to 1 */

	PIX_FMT_0RGB,      /**< packed RGB 8:8:8, 32bpp, 0RGB0RGB... */
	PIX_FMT_RGB0,	   /**< packed RGB 8:8:8, 32bpp, RGB0RGB0... */
	PIX_FMT_0BGR,	   /**< packed BGR 8:8:8, 32bpp, 0BGR0BGR... */
	PIX_FMT_BGR0,	   /**< packed BGR 8:8:8, 32bpp, BGR0BGR0... */

	PIX_FMT_BAYER_BGGR8,    /**< bayer, BGBG..(odd line), GRGR..(even line), 8-bit samples */
	PIX_FMT_BAYER_RGGB8,    /**< bayer, RGRG..(odd line), GBGB..(even line), 8-bit samples */
	PIX_FMT_BAYER_GBRG8,    /**< bayer, GBGB..(odd line), RGRG..(even line), 8-bit samples */
	PIX_FMT_BAYER_GRBG8,    /**< bayer, GRGR..(odd line), BGBG..(even line), 8-bit samples */

	PIX_FMT_RAW,      /**< RAW image format */

	PIX_FMT_HSV,      /**< HSV image format */

	PIX_FMT_NB,       /**< Pixel format count marker */
	PIX_FMT_YUV422,   /**< semiplanar YUV 4:2:2, 16bpp */
	PIX_FMT_YVU422,   /**< semiplanar YVU 4:2:2, 16bpp */
	PIX_FMT_UVY422,   /**< semiplanar UVY 4:2:2, 16bpp */
	PIX_FMT_VUY422,   /**< semiplanar VUY 4:2:2, 16bpp */
	PIX_FMT_RAW8,     /**< 8-bit RAW image format */
	PIX_FMT_RAW16,    /**< 16-bit RAW image format */
	PIX_FMT_2BIT,     /**< 2-bit image format */
	PIX_FMT_NV12_I,      /**< planar YUV 4:2:0, 12bpp, 1 plane for Y and 1 plane for the UV components, which are interleaved (first byte U and the following byte V) */

	PIX_FMT_BAYER_BGGR12,    /**< bayer, BGBG..(odd line), GRGR..(even line), 12-bit samples */
	PIX_FMT_BAYER_RGGB12,    /**< bayer, RGRG..(odd line), GBGB..(even line), 12-bit samples */
	PIX_FMT_BAYER_GBRG12,    /**< bayer, GBGB..(odd line), RGRG..(even line), 12-bit samples */
	PIX_FMT_BAYER_GRBG12,    /**< bayer, GRGR..(odd line), BGBG..(even line), 12-bit samples */

	PIX_FMT_BAYER_BGGR16,    /**< bayer, BGBG..(odd line), GRGR..(even line), 16-bit samples */
	PIX_FMT_BAYER_RGGB16,    /**< bayer, RGRG..(odd line), GBGB..(even line), 16-bit samples */
	PIX_FMT_BAYER_GBRG16,    /**< bayer, GBGB..(odd line), RGRG..(even line), 16-bit samples */
	PIX_FMT_BAYER_GRBG16,    /**< bayer, GRGR..(odd line), BGBG..(even line), 16-bit samples */
} IMPPixelFormat;

/**
 * IMP point coordinate information
 */
typedef struct {
	int		x;			/**< X-axis  */
	int		y;			/**< Y-axis  */
} IMPPoint;

/**
 * IMP Rectangle area information
 *
 * If P0(100,100) is the start point and both width and height are 100, then P1 is (199,199).
 * width = abs(P1.x-P0.x)+1   height = abs(P1.y-P0.y)+1. Point coordinates are both equal to distance +1.
 * P0(100,100) _____100______
 *            |              |
 *            |              |
 *         100|              |
 *            |              |
 *            |______________|
 *                           P1(199,199)
 *
 */
typedef struct {
	IMPPoint		p0;		/**<Upper left corner coordinate information  */
	IMPPoint		p1;		/**<Lower right corner coordinate information */
} IMPRect;

/**
 * IMP line endpoint information.
 */
typedef struct {
	IMPPoint		p0;		/**<Horizontal line: Left end point of a straight line Vertical line: Right end of a straight line */
}IMPLine;

/**
 * @brief Estimate image size in bytes for the small set of pixel formats handled here.
 *
 * @param[in] width Image width in pixels.
 * @param[in] height Image height in pixels.
 * @param[in] imp_pixfmt Pixel format.
 *
 * @retval >0 Image size in bytes for a supported format.
 * @retval 0 Unsupported format in this inline helper, or zero width/height.
 *
 * @attention Only the formats listed in the switch are handled. Unknown formats
 * return 0 without an error. The caller must avoid integer overflow in
 * width * height.
 */
static inline int calc_pic_size(int width, int height, IMPPixelFormat imp_pixfmt)
{
	int bpp1 = 0, bpp2 = 1,size;

#define BPP(FMT, A, B) case FMT: bpp1 = A;bpp2 = B;break
	switch (imp_pixfmt) {
		BPP(PIX_FMT_NV12, 3, 2);
		BPP(PIX_FMT_NV12_I, 3, 2);
		BPP(PIX_FMT_YUV422, 2, 1);   /**< semiplanar YUV 4:2:2, 16bpp */
		BPP(PIX_FMT_YVU422, 2, 1);	  /**< semiplanar YVU 4:2:2, 16bpp */
		BPP(PIX_FMT_UVY422, 2, 1);	  /**< semiplanar UVY 4:2:2, 16bpp */
		BPP(PIX_FMT_VUY422, 2, 1);	  /**< semiplanar VUY 4:2:2, 16bpp */
		BPP(PIX_FMT_RAW8, 1, 1);
		BPP(PIX_FMT_RAW16, 2, 1);
		BPP(PIX_FMT_YUYV422, 2, 1);
		BPP(PIX_FMT_UYVY422, 2, 1);
		BPP(PIX_FMT_RGB565BE, 2, 1);
		BPP(PIX_FMT_BGR0, 4, 1);

	default: break;
	}
#undef BPP
	size = width * height * bpp1 / bpp2;

	return size;
}

/**
 * @brief Convert a small set of pixel formats to debug strings.
 *
 * @param[in] imp_pixfmt Pixel format.
 *
 * @retval non-NULL Pointer to an internal static string; do not free or modify it.
 * @retval NULL Pixel format not covered by this inline helper.
 *
 * @attention Currently this helper returns strings only for PIX_FMT_NV12 and
 * PIX_FMT_YUYV422.
 */
static inline const char *fmt_to_string(IMPPixelFormat imp_pixfmt)
{
	static const char *nv12 = "nv12";
	static const char *yuyv422 = "yuyv422";

	switch (imp_pixfmt) {
	case PIX_FMT_NV12:
		return nv12;
	case PIX_FMT_YUYV422:
		return yuyv422;
	default:
		break;
	}
	return NULL;
}

/**
 * @fn void nv12dump_continues(IMPFrameInfo *frame,char *pst)
 *
 * @brief Append an NV12 frame to a debug file.
 *
 * @param[in] frame NV12 frame information; must be valid.
 * @param[in] pst File-name tag; must be valid.
 *
 * @attention The output path is fixed as /tmp/mountdir/<pst>_ctnsnap_<pool_idx>.nv12.
 * The API appends data only when that file already exists and is readable and
 * writable; otherwise it returns directly. It reads frame->virAddr as NV12, so
 * the frame must remain valid for the duration of the call.
 */
void nv12dump_continues(IMPFrameInfo *frame,char *pst);

/**
 * @fn void NV12dump(IMPFrameInfo *frame,char *pst)
 *
 * @brief Write an NV12 frame to a standalone debug file.
 *
 * @param[in] frame NV12 frame information; must be valid.
 * @param[in] pst File-name tag; must be valid.
 *
 * @attention The output path is fixed as /tmp/mountdir/pic_<count>_<pst>.yuv.
 * The API creates or overwrites the file and reads frame->virAddr as NV12, so
 * the frame must remain valid for the duration of the call. The current
 * implementation does not close the FILE * after a successful write; use this
 * helper for debugging only.
 */
void NV12dump(IMPFrameInfo *frame,char *pst);

/**
 * @fn int get_bootup_timer(char *argv)
 *
 * @brief Print boot-timer information.
 *
 * @param[in] argv Log-prefix string; must be valid.
 *
 * @retval 0 Success
 * @retval -1 Failed to read the timer register
 *
 * @attention The API reads the TCU register and prints only when the Zeratul
 * identifier is present; on other platforms it returns 0 directly. argv is
 * used as a log prefix and must be a valid string pointer.
 */
int get_bootup_timer(char *argv);
#define DEBUG_INFO(a) { char buf[128] = ""; snprintf(buf, sizeof(buf), "[%s--%d %s ]", __func__, __LINE__, (a)?(a):""); get_bootup_timer(buf); }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_COMMON_H__ */
