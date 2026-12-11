/*
 * IMP公共数据结构头文件。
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
 * SDK-T15公共数据结构头文件
 */

/**
 * IMP 设备ID枚举定义.
 */
typedef enum {
	DEV_ID_FS,			/**< 视频源 */
	DEV_ID_ENC,			/**< 编码器 */
	DEV_ID_DEC,			/**< 解码器 */
	DEV_ID_IVS,			/**< 算法 */
	DEV_ID_OSD,			/**< 图像叠加 */
	DEV_ID_FG1DIRECT,		/**< FB FG1Direct */
	DEV_ID_RESERVED_START,	/**< 保留设备ID起始值 */
	DEV_ID_RESERVED_END = 23,	/**< 保留设备ID结束值 */
	NR_MAX_DEVICES,			/**< 最大设备数量 */
} IMPDeviceID;

/**
 * IMPCell结构体定义.
 *
 * @attention SDK接口通常只在调用期间读取 IMPCell 内容，不保存调用方传入的
 * 结构体指针；调用返回后该结构体可复用。groupID 和 outputID 的有效范围
 * 由对应模块决定，不能用同一组固定上限套用所有 deviceID。
 */
typedef struct {
	IMPDeviceID	deviceID;		/**< 设备ID；必须是当前接口支持的模块ID，保留ID不可作为普通模块使用 */
	int			groupID;		/**< 组ID；有效范围由 deviceID 对应模块决定 */
	int			outputID;		/**< 输出ID；作为源节点时表示输出端口号，作为目标节点时通常应为0 */
} IMPCell;

/**
 * IMP 指定内存结构体定义.
 *
 * @attention 该结构体只给IMP_FrameSource_CreateChn_Ext调用
 * 支持指定内存创建通道，不使用内存池创建通道。
 */
typedef struct {
	uint32_t fixed_paddr;		/**< 固定物理地址；*/
	uint32_t fixed_vaddr;		/**< 固定虚拟地址；*/
	uint32_t fixed_size;		/**< 固定缓冲区大小；*/
} IMPFixedBufPool;

/**
 * IMP帧图像信息定义.
 *
 * @attention 该结构多数情况下由SDK返回并维护，调用者不要释放 phyAddr、
 * virAddr、pool 或 priv 指向/关联的内部资源；必须按对应 Get 接口要求
 * 调用 Release 后才算归还。Release 后地址和 priv 元数据立即失效。
 * @attention priv[0] 是柔性尾部元数据占位；只有SDK分配的帧才可能带有足够
 * 尾部空间，应用在栈上声明 IMPFrameInfo 时不能访问或写入 priv。
 */
typedef struct {
	int index;			/**< 帧序号；由产生该帧的模块维护 */
	int pool_idx;			/**< 帧缓冲池编号；由SDK维护，应用不要自行修改 */

	uint32_t width;			/**< 帧宽，单位pixel；部分模块可能返回对齐后的步幅宽度 */
	uint32_t height;		/**< 帧高，单位pixel；部分模块可能返回对齐后的行数 */
	uint32_t pixfmt;		/**< 帧的图像格式，取值参考 @ref IMPPixelFormat，但具体模块只支持其中一部分 */
	uint32_t size;			/**< 帧所占用空间大小，单位byte；不一定等于可视宽高按像素格式计算的大小 */

	uint32_t phyAddr;		/**< 帧数据的物理地址，仅在释放前有效 */
	uint32_t virAddr;		/**< 帧数据的虚拟地址，仅在释放前有效 */
	uint32_t direct_phyAddr;	/**< 直通/IVDC帧使用的物理地址，普通帧通常为0 */

	void *pool;			/**< 由 SDK 维护的帧缓冲池句柄，应用应视为不透明字段 */
	int64_t timeStamp;		/**< 帧时间戳，单位us */
	uint32_t priv[0];		/**< 由 SDK 维护的附加元数据，应用不可读写 */
} IMPFrameInfo;

/**
 * IMP帧时间参数.
 */
typedef struct {
	uint64_t ts;						/**< 目标时间戳，单位us */
	uint64_t minus;						/**< 预留字段，接口未参与帧匹配，建议置0 */
	uint64_t plus;						/**< 预留字段，接口未参与帧匹配，建议置0 */
} IMPFrameTimestamp;

/**
 * 编解码协议类型
 *
 * @attention 该枚举没有 *_BUTT 边界值，不能用 < BUTT 形式判断有效性。
 * 具体接口支持的取值不同：解码当前仅支持 PT_JPEG，编码通道支持范围以
 * IMP_Encoder_CreateChn 等接口说明为准。
 */
typedef enum {
	PT_JPEG,					/**< JPEG图像协议类型 */
	PT_H264,					/**< H.264视频协议类型 */
	PT_H265,					/**< H.265视频协议类型 */
} IMPPayloadType;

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

	PIX_FMT_BAYER_BGGR12,	/**< Bayer 格式，奇数行为 BGBG..，偶数行为 GRGR..，12bit采样 */
	PIX_FMT_BAYER_RGGB12,	/**< Bayer 格式，奇数行为 RGRG..，偶数行为 GBGB..，12bit采样 */
	PIX_FMT_BAYER_GBRG12,	/**< Bayer 格式，奇数行为 GBGB..，偶数行为 RGRG..，12bit采样 */
	PIX_FMT_BAYER_GRBG12,	/**< Bayer 格式，奇数行为 GRGR..，偶数行为 BGBG..，12bit采样 */

	PIX_FMT_BAYER_BGGR16,	/**< Bayer 格式，奇数行为 BGBG..，偶数行为 GRGR..，16bit采样 */
	PIX_FMT_BAYER_RGGB16,	/**< Bayer 格式，奇数行为 RGRG..，偶数行为 GBGB..，16bit采样 */
	PIX_FMT_BAYER_GBRG16,	/**< Bayer 格式，奇数行为 GBGB..，偶数行为 RGRG..，16bit采样 */
	PIX_FMT_BAYER_GRBG16,	/**< Bayer 格式，奇数行为 GRGR..，偶数行为 BGBG..，16bit采样 */
} IMPPixelFormat;

/**
 * IMP点坐标信息.
 */
typedef struct {
	int		x;			/**<横坐标	*/
	int		y;			/**<纵坐标	*/
} IMPPoint;

/**
 * IMP 矩形区域信息.
 *
 * 如下图所示，当p0(100,100)作为起始点，要使width和height为100时，则p1为(199,199)
 * width = abs(p1.x-p0.x)+1   height = abs(p1.y-p0.y)+1  点数等于距离+1
 * p0(100,100) _____100______
 *			  |				 |
 *			  |				 |
 *		   100|				 |
 *			  |				 |
 *			  |______________|
 *							 p1(199,199)
 *
 */
typedef struct {
	IMPPoint		p0;		/**<左上角点坐标信息  */
	IMPPoint		p1;		/**<右下角点坐标信息  */
} IMPRect;

/**
 * IMP 直线端点信息。
 */
typedef struct {
	IMPPoint		p0;		/**<横线：直线的左端点 竖线：直线的右端点 */
}IMPLine;

/**
 * @brief 按当前头文件内支持的少量像素格式估算图像字节数。
 *
 * @param[in] width 图像宽度，单位像素
 * @param[in] height 图像高度，单位像素
 * @param[in] imp_pixfmt 图像格式
 *
 * @retval >0 支持格式对应的图像大小，单位byte
 * @retval 0 当前 inline 未覆盖的像素格式或宽高为0
 *
 * @attention 该函数只处理 switch 中列出的格式；未知格式不会报错而是返回0。
 * 调用者应自行保证 width * height 不发生整型溢出。
 */
static inline int calc_pic_size(int width, int height, IMPPixelFormat imp_pixfmt)
{
	int bpp1 = 0, bpp2 = 1,size;

#define BPP(FMT, A, B) case FMT: bpp1 = A;bpp2 = B;break
	switch (imp_pixfmt) {
		BPP(PIX_FMT_NV12, 3, 2);
		BPP(PIX_FMT_NV12_I, 3, 2);
		BPP(PIX_FMT_YUV422, 2, 1);	 /**< 半平面 YUV 4:2:2，16bpp */
		BPP(PIX_FMT_YVU422, 2, 1);	  /**< 半平面 YVU 4:2:2，16bpp */
		BPP(PIX_FMT_UVY422, 2, 1);	  /**< 半平面 UVY 4:2:2，16bpp */
		BPP(PIX_FMT_VUY422, 2, 1);	  /**< 半平面 VUY 4:2:2，16bpp */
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
 * @brief 将少量像素格式转换为调试字符串。
 *
 * @param[in] imp_pixfmt 图像格式
 *
 * @retval 非NULL 指向内部静态字符串，调用者不能释放或修改
 * @retval NULL 当前 inline 未覆盖的像素格式
 *
 * @attention 当前仅返回 PIX_FMT_NV12 和 PIX_FMT_YUYV422 的字符串。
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
 * @brief 将NV12帧追加写入调试文件。
 *
 * @param[in] frame NV12帧信息；必须有效。
 * @param[in] pst 文件名标识；必须有效。
 *
 * @attention 输出文件路径固定为 /tmp/mountdir/<pst>_ctnsnap_<pool_idx>.nv12。
 * 只有该文件已经存在且可读写时接口才会追加写入；否则直接返回。接口按NV12布局
 * 读取 frame->virAddr，调用者需保证帧在调用期间仍有效。
 */
void nv12dump_continues(IMPFrameInfo *frame,char *pst);

/**
 * @fn void NV12dump(IMPFrameInfo *frame,char *pst)
 *
 * @brief 将NV12帧写入独立调试文件。
 *
 * @param[in] frame NV12帧信息；必须有效。
 * @param[in] pst 文件名标识；必须有效。
 *
 * @attention 输出文件路径固定为 /tmp/mountdir/pic_<count>_<pst>.yuv。
 * 接口会创建/覆盖该文件，按NV12布局读取 frame->virAddr；调用者需保证帧在
 * 调用期间仍有效。当前实现没有关闭成功写入后的 FILE *，仅建议调试时使用。
 */
void NV12dump(IMPFrameInfo *frame,char *pst);

/**
 * @fn int get_bootup_timer(char *argv)
 *
 * @brief 输出启动计时信息。
 *
 * @param[in] argv 日志前缀字符串；必须有效。
 *
 * @retval 0 成功
 * @retval -1 读取计时寄存器失败
 *
 * @attention 仅在 Zeratul 标识存在时读取TCU寄存器并打印；其他平台直接返回0。
 * argv 作为日志前缀传入，必须是有效字符串指针。
 */
int get_bootup_timer(char *argv);
#define DEBUG_INFO(a) { char buf[128] = ""; snprintf(buf, sizeof(buf), "[%s--%d %s ]", __func__, __LINE__, (a)?(a):""); get_bootup_timer(buf); }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_COMMON_H__ */
