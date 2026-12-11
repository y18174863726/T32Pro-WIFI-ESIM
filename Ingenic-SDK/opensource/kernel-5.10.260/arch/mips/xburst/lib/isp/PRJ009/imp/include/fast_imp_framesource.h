#ifndef __FAST_IMP_FRAMESOURCE_H__
#define __FAST_IMP_FRAMESOURCE_H__

#include <linux/videodev2.h>
#include <linux/time.h>

#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
#ifndef __TX_ISP_TIMEVAL_COMPAT__
#define __TX_ISP_TIMEVAL_COMPAT__
/* 5.10 起内核态不再提供 struct timeval，这里保持 ISP ABI 的 8 字节布局，
 * 与 firmware/include/tx-isp-videodev.h 的 tx_isp_fw_timeval_t 一致。 */
struct timeval {
	long tv_sec;	/* seconds */
	long tv_usec;	/* microseconds */
};
#endif
#endif

#include "fast_imp_core.h"

#define FS_CHN_MAX 12

/**
 * I2D属性结构体
*/
typedef struct i2dattr{
    int i2d_enable;             /**< I2D总开关，关闭时其余字段无效 */
    int flip_enable;            /**< 图片上下翻转使能；与mirr_enable/rotate_enable互斥，0关闭，非0开启 */
    int mirr_enable;            /**< 图片左右镜像使能；与flip_enable/rotate_enable互斥，0关闭，非0开启 */
    int rotate_enable;          /**< 图片旋转使能；与flip_enable/mirr_enable互斥，0关闭，非0开启 */
    int rotate_angle;           /**< 图片旋转角度，0/90/180/270生效；其他值按 0 处理 */
}IMPFSI2DAttr;

/**
 * IMP图像格式定义.
 */
typedef enum {
	PIX_FMT_YUV420P,   /**< 平面 YUV 4:2:0，12bpp，每 2x2 个 Y 采样对应 1 个 Cr 和 Cb 采样 */
	PIX_FMT_YUYV422,   /**< 打包 YUV 4:2:2，16bpp，排列为 Y0 Cb Y1 Cr */
	PIX_FMT_UYVY422,   /**< 打包 YUV 4:2:2，16bpp，排列为 Cb Y0 Cr Y1 */
	PIX_FMT_YUV422P,   /**< 平面 YUV 4:2:2，16bpp，每 2x1 个 Y 采样对应 1 个 Cr 和 Cb 采样 */
	PIX_FMT_YUV444P,   /**< 平面 YUV 4:4:4，24bpp，每 1x1 个 Y 采样对应 1 个 Cr 和 Cb 采样 */
	PIX_FMT_YUV410P,   /**< 平面 YUV 4:1:0，9bpp，每 4x4 个 Y 采样对应 1 个 Cr 和 Cb 采样 */
	PIX_FMT_YUV411P,   /**< 平面 YUV 4:1:1，12bpp，每 4x1 个 Y 采样对应 1 个 Cr 和 Cb 采样 */
	PIX_FMT_GRAY8,	   /**< 灰度 Y，8bpp */
	PIX_FMT_MONOWHITE, /**< 单色白，1bpp，0 表示白色、1 表示黑色，每个 byte 内像素按高位到低位排列 */
	PIX_FMT_MONOBLACK, /**< 单色黑，1bpp，0 表示黑色、1 表示白色，每个 byte 内像素按高位到低位排列 */

	PIX_FMT_NV12,	   /**< 平面 YUV 4:2:0，12bpp，Y 单独平面，UV 交错平面，先 U 后 V */
	PIX_FMT_NV21,	   /**< 同 NV12，但 U 和 V byte 顺序互换 */

	PIX_FMT_RGB24,	   /**< 打包 RGB 8:8:8，24bpp，排列为 RGBRGB... */
	PIX_FMT_BGR24,	   /**< 打包 BGR 8:8:8，24bpp，排列为 BGRBGR... */

	PIX_FMT_ARGB,	   /**< 打包 ARGB 8:8:8:8，32bpp，排列为 ARGBARGB... */
	PIX_FMT_RGBA,	   /**< 打包 RGBA 8:8:8:8，32bpp，排列为 RGBARGBA... */
	PIX_FMT_ABGR,	   /**< 打包 ABGR 8:8:8:8，32bpp，排列为 ABGRABGR... */
	PIX_FMT_BGRA,	   /**< 打包 BGRA 8:8:8:8，32bpp，排列为 BGRABGRA... */

	PIX_FMT_RGB565BE,  /**< 打包 RGB 5:6:5，16bpp，高位到低位为 5R 6G 5B，大端 */
	PIX_FMT_RGB565LE,  /**< 打包 RGB 5:6:5，16bpp，高位到低位为 5R 6G 5B，小端 */
	PIX_FMT_RGB555BE,  /**< 打包 RGB 5:5:5，16bpp，高位到低位为 1A 5R 5G 5B，大端，最高位置 0 */
	PIX_FMT_RGB555LE,  /**< 打包 RGB 5:5:5，16bpp，高位到低位为 1A 5R 5G 5B，小端，最高位置 0 */

	PIX_FMT_BGR565BE,  /**< 打包 BGR 5:6:5，16bpp，高位到低位为 5B 6G 5R，大端 */
	PIX_FMT_BGR565LE,  /**< 打包 BGR 5:6:5，16bpp，高位到低位为 5B 6G 5R，小端 */
	PIX_FMT_BGR555BE,  /**< 打包 BGR 5:5:5，16bpp，高位到低位为 1A 5B 5G 5R，大端，最高位置 1 */
	PIX_FMT_BGR555LE,  /**< 打包 BGR 5:5:5，16bpp，高位到低位为 1A 5B 5G 5R，小端，最高位置 1 */

	PIX_FMT_0RGB,	   /**< 打包 RGB 8:8:8，32bpp，排列为 0RGB0RGB... */
	PIX_FMT_RGB0,	   /**< 打包 RGB 8:8:8，32bpp，排列为 RGB0RGB0... */
	PIX_FMT_0BGR,	   /**< 打包 BGR 8:8:8，32bpp，排列为 0BGR0BGR... */
	PIX_FMT_BGR0,	   /**< 打包 BGR 8:8:8，32bpp，排列为 BGR0BGR0... */

	PIX_FMT_BAYER_BGGR8,	/**< Bayer 格式，奇数行为 BGBG..，偶数行为 GRGR..，8bit采样 */
	PIX_FMT_BAYER_RGGB8,	/**< Bayer 格式，奇数行为 RGRG..，偶数行为 GBGB..，8bit采样 */
	PIX_FMT_BAYER_GBRG8,	/**< Bayer 格式，奇数行为 GBGB..，偶数行为 RGRG..，8bit采样 */
	PIX_FMT_BAYER_GRBG8,	/**< Bayer 格式，奇数行为 GRGR..，偶数行为 BGBG..，8bit采样 */

	PIX_FMT_RAW,      /**< RAW 原始图像格式 */

	PIX_FMT_HSV,      /**< HSV 图像格式 */

	PIX_FMT_NB,       /**< 像素格式枚举数量标记 */
	PIX_FMT_YUV422,   /**< 半平面 YUV 4:2:2，16bpp */
	PIX_FMT_YVU422,   /**< 半平面 YVU 4:2:2，16bpp */
	PIX_FMT_UVY422,   /**< 半平面 UVY 4:2:2，16bpp */
	PIX_FMT_VUY422,   /**< 半平面 VUY 4:2:2，16bpp */
	PIX_FMT_RAW8,     /**< 8bit RAW 原始图像格式 */
	PIX_FMT_RAW16,    /**< 16bit RAW 原始图像格式 */
	PIX_FMT_2BIT,     /**< 2bit 图像格式 */
	PIX_FMT_NV12_I,	   /**< NV12格式，奇偶场模式 */
} IMPPixelFormat;

/**
* 通道裁剪结构体
*/
typedef struct {
	int enable;		/**< 裁剪使能，0关闭，非0开启；关闭时其余字段建议置0 */
	int left;		/**< 裁剪窗口左上角X坐标，单位pixel，开启时应为非负 */
	int top;		/**< 裁剪窗口左上角Y坐标，单位pixel，开启时应为非负 */
	int width;		/**< 裁剪窗口宽度，单位pixel，开启时应大于0且不超过输入宽度 */
	int height;		/**< 裁剪窗口高度，单位pixel，开启时应大于0且不超过输入高度 */
} IMPFSChnCrop;

/**
* 通道缩放结构体
*/
typedef struct {
	int enable;		/**< 缩放使能，0关闭，非0开启；关闭时其余字段建议置0 */
	int outwidth;	/**< 缩放输出宽度，单位pixel，开启时应大于0 */
	int outheight;	/**< 缩放输出高度，单位pixel，开启时应大于0 */
} IMPFSChnScaler;

/**
 * 通道属性结构体
 */
typedef struct {
	IMPFSI2DAttr i2dattr;       /**< I2D旋转/翻转属性，仅支持单一模式 */
	int picWidth;				/**< 图片宽度，单位pixel；CreateChn要求16对齐，SetChnAttr对非RAW格式要求至少8对齐 */
	int picHeight;				/**< 图片高度，单位pixel，应大于0；部分路径返回帧高度可能按16行补齐 */
	IMPPixelFormat pixFmt;		/**< 图片格式；物理通道不支持PIX_FMT_HSV/PIX_FMT_BGRA，RAW路径尺寸可能由驱动回填 */
	IMPFSChnCrop crop;			/**< 后级裁剪属性，单位pixel；当前SDK主要透传给驱动，调用方需保证窗口有效 */
	IMPFSChnScaler scaler;		/**< 缩放属性，单位pixel；当前SDK主要透传给驱动，调用方需保证尺寸有效 */
	int outFrmRateNum;			/**< 通道输出帧率分子；应与分母一起构成有效帧率，当前实现主要缓存/透传 */
	int outFrmRateDen;			/**< 通道输出帧率分母；应大于0，当前实现主要缓存/透传 */
	int nrVBs;					/**< Video缓冲区数量，应大于0；zeratul配置存在时需与cmdline预留缓冲匹配 */
	IMPFSChnCrop fcrop;			/**< 前级裁剪属性，先于crop/scaler生效，单位pixel；当前SDK主要透传给驱动 */
	int mirr_enable;			/**< 帧格式级镜像属性（非I2D镜像），0关闭，非0开启 */
} IMPFSChnAttr;

/**
 * struct frame_image_format
 * @type:	enum v4l2_buf_type; type of the data stream
 */
struct frame_image_format {
	unsigned int type;
	struct v4l2_pix_format pix;

	/* crop */
	bool	crop_enable;
	unsigned int crop_top;
	unsigned int crop_left;
	unsigned int crop_width;
	unsigned int crop_height;

	/* scaler */
	bool	scaler_enable;
	unsigned int scaler_out_width;
	unsigned int scaler_out_height;

	unsigned int rate_bits;
	unsigned int rate_mask;

	/* crop front */
	bool	fcrop_enable;
	unsigned int fcrop_top;
	unsigned int fcrop_left;
	unsigned int fcrop_width;
	unsigned int fcrop_height;
	bool	mirr_enable;
};

struct tisp_buffer {
	__u32			index;
	__u32			type;
	__u32			bytesused;
	__u32			flags;
	__u32			field;
	struct timeval		timestamp;
	struct v4l2_timecode	timecode;
	__u32			sequence;

	/* memory location */
	__u32			memory;
	union {
		__u32           offset;
		unsigned long   userptr;
		struct v4l2_plane *planes;
		__s32		fd;
	} m;
	__u32			length;
	__u32 			fps;

	union {
		struct {
			__u32 x;
			__u32 y;
			__u32 width;
			__u32 height;
		} crop;
		struct {
			__u32 uv_addr;
			__u32 stride;
			__u32 state;
			__u16 width;
			__u16 height;
		} joint;
	};

	__u32           reserved2;
	__u32           reserved2_len;
	__u32           reserved;
	__u32           reserved_len;
};

struct tisp_requestbuffers {
	unsigned int count;
	unsigned int type;	 /* enum tisp_buf_type */
	unsigned int memory; /* enum tisp_memory */
	unsigned int reserved[2];
};

/**
 * 多通道画面拼接属性。
 */
typedef struct {
	uint8_t position[12][12];	/**< 拼接布局表；使用前建议先整体填充为 0xff，再从左上角开始紧凑排列通道号，不可跨格跳行，position[0][0] 为输出通道 */
	int16_t width;				/**< 拼接成功后返回的输出总宽度 */
	int16_t height;				/**< 拼接成功后返回的输出总高度 */
	int32_t handler;			/**< 拼接句柄；创建成功后由SDK返回，后续查询或销毁时使用 */
}IMPFSJointAttr;

/**
 * @brief int IMP_FrameSource_CreateJoint(IMPFSJointAttr *joint_attr)
 *
 * 创建视频源拼接
 *
 * @param[in,out] joint_attr 拼接属性结构体指针；输入 position[12][12] 拼接布局，成功后返回 handler、width、height
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPFSJointAttr attr;
 * memset(&attr, 0xff, sizeof(IMPFSJointAttr));
 * //正确使用
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 0xff, 0xff},
 * {4,    0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * }
 *
 * //错误使用(跨格), 通道4丢失不进行拼接
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 4,    0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * }
 *
 * //错误使用(跨行)，通道4丢失不进行拼接
 * position[12][12] = {
 * {0,    3,    0xff, 0xff},
 * {1,    0xff, 0xff, 0xff},
 * {0xff, 0xff, 0xff, 0xff},
 * {4,    0xff, 0xff, 0xff},
 * }
 * @endcode
 *
 * @attention 调用IMP_FrameSource_CreateChn之后,调用IMP_FrameSource_EnableChn之前。
 * @attention joint_attr 不能为空；布局表必须从左上角连续填写通道号，空位用 0xff 结束，不支持跨格或跨行跳空。
 * @attention Direct模式下有限制：单路Direct模式下通道0不支持拼接；仅PRJ009和PRJ010支持双路Direct模式拼接，该模式下通道0只能位于上方并与通道3纵向拼接。
 */
int IMP_FrameSource_CreateJoint(IMPFSJointAttr *joint_attr);

typedef struct {
	uint8_t state;
	uint16_t chn_cnt;
	int32_t vaddr;
	int32_t paddr;
}IMPFSJointbufAttr;

typedef struct {
	int enable;
	int is_base;
	int width_max;
	int height_max;
	int width;
	int height;
	int stride;
	int sizeimage;
	int addr_offset;
	int addr_uv_offset;
	IMPFSJointbufAttr buf[5];
} IMPFSJointResultPar;
int IMP_FrameSource_GetJointResultPar(int chnNum, IMPFSJointResultPar *param);

int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr);
int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr);
int IMP_FrameSource_EnableChn(int chnNum);
int IMP_FrameSource_StreamOnChn(int chnNum);
int IMP_FrameSource_QBuf(int chnNum, struct tisp_buffer *buf);
int IMP_FrameSource_DQBuf(int chnNum, struct tisp_buffer *buf);
int IMP_FrameSource_GetIVDCBufLen(int *len);
int IMP_FrameSource_FrameDone(int chnNum);

/**
 * 释放 FrameSource 本层申请的资源（拼接管理结构、通道记录），回到 CreateChn
 * 之前的状态。走 IMP_Alloc_direct() 的 rmem 由 IMP_Alloc_Exit() 处理。
 *
 * 调用前需保证帧线程已停止，否则线程还在访问通道记录。可重复调用。
 */
void IMP_FrameSource_Exit(void);

#endif /* __FAST_IMP_FRAMESOURCE_H__ */
