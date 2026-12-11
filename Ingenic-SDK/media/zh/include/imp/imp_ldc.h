/*
 * IMP ISP头文件。
 *
 * Copyright (C) 2022 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_LDC_H__
#define __IMP_LDC_H__

#include <stdbool.h>
#include "imp_common.h"
#include "imp_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * 离线LDC模块使能控制模式。
 */
typedef enum {
	IMPISP_Offline_DISABLE,		/**< 不使能离线LDC模块,close离线LDC设备 */
	IMPISP_Offline_ENABLE,		/**< 使能离线LDC模块,open离线LDC设备 */
	IMPISP_Offline_BUTT,        /**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPLDCOfflineOpsMode;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineInit(IMPISPLDCOfflineOpsMode mode);
 *
 * LDC离线模式初始化接口
 *
 * @param[in] mode      离线LDC初始化属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 此函数需要在调用 IMP_ISP_LDC_SetMode 接口选择 IMPISP_OFFLINE_MODE 之后；离线LDC路径支持 PRJ007、PRJ008、PRJ009/PRJ010，PRJ009/PRJ010按PRJ008同类能力使用。
 * @attention mode 为 IMPISP_Offline_DISABLE 时，接口要求先以 IMPISP_Offline_ENABLE 成功初始化，且所有已创建Job都已销毁，否则会返回失败或访问无效状态。
 * @attention mode 必须小于 IMPISP_Offline_BUTT；非法枚举值不属于有效输入。
 */
int32_t IMP_ISP_LDC_OfflineInit(IMPISPLDCOfflineOpsMode mode);

/**
 * LDC标定参数，用于按参数生成LUT表。
 */
typedef struct {
	int blocksize;		/**< LUT分块大小，必须大于0 */
	double strength;	/**< 畸变矫正强度，调用方应按标定模型给出有效值 */
	double d0;			/**< 畸变系数 d0，调用方应按标定模型给出有效值 */
	double d1;			/**< 畸变系数 d1，调用方应按标定模型给出有效值 */
	double d2;			/**< 畸变系数 d2，调用方应按标定模型给出有效值 */
	double d3;			/**< 畸变系数 d3，调用方应按标定模型给出有效值 */
	double fx;			/**< 水平方向焦距参数，建议大于0 */
	double fy;			/**< 垂直方向焦距参数，建议大于0 */
	double cx;			/**< 水平方向主点坐标，单位：pixel */
	double cy;			/**< 垂直方向主点坐标，单位：pixel */
} IMPISPLDCCalibrationParam; /**<用于生成LUT表的参数 */

/**
 * LDC LUT来源模式。
 */
typedef enum {
	IMPISP_LDC_PARAM = 0, /**<使用参数生成LUT表模式 */
	IMPISP_LDC_LUT,       /**<直接读取LUT表文件模式 */
	IMPISP_LDC_LUT_ADDR,  /**<直接读取LUT表地址模式，直接是LUT表地址；该表格式为 header + data, header size is 128Bytes */
} IMPISPLDCLutMode;

typedef struct {
	void *addr;			/**< LUT表内存起始地址 */
	uint32_t length;	/**< LUT表内存大小，单位bytes */
} IMPISPLDCLutAddr;

/**
 * 离线LDC Job创建属性。
 */
typedef struct {
	IMPISPLDCFunc                  func;           /**< 离线模式仅支持 I2D 和 LDC 功能；创建Job时可使用 | 组合所需功能，但SubmitTask一次只能选择其中一个功能 */
	uint16_t                       width;          /**< 当前输入图像宽度，必须大于0 */
	uint16_t                       height;         /**< 当前输入图像高度，必须大于0 */
	IMPISPLDCLutBlockSize          size;           /**< LDC LUT 的分块大小，仅在 func 包含 IMPISP_LDC_MODE 时使用 */
	IMPISPLDCLutMode               ldc_lut_mode;   /**< LDC LUT 获取方式：PRJ008/PRJ009/PRJ010支持文件加载、参数生成或地址传入；PRJ007创建LDC Job时依赖 lut_name 文件，IMPISP_LDC_PARAM 路径不可用 */
	union {
		char                       lut_name[128];  /**< LUT表文件路径，必须以'\0'结尾；PRJ008/PRJ009/PRJ010在 IMPISP_LDC_LUT 模式下使用，PRJ007在 LDC Job 中固定使用该文件路径 */
		IMPISPLDCCalibrationParam  param;          /**< 用于生成LUT表的标定参数，仅在 IMPISP_LDC_PARAM 模式下使用 */
		IMPISPLDCLutAddr           lut_addr;       /**< LUT表内存地址参数，仅在 IMPISP_LDC_LUT_ADDR 模式下使用 */
	};
	uint32_t                       job_hander;     /**< 输出参数，CreateJob 成功后返回的不透明Job句柄；Destroy/Update 需原样使用；PRJ008/PRJ009/PRJ010支持离线任务提交 */
} IMPISPLDCJobAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineCreateJob(IMPISPLDCJobAttr *attr)
 *
 * 创建LDC离线模式Job
 *
 * @param[in] attr  离线LDC属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为空；此函数仅在离线模式下有效，且需要先调用 IMP_ISP_LDC_OfflineInit。
 * @attention 当前每次 OfflineInit 最多同时创建12个Job；CreateJob 成功后会回填 attr->job_hander 作为后续操作句柄。
 * @attention PRJ008/PRJ009/PRJ010 若 block_size 小于8，SDK生成LUT大小时按8计算，但仍会把原始 attr->size 保存到Job；PRJ007在 LDC 模式下依赖 lut_name 文件，IMPISP_LDC_PARAM 创建路径不可用。
 * @attention 调用前应确保Job数量未超过上限、路径有效且参数合法；不要在已知参数非法或资源已满时反复调用。
 */
int32_t IMP_ISP_LDC_OfflineCreateJob(IMPISPLDCJobAttr *attr);


typedef struct {
	IMPISPLDCFunc                  func;           /**< 离线模式仅支持I2D和LDC功能，创建Job配置所有需要的功能使用|进行多选 */
	uint16_t                       src_width;          /**<当前输入的宽度 */
	uint16_t                       src_height;         /**<当前输入的高度 */
	uint16_t                       dst_width;          /**<当前输出的宽度（LDC模式下有效） */
	uint16_t                       dst_height;         /**<当前输出的高度（LDC模式下有效）*/
	IMPISPLDCLutBlockSize          size;           /**<lut表中的分块大小 */
	IMPISPLDCLutMode               ldc_lut_mode;   /**<选择直接读取LUT表文件模式或者使用参数生成LUT表模式 */
	union {
		char                       lut_name[128];  /**< lut表的文件路径，绝对路径，直接读取LUT表文件模式下使用*/
		IMPISPLDCCalibrationParam  param;          /**<用于生成LUT表的参数 */
		IMPISPLDCLutAddr			lut_addr;		/*< lut表参数内存地址参数 */
	};
	uint32_t                       job_hander;     /**<输出参数,Job的句柄 */
} IMPISPLDCJobAttrExt;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineCreateJobExt(IMPISPLDCJobAttrExt *attr)
 *
 * 创建全功能LDC离线模式Job
 *
 * @param[in] attr  离线LDC属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 此函数需要在调用IMP_ISP_LDC_OfflineInit接口之后。
 * @attention 此函数T32V不支持。
 */
int32_t IMP_ISP_LDC_OfflineCreateJobExt(IMPISPLDCJobAttrExt *attr);


/**
 * @fn int32_t IMP_ISP_LDC_OfflineDestroyJob(uint32_t job_handler)
 *
 * 销毁LDC离线模式Job
 *
 * @param[in] job_handler  创建Job时输出的句柄.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 此函数需要在调用IMP_ISP_LDC_OfflineCreateJob接口之后调用，job_handler 必须是CreateJob返回的原始句柄；调用前应确保所有task都已经完成。
 * @attention 不要传入伪造、已销毁或跨进程保存的句柄；非法句柄不属于有效输入。
 */
int32_t IMP_ISP_LDC_OfflineDestroyJob(uint32_t job_handler);

/**
 * 离线LDC/I2D任务提交属性。
 */
typedef struct {
	uint32_t job_hander;   /**< 输入参数，由 IMP_ISP_LDC_OfflineCreateJob 返回的Job句柄 */
	uint32_t addr_in;      /**<输入Y地址；接口原样传给离线LDC/I2D驱动，调用方需提供驱动可访问的有效物理地址 */
	uint32_t addr_uv_in;   /**<输入UV地址；接口原样传给离线LDC/I2D驱动，调用方需提供驱动可访问的有效物理地址 */
	uint32_t addr_out;     /**<输出Y地址；接口原样传给离线LDC/I2D驱动，调用方需提供驱动可访问的有效物理地址 */
	uint32_t addr_uv_out;  /**<输出UV地址；接口原样传给离线LDC/I2D驱动，调用方需提供驱动可访问的有效物理地址 */
	uint16_t stride_in;    /**<输入跨度，必须与输入图像地址和Job尺寸匹配 */
	uint16_t stride_out;   /**<输出跨度，必须与输出图像地址和Job尺寸匹配 */
	IMPISPLDCI2dAngle  angle;  /**< 仅在 func 选择 IMPISP_I2D_MODE 时生效；PRJ007按NV12处理，支持0/90/180/270/镜像/翻转，其它值按默认方向处理 */
	IMPISPLDCFunc      func;   /**< task实际执行的功能，必须与创建Job时的 func 配置兼容；一次Submit必须只选择 IMPISP_I2D_MODE 或 IMPISP_LDC_MODE 其中之一 */
} IMPISPLDCTaskAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineSubmitTask(IMPISPLDCTaskAttr *attr)
 *
 * 提交离线模式LDC矫正任务
 *
 * @param[in] attr  离线LDC task属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为空；此函数需要在调用 IMP_ISP_LDC_OfflineCreateJob 接口之后；attr->func 必须是对应 Job 已配置功能中的单个功能位。
 * @attention 接口一次task只会执行 I2D 或 LDC 其中一种功能，不会在同一次提交中串行组合两者；不要传入 IMPISP_I2D_MODE | IMPISP_LDC_MODE。
 * @attention SDK层只在调用期间保存 attr 指针，地址字段会传给驱动；输入/输出缓冲至少必须保持到函数返回，底层驱动是否异步完成以平台驱动为准。
 * @attention PRJ008/PRJ009/PRJ010支持通过本接口提交离线任务；PRJ007按目标平台离线驱动能力使用。
 */
int32_t IMP_ISP_LDC_OfflineSubmitTask(IMPISPLDCTaskAttr *attr);

/**
 * 离线LDC Job的LUT更新属性。
 */
typedef struct {
	uint32_t          job_hander;  /**< 输入参数，由 IMP_ISP_LDC_OfflineCreateJob 返回的Job句柄 */
	IMPISPLDCLutMode  lut_mode;    /**< 新LUT的获取方式：PRJ008/PRJ009/PRJ010支持文件加载、参数生成或地址传入；PRJ007更新路径从 lut_name 文件重新加载 */
	union {
		char                       lut_name[128];  /**< LUT表文件路径，必须以'\0'结尾；PRJ008/PRJ009/PRJ010在 IMPISP_LDC_LUT 模式下使用，PRJ007更新路径固定使用该文件路径 */
		IMPISPLDCCalibrationParam  param;          /**< 用于生成LUT表的标定参数，仅在 IMPISP_LDC_PARAM 模式下使用 */
		IMPISPLDCLutAddr           lut_addr;       /**< LUT表内存地址参数，仅在 IMPISP_LDC_LUT_ADDR 模式下使用，包括128bytes头和LUT数据 */
	};
} IMPISPLDCUpdateLutAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineUpdateLutToJob(IMPISPLDCUpdateLutAttr *attr)
 *
 * 离线LDC基于Job替换lut表
 *
 * @param[in] attr  离线LDC替换lut表属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为空；此函数需要在调用 IMP_ISP_LDC_OfflineCreateJob 接口之后，依赖有效的 job_hander，且仅适用于创建Job时 func 包含 IMPISP_LDC_MODE 的场景。
 * @attention PRJ008/PRJ009/PRJ010支持 IMPISP_LDC_PARAM 和 IMPISP_LDC_LUT；PRJ007忽略 lut_mode，固定从 attr->lut_name 重新加载LUT文件。
 */
int32_t IMP_ISP_LDC_OfflineUpdateLutToJob(IMPISPLDCUpdateLutAttr *attr);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __IMP_LDC_H__ */
