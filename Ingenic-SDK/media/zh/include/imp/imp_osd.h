/*
 * IMP OSD头文件。
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_OSD_H__
#define __IMP_OSD_H__

#include "imp_common.h"
#include "imp_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */
/**
 * @file
 * IMP OSD模块头文件
 */


/**
 * @defgroup IMP_OSD
 * @ingroup imp
 * @brief OSD模块，可在视频流上叠加图片、位图、直线、矩形框
 *
 * @section osd_summary 1 模块介绍
 * OSD的全称是 On-Screen Display。模块的功能就是在每张片源中叠加线条、图片等信息。
 *
 * @section osd_concept 2 相关概念
 * @subsection osd_region 2.1 Region
 * Region即是叠加区域，在API中简称Rgn。每个Region具有一定的图像信息，可以经过OSD模块叠加后，与背景图像合为一张图片。
 * 图片叠加支持Alpha效果；叠加类型见@ref osd_region_type。
 *
 * @subsection osd_region_type 2.1 Region type
 * Region有几种类型，分别为：\n
 * OSD_REG_LINE：直线\n
 * OSD_REG_RECT：矩形框\n
 * OSD_REG_BITMAP：位图\n
 * OSD_REG_COVER：遮挡\n
 * OSD_REG_PIC：图片\n
 * 其中，位图与图片的区别是，位图仅进行像素的单色覆盖，而图片是RGBA图像的Alpha叠加。
 *
 * @section osd_fun 3 模块功能
 * OSD模块支持线条、矩形框、位图叠加、矩形遮挡和图片叠加。
 * 线条、矩形框和位图采用软件实现；矩形遮挡和图片叠加采用硬件实现。
 *
 * @section osd_use 4 模块使用
 * OSD的使用一般有以下几个步骤
 * 1. 创建OSD组
 * 2. 绑定OSD组到系统中
 * 3. 创建OSD区域
 * 4. 注册OSD区域到OSD组中
 * 5. 设置OSD组区域属性和区域属性
 * 6. 设置OSD功能开关
 * @{
 */

/**
 * 出错返回值
 */
#define INVHANDLE		(-1)

enum
{
	IMP_OK_OSD_ALL				= 0x0 ,		/* 运行正常 */
	/* OSD */
	IMP_ERR_OSD_CHNID			= 0x80020001,	/* 通道 ID 超出合法范围 */
	IMP_ERR_OSD_PARAM			= 0x80020002,	/* 参数超出合法范围 */
	IMP_ERR_OSD_EXIST			= 0x80020004,	/* 试图申请或者创建已经存在的设备、通道或者资源 */
	IMP_ERR_OSD_UNEXIST			= 0x80020008,	/* 试图使用或者销毁不存在的设备、通道或者资源 */
	IMP_ERR_OSD_NULL_PTR			= 0x80020010,	/* 函数参数中有空指针 */
	IMP_ERR_OSD_NOT_CONFIG			= 0x80020020,	/* 使用前未配置 */
	IMP_ERR_OSD_NOT_SUPPORT			= 0x80020040,	/* 不支持的参数或者功能 */
	IMP_ERR_OSD_PERM			= 0x80020080,	/* 操作不允许 */
	IMP_ERR_OSD_NOMEM			= 0x80020100,	/* 分配内存失败 */
	IMP_ERR_OSD_NOBUF			= 0x80020200,	/* 分配缓冲区失败 */
	IMP_ERR_OSD_BUF_EMPTY			= 0x80020400,	/* 缓冲区中无数据 */
	IMP_ERR_OSD_BUF_FULL			= 0x80020800,	/* 缓冲区中数据满 */
	IMP_ERR_OSD_BUF_SIZE			= 0x80021000,	/* 缓冲区空间不足 */
	IMP_ERR_OSD_SYS_NOTREADY		= 0x80022000,	/* 系统没有初始化或没有加载相应模块 */
	IMP_ERR_OSD_OVERTIME			= 0x80024000,	/* 等待超时 */
	IMP_ERR_OSD_RESOURCE_REQUEST		= 0x80028000,	/* 资源创建、申请失败 */
};

/**
 * OSD 区域句柄
 */
typedef int IMPRgnHandle;

/**
 * OSD IPU颜色常量。
 */
typedef enum {
	 OSD_IPU_BLACK	 = 0xff000000, /**< 黑色 */
	 OSD_IPU_WHITE	 = 0xffffffff, /**< 白色 */
	 OSD_IPU_RED	 = 0xffff0000, /**< 红色 */
	 OSD_IPU_GREEN	 = 0xff00ff00, /**< 绿色 */
	 OSD_IPU_BLUE	 = 0xff0000ff, /**< 蓝色 */
	 /* 也可直接传入任意 0xAARRGGBB 格式的颜色值 */
}IMPIpuColour;

/**
 * OSD区域类型
 */
typedef enum {
	OSD_REG_INV			= 0,  /**< 未定义的 */
	OSD_REG_HORIZONTAL_LINE		= 1,  /**< 横线 */
	OSD_REG_VERTICAL_LINE		= 2,  /**< 竖线 */
	OSD_REG_RECT			= 3,  /**< 矩形 */
	OSD_REG_FOUR_CORNER_RECT  	= 4,  /**< 四角矩形 */
	OSD_REG_BITMAP			= 5,  /**< 点阵图片 */
	OSD_REG_COVER			= 6,  /**< 矩形遮挡 */
	OSD_REG_PIC			= 7,  /**< 图片，适合用作Logo或时间戳 */
	OSD_REG_PIC_RMEM		= 8,  /**< 图片，适合用作Logo或时间戳，内部使用RMEM池内存 */
	OSD_REG_SLASH			= 9,  /**< 斜线 */
	OSD_REG_ISP_PIC		  	= 10, /**< ISP绘制图片，走ISP专用绘制路径 */
	OSD_REG_ISP_LINE_RECT 		= 11, /**< ISP绘制线或框，走ISP专用绘制路径 */
	OSD_REG_ISP_COVER	  	= 12, /**< ISP绘制矩形遮挡，走ISP专用绘制路径 */
	OSD_REG_MOSAIC	  		= 13, /**< 马赛克，直接修改目标帧内容 */
} IMPOsdRgnType;

/**
 * OSD区域线和矩形数据
 */
typedef struct {
	uint32_t		color;		/**< 颜色，支持IMPOsdColour枚举类型，也可直接传入0xAARRGGBB */
	uint32_t		linewidth;	/**< 线宽 */
	uint32_t		linelength;	/**< 线长 */
	uint32_t		rectlinelength; /**< 半边框的线长*/
} lineRectData;

/**
 * OSD区域遮挡数据
 */
typedef struct {
	uint32_t		color;		/**< 颜色，使用0xAARRGGBB表示，内部按BGRA/NV12覆盖路径处理 */
} coverData;


/**
 * OSD区域图片数据
 */
typedef struct {
	void				*pData;		/**< 图片数据指针，创建或更新时会被内部拷贝，无需长期保持原指针有效 */
} picData;

/**
 * OSD区域属性数据
 */
typedef union {
	void				*bitmapData;	/**< 点阵数据，创建或更新时会被内部拷贝 */
	lineRectData			lineRectData;	/**< 线、矩形数据 */
	coverData			coverData;	/**< 遮挡数据 */
	picData				picData;	/**< 图片数据，创建或更新时会被内部拷贝 */
} IMPOSDRgnAttrData;

/**
 * OSD Font大小数据
*/
typedef struct {
	unsigned int fontWidth;		/**< 单个字形的宽度，单位像素 */
	unsigned int fontHeight;	/**< 单个字形的高度，单位像素 */
} IMPOSDFontSizeAttrData;

/**
   * OSD Font属性数据
 */
typedef struct {
	unsigned int			invertColorSwitch;	/**< 时间戳反色使能开关，仅对位图/图片类区域有意义 */
	unsigned int			luminance;		/**< 亮度参考 默认190*/
	unsigned int			length;			/**< 字体长度，不应超过colType数组容量20 */
	IMPOSDFontSizeAttrData	data;				/**< 时间戳字符尺寸属性数据 */
	unsigned int			istimestamp;		/**< 图片数据是否为时间戳 */
	unsigned int			colType[20];		/**< 主码流时间戳各字符反色标识，最多支持20个字符 */
} IMPOSDFontAttrData;

/**
 * ISP OSD绘制属性集合。
 */
typedef struct {
	IMPISPDrawBlockAttr stDrawAttr;		/**< ISP线条/矩形框绘制属性 */
	IMPISPOSDBlockAttr	stpicAttr;	/**< ISP图片绘制属性 */
	IMPISPMaskBlockAttr stCoverAttr;	/**< ISP遮挡块绘制属性 */
}IMPOSDIspDraw;

/**
 * OSD马赛克属性
 */
typedef struct mosaicPointAttr{
	int x;			/**< 马赛克起始x坐标，需2对齐 */
	int y;			/**< 马赛克起始y坐标，需2对齐 */
	int mosaic_width;	/**< 马赛克区域宽度，需2对齐，且 x + mosaic_width 不得超过帧宽 */
	int mosaic_height;	/**< 马赛克区域高度，需2对齐，且 y + mosaic_height 不得超过帧高 */
	int frame_width;	/**< 目标帧宽度，需2对齐 */
	int frame_height;	/**< 目标帧高度，需2对齐 */
	int mosaic_min_size;	/**< 最小马赛克块尺寸，需2对齐；接口只处理Y平面 */
} IMPOSDMosaicAttr;

/**
 * 2bit属性
 */
typedef struct twoBitAttr{
	uint32_t twobit_mask;		/**< 2bit模板标识位 */
	uint32_t twobit_bit0_fmt;	/**< bit0 对应显示格式，高8bit表示Alpha，其余位表示颜色 */
	uint32_t twobit_bit1_fmt;	/**< bit1 对应显示格式，高8bit表示Alpha，其余位表示颜色 */
} IMPOSD2BitAttr;

/**
 * OSD区域属性
 */
typedef struct {
	IMPOsdRgnType		type;			/**< OSD区域类型 */
	IMPRect				rect;		/**< 矩形数据；p0/p1按包含端点计算，图片/遮挡/马赛克区域需保证最终绘制范围不越界 */
	IMPLine				line;		/**< 直线数据*/
	IMPPixelFormat		fmt;			/**< 像素格式；BITMAP/PIC/PIC_RMEM时用于计算内部缓存大小，NV12/NV21按w*h*3/2处理 */
	IMPOSDRgnAttrData	data;			/**< OSD区域属性数据，位图/图片类为内容型数据而非长期借用外部指针 */
	IMPOSDIspDraw		osdispdraw;		/**< ISP绘制OSD的相关属性*/
	IMPOSDFontAttrData	fontData;		/**< OSD Font属性数据 */
	IMPOSDMosaicAttr	mosaicAttr;		/**< 马赛克数据 */
	IMPOSD2BitAttr		bitAttr;		/**< 2bit数据 */
} IMPOSDRgnAttr;

/**
 * OSD区域生效时间戳
 */
typedef struct {
	uint64_t ts;		/**< 生效时间戳，单位us，需与帧时间戳使用同一时基 */
	uint64_t minus;		/**< 下限，接口未参与生效窗口判断，建议置0 */
	uint64_t plus;		/**< 上限，接口未参与生效窗口判断，建议置0 */
} IMPOSDRgnTimestamp;

/**
 * OSD组区域属性
 */
typedef struct {
	int			show;		/**< 是否显示 */
	IMPPoint		offPos;		/**< 最终叠加起始偏移坐标 */
	float			scalex;		/**< 缩放x参数，传0时内部按1处理 */
	float			scaley;		/**< 缩放y参数，传0时内部按1处理 */
	int			gAlphaEn;	/**< Alpha开关，大于0时优先使用组Alpha */
	int			fgAlhpa;	/**< 前景Alpha，接口主要使用低8bit */
	int			bgAlhpa;	/**< 背景Alpha，接口主要使用低8bit */
	int			layer;		/**< 显示层，决定组内叠加顺序 */
} IMPOSDGrpRgnAttr;

/**
 * osd 区域创建的状态
 */
typedef struct stRgnCreateStat{
	int status;		/**< 区域创建状态：0表示句柄槽位空闲，1表示区域句柄已创建 */
}IMPOSDRgnCreateStat;

/**
 * osd 区域注册的状态
 */
typedef struct stRgnRigsterStat{
	int status;		/**< 该组内区域注册状态：0表示未注册，1表示已注册 */
}IMPOSDRgnRegisterStat;

typedef int (*OSD_Frame_CALLBACK)(int group_index, IMPFrameInfo *frame);

/**
 * @fn int IMP_OSD_SetPoolSize(int size);
 *
 * 设置OSD rmem池大小
 *
 * @param[in] size OSD rmem池大小，必须大于0。
 *
 * @retval	0 成功
 * @retval -1 失败
 *
 * @remarks size必须大于0。
 * @remarks 该值会作为OSD模块初始化内部RMEM分配池时使用的后备池大小，修改后不会重建已经创建好的内存池。
 *
 * @attention 如需使用非默认池大小，必须在OSD模块首次初始化之前完成设置；常见做法是在
 * IMP_System_Init 之前调用。IMP_OSD_CreateGroup 或OSD区域已经创建后再调用不会重建已分配的OSD内存池。
 */
int IMP_OSD_SetPoolSize(int size);

/**
 * @fn int IMP_OSD_SetMosaic(unsigned char *frame_virAddr, IMPOSDMosaicAttr *mosaicAttr);
 *
 * OSD 马赛克
 *
 * @param[in] frame_virAddr 待处理帧的虚拟地址，接口会直接修改该帧内容
 * @param[in] mosaicAttr 马赛克属性，x/y/frame_width/frame_height/mosaic_width/mosaic_height/mosaic_min_size均需2对齐且区域不得越界
 *
 *
 * @retval	0 成功
 * @retval -1 失败
 *
 * @remarks 接口直接修改传入帧缓冲，且仅处理Y平面的马赛克效果。
 *
 * @attention frame_virAddr 和 mosaicAttr 必须有效，马赛克区域不能越过帧
 * 缓冲边界。
 */
int IMP_OSD_SetMosaic(unsigned char *frame_virAddr, IMPOSDMosaicAttr *mosaicAttr);

/**
 * @fn int IMP_OSD_RgnCreate_Query(IMPRgnHandle handle,IMPOSDRgnCreateStat *pstStatus)
 *
 * 查询osd区域创建的状态
 *
 * @param[in] handle 需要查询的区域句柄
 * @param[out] pstStatus 用于返回当前创建状态的结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks pstStatus->status 为0表示该区域槽位空闲，为1表示对应句柄已经创建。
 *
 * @attention 传入的handle必须位于公开OSD句柄范围内，即
 * 0 <= handle < NR_MAX_OSD_REGION。
 */
int IMP_OSD_RgnCreate_Query(IMPRgnHandle handle,IMPOSDRgnCreateStat *pstStatus);

/**
 * @fn int IMP_OSD_RgnRegister_Query(IMPRgnHandle handle,int grpNum,IMPOSDRgnRegisterStat *pstStatus)
 *
 * 查询osd区域注册状态
 *
 * @param[in] handle 需要查询的区域句柄
 * @param[in] grpNum OSD组号,取值范围: [0, @ref NR_MAX_OSD_GROUPS - 1]
 * @param[out] pstStatus 用于返回当前注册状态的结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks pstStatus->status 为0表示该区域当前未注册到该组，为1表示已经注册。
 *
 * @attention handle和grpNum必须是有效的公开OSD索引，满足
 * 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_RgnRegister_Query(IMPRgnHandle handle,int grpNum,IMPOSDRgnRegisterStat *pstStatus);


/**
 * @fn int IMP_OSD_CreateGroup(int grpNum)
 *
 * 创建OSD组
 *
 * @param[in] grpNum OSD组号,取值范围: [0, @ref NR_MAX_OSD_GROUPS - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该接口仅创建OSD组管理节点，本身不会开启渲染；后续仍需把组接入数据链路并显式启动。
 *
 * @attention 注册区域、安装回调或将OSD组绑定进数据链路之前，必须先创建对应的OSD组。
 * @attention 调用方必须保证 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_CreateGroup(int grpNum);

/**
 * @fn int IMP_OSD_DestroyGroup(int grpNum)
 *
 * 销毁OSD组
 *
 * @param[in] grpNum OSD组号,取值范围: [0, @ref NR_MAX_OSD_GROUPS - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的组已经创建。
 *
 * @attention 建议先停止该组、解除系统绑定并注销其下区域，再销毁组对象，这样区域生命周期更清晰。
 * @attention 调用方必须保证 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_DestroyGroup(int grpNum);

/**
 * @fn int IMP_OSD_AttachToGroup(IMPCell *from, IMPCell *to)
 *
 * 将OSD组加入到系统中
 *
 * @param[in] from OSD单元
 * @param[in] to 系统中其他单元
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该接口底层仍走系统attach路径，主要用于兼容旧版本的OSD插入式工作流。
 * @remarks 新版本SDK更推荐使用Bind方式把OSD串接进系统数据流。
 * 具体可以参考@ref bind 的的示例
 *
 * @attention from 应指向OSD单元，to 应指向同一数据链路中已创建好的下游单元。
 */
int IMP_OSD_AttachToGroup(IMPCell *from, IMPCell *to);

/**
 * @fn IMPRgnHandle IMP_OSD_CreateRgn(IMPOSDRgnAttr *prAttr)
 *
 * 创建OSD区域
 *
 * @param[in] prAttr OSD区域属性
 *
 * @retval 大于等于0 成功
 * @retval 小于0 失败
 *
 * @remarks 对于OSD_REG_BITMAP、OSD_REG_PIC和OSD_REG_PIC_RMEM类型，接口会在内部重新申请并拷贝图像数据，后续不再依赖调用者原始缓冲。
 * @remarks 区域句柄来自有限的内部句柄池；创建成功后，只有等 IMP_OSD_DestroyRgn 真正成功回收后，该句柄才会再次变为可用。
 *
 * @attention 调用完成后，调用者可以释放或复用自己的原始数据缓冲，但区域本身仍需在不使用时显式销毁。
 */
IMPRgnHandle IMP_OSD_CreateRgn(IMPOSDRgnAttr *prAttr);

/**
 * @fn void IMP_OSD_DestroyRgn(IMPRgnHandle handle)
 *
 * 销毁OSD区域
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 *
 * @retval 无
 *
 * @remarks 会释放IMP_OSD_CreateRgn或后续属性更新时由OSD内部持有的图像副本。
 *
 * @attention 销毁前应先把该区域从所有OSD组中注销；如果区域仍被某个组引用，接口不会立即回收该句柄。
 * @attention 调用方必须传入 IMP_OSD_CreateRgn 成功返回且尚未销毁的有效句柄。
 */
void IMP_OSD_DestroyRgn(IMPRgnHandle handle);

/**
 * @fn int IMP_OSD_RegisterRgn(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * 注册OSD区域
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] grpNum OSD组号
 * @param[in] pgrAttr OSD组显示属性；允许为NULL，NULL时使用该组中该区域当前保存的默认显示属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建。
 * @remarks 注册后会增加区域内部引用计数；只有从所有引用它的组里注销后，该区域才可被真正销毁。
 *
 * @attention 区域注册成功后，才可以对该组里的该区域做显示控制或设置组级属性；同一handle不能重复注册到同一grpNum。
 * @attention 调用方必须保证 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_RegisterRgn(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_UnRegisterRgn(IMPRgnHandle handle, int grpNum)
 *
 * 注销OSD区域
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] grpNum OSD组号
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建,对应的区域已经注册。
 * @remarks 当最后一个组引用被注销后，IMP_OSD_DestroyRgn 才能回收该区域句柄及其内部缓存。
 *
 * @attention 需要使用与 IMP_OSD_RegisterRgn 时一致的组号和句柄组合。
 * @attention 调用方必须保证 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_UnRegisterRgn(IMPRgnHandle handle, int grpNum);

/**
 * @fn int IMP_OSD_SetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr)
 *
 * 设置区域属性
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] prAttr OSD区域属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的区域已经创建。
 * @remarks 对OSD_REG_BITMAP、OSD_REG_PIC和OSD_REG_PIC_RMEM会根据类型重新分配或替换内部缓存；PIC_RMEM相关跨类型切换受限，很多场景会返回不支持。
 *
 * @attention 对于位图或图片类型，接口会按值拷贝传入数据；如果尺寸或类型发生变化，之前通过 IMP_OSD_GetRgnAttr 读到的内部指针可能随之失效。
 * @attention 调用方必须保证 handle 为有效已创建句柄，prAttr 为有效指针。
 */
int IMP_OSD_SetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr);

/**
 * @fn int IMP_OSD_SetRgnAttrWithTimestamp(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr, IMPOSDRgnTimestamp *prTs)
 *
 * 设置区域属性和生效时间
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] prAttr OSD区域属性
 * @param[in] prTs 生效时间
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的区域已经创建。
 * @remarks 当前仅支持OSD_REG_RECT和OSD_REG_COVER类型，按prTs.ts与帧时间戳比较后切换属性。
 * @remarks prTs.ts单位为us；minus/plus字段未参与生效窗口判断，建议置0。
 * @remarks 当前实现的队列深度为25个属性节点；入队成功后还会立即调用
 * @ref IMP_OSD_SetRgnAttr 让当前属性马上成为基础属性。
 *
 * @attention prAttr 和 prTs 必须有效，区域也必须已经创建。接口会把属性放入内部FIFO，
 * 如果短时间内排队过多时间戳属性，可能因FIFO满而失败。
 * @attention 调用方必须传入有效且已创建的区域句柄。
 */
int IMP_OSD_SetRgnAttrWithTimestamp(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr, IMPOSDRgnTimestamp *prTs);

/**
 * @fn int IMP_OSD_GetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr)
 *
 * 获取区域属性
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[out] prAttr OSD区域属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的区域已经创建。
 * @remarks 对于OSD_REG_BITMAP、OSD_REG_PIC和OSD_REG_PIC_RMEM，返回的数据指针指向的是OSD内部维护的存储，而不是调用者最初传入的缓冲。
 *
 * @attention 不要释放或覆写该接口返回的位图/图片数据指针，应将其视为只读快照，由OSD模块负责管理。
 * @attention 调用方必须保证 handle 为有效已创建句柄，prAttr 为有效输出指针。
 */
int IMP_OSD_GetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr);

/**
 * @fn int IMP_OSD_UpdateRgnAttrData(IMPRgnHandle handle, IMPOSDRgnAttrData *prAttrData)
 *
 * 更新区域数据属性，只针对OSD_REG_BITMAP、OSD_REG_PIC和OSD_REG_PIC_RMEM的区域类型
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] prAttrData OSD区域数据属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的区域已经创建且区域属性已经设置成OSD_REG_BITMAP、OSD_REG_PIC或OSD_REG_PIC_RMEM。
 * @remarks 传入的数据会被复制到OSD内部缓存。
 *
 * @attention 调用者提供的数据缓冲大小必须与该区域当前的格式和几何尺寸匹配。
 * @attention 调用方必须保证 handle 为有效已创建句柄，prAttrData 为有效指针。
 */
int IMP_OSD_UpdateRgnAttrData(IMPRgnHandle handle, IMPOSDRgnAttrData *prAttrData);

/**
 * @fn int IMP_OSD_SetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * 设置OSD组区域属性
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] grpNum OSD组号
 * @param[in] pgrAttr OSD组区域属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建,区域已经创建并注册。
 * @remarks 更新 layer 字段后，接口会立即按layer重新排序该组里的活动区域链表，从而改变叠加前后关系。
 *
 * @attention 该接口用于修改区域注册到某个组之后的组级显示属性。
 * @attention 调用方必须保证 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_SetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_GetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * 获取OSD组区域属性
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] grpNum OSD组号
 * @param[out] pgrAttr OSD组区域属性
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建,区域已经创建并注册。
 * @remarks 返回的是该区域在指定组中的呈现状态，可能与 IMP_OSD_GetRgnAttr 返回的基础区域属性不同。
 *
 * @attention 需要查询某个组内实际生效的层级、显隐、Alpha或偏移时，应使用本接口。
 * @attention 调用方必须保证 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_GetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_ShowRgn(IMPRgnHandle handle, int grpNum, int showFlag)
 *
 * 设置组区域是否显示
 *
 * @param[in] handle 区域句柄，IMP_OSD_CreateRgn的返回值
 * @param[in] grpNum OSD组号
 * @param[in] showFlag OSD组区域显示开关
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建,区域已经创建并注册。
 * @remarks 当showFlag为0时，当前区域挂起的按时间戳切换队列也会被清空。
 *
 * @attention showFlag 为0时隐藏区域，非0时显示区域；区域必须已经注册到指定组。
 * @attention 调用方必须保证 0 <= handle < NR_MAX_OSD_REGION 且 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_ShowRgn(IMPRgnHandle handle, int grpNum, int showFlag);

/**
 * @fn int IMP_OSD_Start(int grpNum)
 *
 * 设置开始OSD组的显示
 *
 * @param[in] grpNum OSD组号
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建。
 * @remarks 接口仅打开该组的工作开关，不会自动创建、销毁或清空区域。
 *
 * @attention 启动前应确保该组已经接入数据链路，并完成所需区域的注册配置。通常顺序为
 * CreateGroup -> CreateRgn -> RegisterRgn -> Bind/Attach -> Start。
 * @attention 调用方必须保证 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_Start(int grpNum);

/**
 * @fn int IMP_OSD_Stop(int grpNum)
 *
 * 设置停止OSD组的显示
 *
 * @param[in] grpNum OSD组号
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求对应的OSD组已经创建。
 * @remarks 接口仅关闭该组的工作开关，不会自动销毁已创建区域。
 *
 * @attention 停止后，若对应区域不再需要，仍需继续显式注销和销毁。通常释放顺序为
 * Stop -> UnBind/Detach -> UnRegisterRgn -> DestroyRgn -> DestroyGroup。
 * @attention 调用方必须保证 0 <= grpNum < NR_MAX_OSD_GROUPS。
 */
int IMP_OSD_Stop(int grpNum);

/**
 * @fn int IMP_OSD_SetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int bosdshow);
 *
 * 设置ISP绘制OSD的属性接口
 *
 * @param[in] sensornum 镜头标号，取值范围[0,4]
 * @param[in] prAttr OSD区域属性
 * @param[in] bosdshow 开关osd标记，该标志为0表示只绘制ISP OSD，为1表示ISP OSD与ipu/dbox/软件OSD可同时绘制
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求，IMP_ISP_EnableTuning已被调用。
 * @remarks 当前接口可用于OSD_REG_ISP_LINE_RECT和OSD_REG_ISP_COVER；虽然参数校验接受OSD_REG_ISP_PIC，但接口会直接返回不支持。
 * @remarks ISP图片OSD请使用IMP_OSD_CreateRgn_ISP创建句柄，并结合IMP_OSD_SetRgnAttr_PicISP等图片ISP OSD接口。
 *
 * @attention prAttr 必须有效，调用前应先使能ISP效果调试。
 */
int IMP_OSD_SetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int bosdshow);

/**
 * @fn int IMP_OSD_GetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int *pbosdshow);
 *
 * 获取ISP绘制OSD的属性接口
 *
 * @param[in] sensornum 镜头标号，取值范围[0,4]
 * @param[out] prAttr OSD区域属性，返回ISP线框/图片/遮挡三类绘制属性
 * @param[out] pbosdshow 获取ISP开关osd的标记
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 调用此API时要求，IMP_ISP_EnableTuning已被调用。
 * @remarks 接口会同时读取并填充ISP draw、pic、mask三类属性，并返回pbosdshow状态。
 *
 * @attention prAttr 和 pbosdshow 必须是有效输出指针，调用前应先使能ISP效果调试。
 */
int IMP_OSD_GetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int *pbosdshow);


/**
 * @fn int IMP_OSD_SetGroupCallback(int grpNum, OSD_Frame_CALLBACK callback)
 *
 * 配置OSD update回调函数，可以用于获取OSD Frame
 *
 * @param[in] grpNum   Group号
 * @param[in] callback CallBack
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 回调收到的是OSD内部维护的IMPFrameInfo副本，其width/height/size可能已按内部对齐要求修正。
 *
 * @attention 需在 IMP_OSD_CreateGroup 之后、IMP_FrameSource_EnableChn 之前调用，且回调返回后不要继续持有或释放其中的frame指针。
 * @attention 回调在OSD数据处理路径中同步执行；不要在回调中长时间阻塞，
 * 也不要调用会等待同一条视频链路继续推进的SDK接口。callback 传NULL可清除已注册回调。
 */
int IMP_OSD_SetGroupCallback(int grpNum, OSD_Frame_CALLBACK callback);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_OSD_H__ */
