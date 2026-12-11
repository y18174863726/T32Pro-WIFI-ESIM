/*
 * IMP视频源头文件。
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_FRAMESOURCE_H__
#define __IMP_FRAMESOURCE_H__

#include "imp_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * 视频源模块头文件
 */

/**
 * @defgroup IMP_FrameSource
 * @ingroup imp
 * @brief FrameSource，是IMP系统的图像数据源，可设置图像的分辨率、裁减、缩放等属性，以及后端降噪功能
 *
 * FrameSource是一个数据流相关概念，可以设置图像分辨率，格式等，并向后端提供原始图像。
 *
 * FrameSource的结构如下图：
 * @image html FrameSource.png
 * 如上图所示，FrameSource有三路输出，三路输出均可用来编码，其中：
 * * 通道 0一般作为超清视频流
 * * 通道 1一般作为高清视频流，或者IVS只能算法的数据源
 * * 通道 2一般作为标清视频流，或者JPEG抓图数据源
 */

/**
* 定义返回值
*/
enum
{
	IMP_OK_FS_ALL 					= 0x0 , 		/* 运行正常 */
	/* 视频源 */
	IMP_ERR_FS_CHNID 				= 0x80010001,	/* 通道 ID 超出合法范围 */
	IMP_ERR_FS_PARAM 				= 0x80010002,	/* 参数超出合法范围 */
	IMP_ERR_FS_EXIST 				= 0x80010004,	/* 试图申请或者创建已经存在的设备、通道或者资源 */
	IMP_ERR_FS_UNEXIST 				= 0x80010008,	/* 试图使用或者销毁不存在的设备、通道或者资源 */
	IMP_ERR_FS_NULL_PTR 			= 0x80010010,	/* 函数参数中有空指针 */
	IMP_ERR_FS_NOT_CONFIG 			= 0x80010020,	/* 使用前未配置 */
	IMP_ERR_FS_NOT_SUPPORT 			= 0x80010040,	/* 不支持的参数或者功能 */
	IMP_ERR_FS_PERM 				= 0x80010080,	/* 操作不允许 */
	IMP_ERR_FS_NOMEM 				= 0x80010100,	/* 分配内存失败 */
	IMP_ERR_FS_NOBUF 				= 0x80010200,	/* 分配缓冲区失败 */
	IMP_ERR_FS_BUF_EMPTY 			= 0x80010400,	/* 缓冲区中无数据 */
	IMP_ERR_FS_BUF_FULL 			= 0x80010800,	/* 缓冲区中数据满 */
	IMP_ERR_FS_SYS_NOTREADY 		= 0x80011000,	/* 系统没有初始化或没有加载相应模块 */
	IMP_ERR_FS_OVERTIME 			= 0x80012000,	/* 等待超时 */
	IMP_ERR_FS_RESOURCE_REQUEST 	= 0x80014000,	/* 资源创建、申请失败 */
};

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
 * 视频源通道类型。
 */
typedef enum {
	FS_PHY_CHANNEL,			/**< 物理通道 */
	FS_EXT_CHANNEL,			/**< 拓展通道 */
	FS_INJ_CHANNEL,         /**< 外部注入通道 */
} IMPFSChnType;
/** @attention 通道0必须使用 FS_PHY_CHANNEL，其他通道类型是否可用还取决于创建接口和当前pipeline。 */

/**
* 通道FIFO类型
*/
typedef enum {
	FIFO_CACHE_PRIORITY = 0,	/**< FIFO 优先缓存，然后输出数据 */
	FIFO_DATA_PRIORITY,			/**< FIFO 优先输出数据，然后缓存 */
} IMPFSChnFifoType;
/** @attention IMPFSChnFifoAttr::type 只能传入上述定义值。 */

/**
* 通道FIFO属性结构体
*/
typedef struct {
	int maxdepth;				/**< FIFO最大深度，单位帧，范围[0, NR_MAX_FRAME_DELAY] */
	IMPFSChnFifoType type;			/**< 通道FIFO类型，只能使用 IMPFSChnFifoType 中定义值 */
} IMPFSChnFifoAttr;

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
	IMPFSChnType type;			/**< 通道类型；通道0必须为FS_PHY_CHANNEL */
	IMPFSChnCrop fcrop;			/**< 前级裁剪属性，先于crop/scaler生效，单位pixel；当前SDK主要透传给驱动 */
	int mirr_enable;			/**< 帧格式级镜像属性（非I2D镜像），0关闭，非0开启 */
} IMPFSChnAttr;
/** @attention 新建 IMPFSChnAttr 建议先整体清零，再显式填写尺寸、格式、帧率、缓冲数和通道类型；SetChnAttr会整体覆盖SDK侧缓存，局部修改应先Get再改再Set。 */

/**
 * 视频源YUV帧宽高对齐粒度。
 */
typedef enum {
	FRAME_ALIGN_8BYTE,	/**< 按8byte对齐 */
	FRAME_ALIGN_16BYTE,	/**< 按16byte对齐 */
	FRAME_ALIGN_32BYTE,	/**< 按32byte对齐 */
} FSChannelYuvAlign;
/** @attention w/h 应只使用上述定义值。 */

/**
 * YUV宽高对齐粒度配置。
 */
struct yuvaliparm{
	FSChannelYuvAlign w;	/**< 图像宽度对齐粒度，只能使用 FSChannelYuvAlign 定义值 */
	FSChannelYuvAlign h;	/**< 图像高度对齐粒度，只能使用 FSChannelYuvAlign 定义值 */
};

/**
 * YUV帧自定义对齐配置。
 */
typedef struct {
	int32_t enable;		/**< 0使用SDK默认对齐行为；非0按 param 指定的宽高对齐方式处理 */
	struct yuvaliparm param;	/**< 自定义宽高对齐配置 */
} IMPFrameAlign;
/** @attention IMP_FrameSource_SetYuvAlign 会整体拷贝该结构到SDK缓存；新建配置建议先清零，只有 enable != 0 时才填写 param。 */

/**
 * 子码流在线共享缓冲配置。
 */
typedef struct {
	int enable;			/**< 0关闭子码流在线共享模式；非0使能 */
	int max_width;		/**< 通道所在组的最大宽度，组内通道需保持一致 */
	int sub_mem_line;	/**< 共享缓冲区行数，需16对齐，且至少为组内最大高度 + 2 */
} IMPFSSubStreamAttr;
/** @attention 仅对 chnNum % 3 != 0 的子码流通道生效；调用时通道必须处于已创建未使能状态。 */

/**
 * @fn int IMP_FrameSource_GetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr)
 *
 * 获取I2d属性
 *
 * @param[in] chnNum 需要查询的通道编号
 * @param[out] pI2dAttr 用于返回当前I2D配置的输出结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 返回的I2D属性满足互斥约束：flip、mirror、rotate三种模式同一时刻仅支持一种；
 * 设置阶段不额外校验rotate_angle，若取值非0/90/180/270，则实际执行时按0度处理。
 *
 * @attention 需在 IMP_System_Init 之后调用；该接口返回的是SDK侧缓存的通道属性，不会主动触发一次硬件状态刷新。
 */
int IMP_FrameSource_GetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr);

/**
 * @fn int IMP_FrameSource_SetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr)
 *
 * 设置I2d属性
 *
 * @param[in] chnNum 需要配置的通道编号
 * @param[in] pI2dAttr 翻转、镜像、旋转等I2D配置
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 设置通道的I2D属性，包括旋转/翻转/镜像；\n
 * 接口仅校验flip_enable、mirr_enable、rotate_enable三者互斥，\n
 * 不单独校验rotate_angle；若取值非0/90/180/270，则实际执行时按0度处理。当i2d_enable为0时其余字段将被忽略。
 *
 * @attention 如果希望通道从第一帧开始就按新配置输出，建议在 IMP_FrameSource_EnableChn 之前完成设置。
 */
int IMP_FrameSource_SetI2dAttr(int chnNum,IMPFSI2DAttr *pI2dAttr);


/**
 * @fn int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * 创建通道
 *
 * @param[in] chnNum 通道号
 * @param[in] chnAttr 通道属性结构体指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 创建通道，给后端模块提供数据源; \n
 * 可以设置通道的相关属性，包括：图片宽度，图片高度，图片格式，通道的输出帧率, 缓存buf数，裁剪和缩放属性。\n
 * 对于T10，通道0、1只能被设置为物理通道，通道2,3只能被设置为拓展通道。
 *
 * @attention 必须在 IMP_System_Init 成功之后调用。
 * @attention chnAttr 必须有效，且 picWidth 需要16对齐。后续仅用
 * @ref IMP_FrameSource_SetChnAttr 修改已创建通道时，picWidth 至少需要8对齐。
 * 通道0必须配置为 FS_PHY_CHANNEL。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 * @attention 应先创建通道，再使能通道或绑定到运行中的数据链路。典型顺序为
 * IMP_FrameSource_CreateChn -> 可选
 * IMP_FrameSource_SetChnAttr/IMP_FrameSource_SetChnAttr_Expand/IMP_FrameSource_SetFrameDepth
 * -> IMP_System_Bind -> IMP_FrameSource_EnableChn。
 */
int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_DestroyChn(int chnNum)
 *
 * 销毁通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 销毁通道
 *
 * @attention 如果程序调用过IMP_FrameSource_EnableChn，一定要调用IMP_FrameSource_DisableChn之后，再使用此函数。
 * 销毁前还应确保没有未释放的 IMP_FrameSource_GetFrame 或
 * IMP_FrameSource_GetFrameEx 返回帧。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_DestroyChn(int chnNum);

/**
 * @fn int IMP_FrameSource_EnableChn(int chnNum)
 *
 * 使能通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 按已配置的通道格式、缓存布局和可选FIFO策略启动通道，并开始向后级模块提供帧数据。
 *
 * @attention 在调用前，通道必须已经创建，且上游sensor/ISP链路应已具备输出图像的条件。
 * 会在本次使能时应用此前通过 SetChnAttr、SetChnFifoAttr、SetPool、SetChnAttr_Expand
 * 等接口配置的运行期资源。
 * @attention 建议在 IMP_System_Bind 完成后再使能FrameSource通道，避免启动后再改运行中的数据链路。
 * 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_EnableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_DisableChn(int chnNum)
 *
 * 关闭通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 停止通道取流，冲刷待处理帧，并释放 IMP_FrameSource_EnableChn 创建的运行期资源。
 *
 * @attention 仅对运行中的通道调用。若此前通过 IMP_FrameSource_GetFrame 或 IMP_FrameSource_GetFrameEx 获取过帧，
 * 必须先调用对应Release接口释放后再关闭通道；关闭后不要继续使用旧帧指针。
 * @attention 关闭通道后再执行 IMP_System_UnBind 和 IMP_FrameSource_DestroyChn。调用方必须保证
 * 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_DisableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_SetIvdcMemLine(int ivdc_mem_line)
 *
 * 设置单摄直通下ivdc_mem_line大小，此参数影响内存使用
 *
 * @param[in] ivdc_mem_line 参数值越大，内存使用越多，编码越稳定
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 配置单摄IVDC直通路径使用的行缓存深度。数值越大，占用内存越多，但通常能为编码留出更多缓冲余量。
 *
 * @attention 必须在 IMP_System_Init 之后、通道0 IMP_FrameSource_EnableChn 之前调用；通道0已经运行时当前实现返回错误。
 * @attention 仅支持单摄IVDC直通模式（当前实现要求 direct_mode == 1）；ivdc_mem_line 有效范围为0~6480。
 */
int IMP_FrameSource_SetIvdcMemLine(int ivdc_mem_line);

/**
 * @fn int IMP_FrameSource_GetChnAttr(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * 获得通道属性
 *
 * @param[in] chnNum 通道号
 *
 * @param[out] chnAttr 通道属性结构体指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 返回SDK侧维护的通道配置，包括输出尺寸、像素格式、帧率、缓存数、裁剪、缩放以及I2D设置等。
 *
 * @attention chnAttr 不能为空。通道使能后，部分字段可能已经被驱动按实际可用格式或尺寸规范化，读取结果应以返回值为准。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetChnAttr(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr)
 *
 * 设置通道属性
 *
 * @param[in] chnNum 通道号
 *
 * @param[in] chnAttr 通道属性结构体指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 更新SDK侧维护的通道配置，包括输出尺寸、像素格式、帧率、缓存数、裁剪、缩放以及I2D设置等。
 *
 * @attention chnAttr 不能为空；picWidth 对非RAW格式至少需要8对齐，通道0必须保持
 * FS_PHY_CHANNEL。建议在 IMP_FrameSource_EnableChn 之前完成设置；该接口会整体覆盖
 * SDK侧缓存的通道属性，若只想修改部分字段，应先Get再改字段后Set。实际取流时驱动仍可能
 * 对部分参数进行规范化处理。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_SetFrameDepthCopyType(int chnNum, int b_nocopy_depth)
 *
 * 设置是否拷贝模式获取图像
 *
 * @param[in] chnNum 通道的编号
 * @param[in] b_nocopy_depth 是否拷贝模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark b_nocopy_depth 为0时使用拷贝型depth缓存；非0时启用no-copy depth路径。启用no-copy后，后续若将depth设置为非0，接口会把有效depth扩展为该通道的缓冲数。
 *
 * @attention 仅可在当前depth为0时切换该模式；若要从no-copy切回拷贝模式，需先将depth重新设置为0。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetFrameDepthCopyType(int chnNum, int b_nocopy_depth);

/**
 * @fn IMP_FrameSource_SetFrameDepth(int chnNum, int depth)
 *
 * 设置可获取的图像最大深度
 *
 * @param[in] chnNum 通道的编号
 * @param[in] depth 设置可获取的图像最大深度值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark
 *
 * 1.此接口用于设置某一通道缓存的视频图像帧数。当用户设置缓存多帧视频图像时，用户可以获取到一定数目的连续图像数据。
 *
 * 2.若指定depth为0，表示不需要系统为该通道缓存图像，故用户获取不到该通道图像数据。系统默认不为通道缓存图像，即depth默认为0。
 *
 * 3.系统将自动更新最旧的图像数据，保证用户一旦开始获取，就可获取到最近最新的图像。
 *
 * 4.系统因获取不到图像而自动停止缓存新的图像，用户也不能获取新的图像。因此建议用户保证获取和释放接口配对使用。
 *
 * 5.系统将自动更新用户仍未获取的最旧的图像数据，保证缓存的图像队列为最近最新的图像。由于用户不能保证获取速度，导致获取的可能不是连续的图像。
 *
 * @attention depth > 0 时必须在IMP_FrameSource_EnableChn之后调用；depth == 0
 * 用于关闭并释放depth缓存。当前实现只允许从0切到正值，或从正值切回0；不能直接把一个
 * 正depth修改为另一个正depth。
 * @attention 调用方必须限制 0 <= depth <= NR_MAX_FS_DEPTH 且
 * 0 <= chnNum < NR_MAX_FS_CHNS，非法范围不属于有效输入。
 */
int IMP_FrameSource_SetFrameDepth(int chnNum, int depth);

/**
 * @fn IMP_FrameSource_GetFrameDepth(int chnNum, int *depth);
 *
 * 获取的图像最大深度
 *
 * @param[in] chnNum 通道的编号
 * @param[out] depth 获取的图像最大深度值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 读取当前通道实际生效的帧缓存深度。
 *
 * @attention depth 不能为空。如果启用了no-copy depth，返回的非0深度值可能与SDK内部扩展后的通道缓冲数一致。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetFrameDepth(int chnNum, int *depth);

/**
 * @fn IMP_FrameSource_GetFrame(int chnNum, IMPFrameInfo **frame);
 *
 * 获取的图像
 *
 * @param[in] chnNum 通道的编号
 * @param[out] frame 获取的图像
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark
 *
 * 1.此接口可以获取指定通道的视频图像信息。图像信息主要包括：图像的宽度、高度、像素格式、时间戳以及图片数据起始地址。
 *
 * 2.返回的frame指向SDK内部缓存，成功后必须使用同一chnNum调用IMP_FrameSource_ReleaseFrame释放。
 *
 * 3.IMPFrameInfo中的phyAddr、virAddr、direct_phyAddr、pool、priv仅在释放前有效，其中priv为内部元数据，应用不可读写。
 *
 * 4.IMPFrameInfo::timeStamp的单位为us。
 *
 * 5.此接口需在通道已启用后才有效。
 *
 * 6.支持多次获取后再释放，但建议获取和释放接口配对使用。
 *
 * 7.该接口默认超时时间为2s，即2s内仍未获取到图像，则超时返回。
 *
 * 8.当通道使用no-copy depth且未启用YUV对齐时，接口可能在返回前将frame->height向上按16对齐。
 *
 * @attention 调用前必须先通过 IMP_FrameSource_SetFrameDepth(chnNum, depth) 设置
 * 正的depth；否则无法获得有效帧。frame 必须是有效输出指针；每次成功获取后都应使用同一通道调用
 * @ref IMP_FrameSource_ReleaseFrame 释放。
 */
int IMP_FrameSource_GetFrame(int chnNum, IMPFrameInfo **frame);

/**
 * @fn IMP_FrameSource_GetTimedFrame(int chnNum, IMPFrameTimestamp *framets, int block, void *framedata, IMPFrameInfo *frame);
 *
 * 获取指定时间的图像
 *
 * @param[in] chnNum 通道的编号
 * @param[in] framets 时间信息；framets->ts为目标时间戳(单位us)，framets->minus和framets->plus未参与帧匹配，建议置0
 * @param[in] block 阻塞属性
 * @param[in] framedata 拷贝图像的内存指针
 * @param[in] frame 获取到图像信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark
 *
 * 1.此接口从内部缓存中选择时间最接近framets->ts的图像，并将图像数据拷贝到framedata，frame返回一份元数据副本。
 *
 * 2.若block非0，接口最长等待5 s；若block为0且当前没有满足条件的帧，则立即返回失败。
 *
 * 3.此接口返回的frame不需要再调用IMP_FrameSource_ReleaseFrame。
 *
 * 4.此接口需在通道已启用后才有效。
 *
 * 5.此接口需要先设置IMP_FrameSource_SetMaxDelay和IMP_FrameSource_SetDelay，本质上先配置内部fifo_frame_maxcnt。
 *
 * 6.对于NV12/NV21图像，接口按width*height和width*height/2拷贝Y/UV数据，并在返回前将frame->size重写为width*height*3/2。
 *
 * @attention framets、framedata 和 frame 必须有效，且调用者需要保证
 * framedata 指向的缓冲区足够容纳拷贝出的图像数据。
 */
int IMP_FrameSource_GetTimedFrame(int chnNum, IMPFrameTimestamp *framets, int block, void *framedata, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_ReleaseFrame(int chnNum, IMPFrameInfo *frame);
 *
 * 释放获取的图像
 *
 * @param[in] chnNum 通道的编号
 * @param[in] frame 释放获取的图像
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 该接口将 @ref IMP_FrameSource_GetFrame 获取到的帧缓冲归还给通道。
 *
 * @attention 仅可释放由IMP_FrameSource_GetFrame获取且尚未释放的同一指针；
 * 不要对IMP_FrameSource_GetTimedFrame返回的frame调用本接口，也不要传入其他来源的指针，相关行为未定义。
 */
int IMP_FrameSource_ReleaseFrame(int chnNum, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_SnapFrame(int chnNum, IMPPixelFormat fmt, int width, int height, void *framedata, IMPFrameInfo *frame);
 *
 * 获取图像
 *
 * @param[in] chnNum 通道的编号
 * @param[in] fmt    图像格式
 * @param[in] width  图像宽度
 * @param[in] height 图像高度
 * @param[in] framedata 拷贝图像的内存指针
 * @param[in] frame 获取到图像信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark
 *
 * 1.此接口可以获取一帧指定格式和大小的图像；目前格式支持NV12，YUYV422；大小和通道分辨率一致；不需要调用IMP_FrameSource_SetFrameDepth接口.
 *
 * 2.此接口需在通道已启用后才有效。
 *
 *
 * @attention framedata 和 frame 必须有效，且调用者需要保证目标缓冲区足够
 * 容纳请求的图像数据。
 */
int IMP_FrameSource_SnapFrame(int chnNum, IMPPixelFormat fmt, int width, int height, void *framedata, IMPFrameInfo *frame);

/**
 * @fn IMP_FrameSource_SetMaxDelay(int chnNum, int maxcnt);
 *
 * 设置最大延迟帧数
 *
 * @param[in] chnNum 通道的编号
 * @param[in] maxcnt 最大延迟，单位帧
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 配置延时取帧相关FIFO允许缓存的最大帧数，也是 IMP_FrameSource_SetDelay 可设置延时的上限。
 *
 * @attention 使用时需要在函数IMP_FrameSource_CreateChn与IMP_FrameSource_EnableChn之间调用；
 * maxcnt 必须位于 [0, NR_MAX_FRAME_DELAY]。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetMaxDelay(int chnNum, int maxcnt);

/**
 * @fn IMP_FrameSource_GetMaxDelay(int chnNum, int *maxcnt);
 *
 * 获取最大延迟帧数
 *
 * @param[in] chnNum 通道的编号
 * @param[out] maxcnt 最大延迟，单位帧
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 获取当前配置的最大延时FIFO深度。
 *
 * @attention 使用时需要在函数IMP_FrameSource_CreateChn之后；maxcnt 不能为空。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetMaxDelay(int chnNum, int *maxcnt);

/**
 * @fn IMP_FrameSource_SetDelay(int chnNum, int cnt);
 *
 * 设置延迟帧数
 *
 * @param[in] chnNum 通道的编号
 * @param[in] cnt 延迟，单位帧
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 配置延时取帧的目标延时帧数，单位为帧，且该值不能超过 IMP_FrameSource_SetMaxDelay 设置的上限。
 *
 * @attention 使用时需要在函数IMP_FrameSource_SetMaxDelay之后调用，cnt 必须位于
 * [0, NR_MAX_FRAME_DELAY]，且不能大于当前 maxcnt。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetDelay(int chnNum, int cnt);

/**
 * @fn IMP_FrameSource_GetDelay(int chnNum, int *cnt);
 *
 * 获取延迟帧数
 *
 * @param[in] chnNum 通道的编号
 * @param[out] cnt 延迟，单位帧
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 获取当前配置的延时帧数。
 *
 * @attention 使用时需要在通道创建之后调用；cnt 不能为空。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetDelay(int chnNum, int *cnt);

/**
 * @fn IMP_FrameSource_SetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);
 *
 * 设置通道最大缓存FIFO属性
 *
 * @param[in] chnNum 通道的编号
 * @param[in] attr	FIFO属性，包括 FIFO最大深度，单位帧；FIFO 类型.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 该便捷接口会同时配置FIFO深度和FIFO行为，且接口还会将初始延时帧数同步设置为 attr->maxdepth。
 *
 * @attention 使用时需要在函数IMP_FrameSource_CreateChn与IMP_FrameSource_EnableChn之间调用；
 * attr 不能为空，attr->maxdepth 必须位于 [0, NR_MAX_FRAME_DELAY]。
 * @attention attr->type 只能传 FIFO_CACHE_PRIORITY 或 FIFO_DATA_PRIORITY。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);

/**
 * @fn IMP_FrameSource_GetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);
 *
 * 获取通道最大缓存FIFO属性
 *
 * @param[in] chnNum 通道的编号
 * @param[out] attr	FIFO属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 返回该通道当前缓存的FIFO策略和最大FIFO深度。
 *
 * @attention 使用时需要在函数IMP_FrameSource_CreateChn之后；attr 不能为空。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetChnFifoAttr(int chnNum, IMPFSChnFifoAttr *attr);

/**
 * @fn int IMP_FrameSource_GetFrameEx(int chnNum,IMPFrameInfo **frame);
 *
 * 多进程获取帧信息接口
 *
 * @param[in] chnNum 通道的编号
 * @param[out] frame 输出帧信息.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 多进程取帧辅助接口。主进程下返回的是引用底层缓冲的SDK内部元数据副本；子进程下会把共享帧映射到本进程，并返回一份本地元数据副本。
 * @remark 未启用YUV对齐时，接口可能会在返回前将高度向上补齐到16行边界。
 *
 * @attention 仅对运行中的通道使用，并且每次成功获取后都要用同一通道调用 IMP_FrameSource_ReleaseFrameEx 成对释放。
 */
int IMP_FrameSource_GetFrameEx(int chnNum,IMPFrameInfo **frame);

/**
 * @fn int IMP_FrameSource_ReleaseFrameEx(int chnNum,IMPFrameInfo *pframe);
 *
 * 多进程释放帧接口
 *
 * @param[in] chnNum 通道的编号
 * @param[out] pframe 帧信息.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 释放由 IMP_FrameSource_GetFrameEx 获取的帧。主进程下会减少内部VBM引用计数；子进程下会通过IPC通知主进程释放对应帧。
 *
 * @attention 仅可传入 IMP_FrameSource_GetFrameEx 返回的原始指针，且不能混用其他通道的帧。
 */
int IMP_FrameSource_ReleaseFrameEx(int chnNum,IMPFrameInfo *pframe);

/**
 * @brief IMP_FrameSource_SetPool(int chnNum, int poolID);
 *
 * 将视频源通道绑定到内存池。
 *
 * @param[in] chnNum		通道编号.
 * @param[in] poolID		内存池编号.
 *
 * @retval 0				成功.
 * @retval 非0				失败.
 *
 * @remarks 将指定通道绑定到已有的内存池后，后续运行期缓冲会优先从该内存池中分配，而不是走默认rmem路径，有助于减少rmem碎片。
 * @remarks 同一进程内每个通道仅允许绑定一次；重复绑定会返回错误。
 *
 * @attention 应在通道真正申请运行期缓冲前调用，通常是在 IMP_FrameSource_EnableChn 或 IMP_FrameSource_ExternInject_EnableChn 之前。
 * chnNum 必须满足 0 <= chnNum < 32；chnNum == 32 或更大值不属于支持范围。
 */
int IMP_FrameSource_SetPool(int chnNum, int poolID);

/**
 * @brief IMP_FrameSource_GetPool(int chnNum);
 *
 * 通过channel ID 获取poolID.
 *
 * @param[in] chnNum       通道编号.
 *
 * @retval  >=0 && < 32    成功.
 * @retval  <0			   失败.
 *
 * @remarks 返回此前通过 IMP_FrameSource_SetPool 绑定的内存池ID；若该通道尚未绑定内存池，则返回错误。
 *
 * @attention 该接口更适合做诊断或校验前序绑定是否生效。
 * chnNum 必须满足 0 <= chnNum < 32；chnNum == 32 或更大值不属于支持范围。
 */
int IMP_FrameSource_GetPool(int chnNum);
/**
 * @fn int IMP_FrameSource_ExternInject_CreateChn(int chnNum, IMPFSChnAttr *chnAttr)
 *
 * 创建通道
 *
 * @param[in] chnNum 通道号
 * @param[in] chnAttr 通道属性结构体指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 创建模拟通道，导入外部NV12数据，给后端模块提供数据源; \n
 * 可以设置通道的相关属性，包括：图片宽度，图片高度，图片格式，通道的输出帧率, 缓存buf数，不支持裁剪和缩放属性。\n
 *
 * @attention 接口要求导入通道的宽度按16byte对齐，且通道0必须配置为 FS_PHY_CHANNEL。
 * 当前实现按 chnAttr->nrVBs 创建外部注入空闲/占用FIFO，nrVBs 必须大于0。
 */
int IMP_FrameSource_ExternInject_CreateChn(int chnNum, IMPFSChnAttr *chnAttr);

/**
 * @fn IMP_FrameSource_ExternInject_DestroyChn(int chnNum)
 *
 * 销毁外部导入视频源通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 销毁通道
 *
 * @attention 如果程序调用过IMP_FrameSource_ExternInject_EnableChn，一定要调用IMP_FrameSource_ExternInject_DisableChn之后，再使用此函数。
 */
int IMP_FrameSource_ExternInject_DestroyChn(int chnNum);

/**
 * @fn int IMP_FrameSource_ExternInject_EnableChn(int chnNum)
 *
 * 使能通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 按通道属性分配外部注入缓冲池以及空闲/占用FIFO，之后后级模块即可消费排入的外部帧。
 *
 * @attention 在使用这个函数之前，必须确保所使能的通道已经创建.
 */
int IMP_FrameSource_ExternInject_EnableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_ExternInject_DisableChn(int chnNum)
 *
 * 关闭通道
 *
 * @param[in] chnNum 通道号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 停止外部注入取流链路，冲刷待处理帧，并销毁 IMP_FrameSource_ExternInject_EnableChn 创建的运行期FIFO与缓冲池。
 *
 * @attention 关闭前，建议先将此前 DequeueBuffer 取出的缓冲区全部回收或完成入队。
 */
int IMP_FrameSource_ExternInject_DisableChn(int chnNum);

/**
 * @fn int IMP_FrameSource_DequeueBuffer(int chnNum, IMPFrameInfo **frame)
 *
 * 获得通道空闲 缓冲区 frame
 *
 * @param[in] chnNum 通道号
 *
 * @param[out] frame 通道空闲缓冲区的帧信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 从外部注入通道取出一个当前空闲的SDK内部缓冲区，调用者可直接往该缓冲区中填充视频数据，随后再排回视频源。
 *
 * @attention 该接口仅适用于外部注入通道，且在direct mode下不可用。成功返回的是
 * SDK内部空闲缓冲区指针，调用方只填充帧数据，不释放该指针，之后必须用
 * IMP_FrameSource_QueueBuffer 归还。
 */
int IMP_FrameSource_DequeueBuffer(int chnNum, IMPFrameInfo **frame);

/**
 * @fn int IMP_FrameSource_QueueBuffer(int chnNum, const IMPFrameInfo *frame)
 *
 * 将外部视频数据的帧信息，添加到FramSource中
 *
 * @param[in] chnNum 通道号
 *
 * @param[in] frame 外部视频帧信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark IMP_FrameSource_DequeueBuffer 先从视频源取出空闲缓冲区，调用者写入实际帧数据后，再通过 IMP_FrameSource_QueueBuffer 送回视频源，供后续IVS/OSD/Encoder继续处理。
 *
 * @attention DequeueBuffer 与 QueueBuffer 必须成对使用，入队的帧也必须是此前由 IMP_FrameSource_DequeueBuffer 返回的缓冲区；frame 不能为NULL。
 */
int IMP_FrameSource_QueueBuffer(int chnNum, const IMPFrameInfo *frame);

/**
 * @brief IMP_FrameSource_SetYuvAlign(int chnNum,IMPFrameAlign *param)
 *
 * 设置YUV帧对齐方式.
 *
 * @param[in] chnNum       通道编号.
 * @param[in] param        对齐配置；enable 为0时继续使用SDK默认对齐行为，
 * enable 非0时按 param.w / param.h 指定的粒度下发对齐要求。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 接口仅缓存该配置，并在后续底层通道工作流程中使用。
 * @remark 使能自定义对齐后，SDK不会再沿用默认的高度补齐路径，返回帧尺寸应以实际
 * 对齐结果为准。
 *
 * @attention param 必须有效。如果希望第一帧就使用自定义对齐，应在使能通道前
 * 完成设置。当前实现会同时检查负数和上界，调用方仍应保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_SetYuvAlign(int chnNum,IMPFrameAlign *param);

/**
 * @brief int IMP_FrameSource_PM_Suspend(int chnNum)
 *
 * 将创建的Framesource通道挂起
 * 并且将缓存等待完成
 *
 * @param[in] chnNum 需要挂起的运行中通道编号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 挂起通道时会停止其运行线程、冲刷待处理数据，并把通道从RUN状态切换到SLEEP状态，但不会销毁静态配置。
 *
 * @attention 应在系统进入休眠前调用，且仅适用于已经成功使能的通道。
 */
int IMP_FrameSource_PM_Suspend(int chnNum);

/**
 * @brief int IMP_FrameSource_PM_Resume(int chnNum)
 *
 * 将挂起的Framesource通道恢复
 *
 * @param[in] chnNum 之前通过 IMP_FrameSource_PM_Suspend 挂起的通道编号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 恢复通道运行线程并重新进入RUN状态；在one-shot/AOV流程下，最后一个恢复的通道还可能触发一次恢复后的首帧tick。
 *
 * @attention 应在系统唤醒后调用，且仅适用于此前已被 IMP_FrameSource_PM_Suspend 挂起的通道。
 */
int IMP_FrameSource_PM_Resume(int chnNum);

/**
 * @brief int IMP_FrameSource_GetDirectMode(int *direct_mode)
 *
 * 获取当前视频源的直通模式配置.
 *
 * @param[out] direct_mode 用于返回当前direct mode值的指针.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 返回当前SDK实例采用的全局视频源直通模式配置。
 *
 * @attention 需在 IMP_System_Init 初始化之后调用；direct_mode 不能为空。
 */
int IMP_FrameSource_GetDirectMode(int *direct_mode);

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

/**
 * @brief int IMP_FrameSource_GetJointByHandler(IMPFSJointAttr *joint_attr)
 *
 * 通过句柄获取视频源拼接信息
 *
 * @param[in,out] joint_attr 拼接属性结构体指针；输入 handler，成功后返回 position[12][12]
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention joint_attr 不能为空，且 joint_attr->handler 必须是 @ref IMP_FrameSource_CreateJoint 成功返回的句柄。
 * @attention 该接口会覆盖整个 *joint_attr 并把未使用的 position 填为 0xff；如调用方还需要原输入内容，应先自行保存。
 * @attention 必须在FrameSource系统已初始化且对应joint尚未销毁时调用。
 */
int IMP_FrameSource_GetJointByHandler(IMPFSJointAttr *joint_attr);

/**
 * @brief int IMP_FrameSource_DestroyJoint(int32_t handler)
 *
 * 销毁视频源拼接
 *
 * @param[in] handler 拼接句柄
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention handler 必须是 @ref IMP_FrameSource_CreateJoint 成功返回的句柄；销毁后句柄失效，不能重复销毁。
 * @attention 销毁前应先停止并销毁依赖该拼接输出的通道/取帧流程，确保没有线程继续使用joint handler。
 * 当前实现会释放joint内部资源并清空相关通道的 joint_handler。
 */
int IMP_FrameSource_DestroyJoint(int32_t handler);

/**
 * 视频源通道LDC使能模式。
 */
typedef enum {
	IMPFS_LDC_DISABLE,		/**< LDC模式失能 */
	IMPFS_LDC_ENABLE,		/**< LDC模式使能 */
	IMPFS_LDC_BUTT,         /**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPFSLDCOpsMode;          /**< LDC模式使能 */

/**
 * 视频源通道LDC LUT分块大小。
 */
typedef enum {
	IMPFS_LUT_BLOCKSIZE_8x8   =  8,  /**< 用于计算LUT表的分块分块大小8*8  */
	IMPFS_LUT_BLOCKSIZE_16x16 = 16,  /**< 用于计算LUT表的分块分块大小16*16*/
	IMPFS_LUT_BLOCKSIZE_32x32 = 32,  /**< 用于计算LUT表的分块分块大小32*32*/
	IMPFS_LUT_BLOCKSIZE_64x64 = 64,  /**< 用于计算LUT表的分块分块大小64*64*/
	IMPFS_LUT_BLOCKSIZE_BUTT,        /**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPFSLDCLutBlockSize;

/**
 * 视频源通道LDC与I2D处理优先级。
 */
typedef enum {
	IMPFS_LDC_Priority = 0, /**< LDC优先处理 */
	IMPFS_I2D_Priority,     /**< I2D优先处理 */
} IMPFSLDCModePriority;     /**< 同一个通道配置LDC和I2D的设置优先级，目前不支持设置，默认LDC优先 */
/** @attention 当前FrameSource实现不使用 priority 做分支，默认按LDC优先路径处理。 */

/**
 * 视频源通道LDC属性。
 */
typedef struct {
	IMPFSLDCOpsMode       enable;    /**< LDC模式使能 */
	IMPFSLDCModePriority  priority;  /**< 目前不支持设置，默认LDC优先 */
	IMPFSLDCLutBlockSize  size;      /**< LUT表中的分块大小，仅使用8/16/32/64这些枚举值 */
	char lut_name[128];              /**< LUT表的绝对路径，应以'\0'结尾；SDK按固定128字节拷贝 */
}IMPFSChnLdcAttr;

/**
 * @brief int IMP_FrameSource_SetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr)
 *
 * 设置通道属性的拓展接口，主要用于设置ldc模块的相关属性
 *
 * @param[in] chnNum   通道号
 * @param[in] ldc_attr ldc属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 该接口记录 ldc_attr 配置；后续创建或使能通道时再使用该配置。
 *
 * @attention ldc_attr 不能为空；建议在 IMP_ISP_LDC_OfflineInit 之后、
 * IMP_FrameSource_EnableChn 之前完成配置。实际使用应采用
 * CreateChn -> SetChnAttr_Expand -> EnableChn 顺序；不要在
 * IMP_FrameSource_CreateChn 之前调用，以免后续通道创建覆盖相关状态。
 * @attention enable 必须小于 IMPFS_LDC_BUTT；size 应使用 8/16/32/64 中的一个
 * LUT分块大小；lut_name 必须以'\0'结尾并指向有效LUT文件。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 * @attention FrameSource侧LDC/畸变校正配置应使用本接口及
 * IMP_FrameSource_UpdateChnLut，在线/离线LDC初始化走 IMP_ISP_LDC_* 公开接口。
 */
int IMP_FrameSource_SetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr);

/**
 * @brief int IMP_FrameSource_GetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr)
 *
 * 获取通道属性的拓展接口，主要用于获取ldc模块的相关属性
 *
 * @param[in] chnNum   通道号
 * @param[out] ldc_attr ldc属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention ldc_attr 不能为空；应在 IMP_FrameSource_SetChnAttr_Expand 之后调用。
 * @attention 调用方必须保证 0 <= chnNum < NR_MAX_FS_CHNS。
 */
int IMP_FrameSource_GetChnAttr_Expand(int chnNum, IMPFSChnLdcAttr *ldc_attr);

/**
 * @brief int IMP_FrameSource_UpdateChnLut(int chnNum, char lut_name[128])
 *
 * 更新使用LDC功能的指定通道的LUT表
 *
 * @param[in] chnNum   通道号
 * @param[in] lut_name lut表的绝对路径
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要确保对应通道的LDC功能已开启，且LDC job已创建；lut_name 应指向有效的LUT文件路径。
 * @attention lut_name 必须指向至少128字节可读缓冲区或以128字节数组传入；当前实现固定拷贝128字节，
 * 并不会检查字符串结尾。调用方还必须保证 chnNum >= 0。
 * @attention 此接口是FrameSource侧LDC LUT更新入口，应与 IMP_FrameSource_SetChnAttr_Expand
 * 及 IMP_ISP_LDC_* 初始化流程配合使用。
 */
int IMP_FrameSource_UpdateChnLut(int chnNum, char lut_name[128]);

/**
 * @brief int IMP_FrameSource_SetSubStreamOnlineMode(int chnNum, IMPFSSubStreamAttr *pSubStreamAttr)
 *
 * 开启SubStreamOnline功能
 *
 * @param[in] chnNum       通道号
 * @param[in] pSubStreamAttr SubStreamOnline属性结构体指针，不能为空；包含使能开关、组宽度和共享缓冲区行数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 分组规则：
 *         - 组1 (chnNum % 3 == 1): 通道 1, 4, 7, 10...
 *         - 组2 (chnNum % 3 == 2): 通道 2, 5, 8, 11...
 *         同组内通道共享内存
 *
 * @attention 该通道所在组内所有通道分辨率必须一致
 * @attention chnNum % 3 == 0 的主码流通道不支持该功能，仅支持子码流通道。
 * @attention pSubStreamAttr->max_width 必须等于该组内的通道宽度。
 * @attention pSubStreamAttr->sub_mem_line 必须16对齐，且大于等于组内最大高度 + 2；参数值越小，内存使用越小，视频流越容易出现异常
 * @attention 此功能支持单摄或多摄下同组通道共享一块内存
 * @attention 在IMP_FrameSource_CreateChn之后,IMP_FrameSource_EnableChn之前调用
 */
int IMP_FrameSource_SetSubStreamOnlineMode(int chnNum, IMPFSSubStreamAttr *pSubStreamAttr);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __IMP_FRAMESOURCE_H__ */
