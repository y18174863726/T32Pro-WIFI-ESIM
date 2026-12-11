/*
 * IMP ISP头文件。
 *
 * Copyright (C) 2022 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_ISP_H__
#define __IMP_ISP_H__

#include <stdbool.h>
#include "imp_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * ISP模块头文件
 */

/**
 * @defgroup IMP_ISP
 * @ingroup imp
 * @brief 图像信号处理单元。主要包含图像效果设置、模式切换以及Sensor的注册、添加、删除等操作
 *
 * ISP模块与数据流无关，不需要进行绑定，仅作用于效果参数设置及Sensor控制。
 *
 * ISP模块的使能步骤如下：
 * @code
 * int32_t ret = 0;
 * ret = IMP_ISP_Open(); // 步骤1：创建ISP模块
 * if(ret < 0){
 *	   printf("Failed to ISPInit\n");
 *	   return -1;
 * }
 * IMPSensorInfo sensor;
 * memset(&sensor, 0, sizeof(sensor));
 * strncpy(sensor.name, "xxx", sizeof(sensor.name) - 1);
 * sensor.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C; // 或 TX_SENSOR_CONTROL_INTERFACE_SPI
 * strncpy(sensor.i2c.type, "xxx", sizeof(sensor.i2c.type) - 1); // I2C设备名字，必须和Sensor驱动中struct i2c_device_id中的name一致。
 * sensor.i2c.addr = xx; // I2C地址
 * sensor.i2c.i2c_adapter_id = xx; // Sensor所在的I2C控制器ID
 * // 使用SPI时改为：
 * // strncpy(sensor.spi.modalias, "xx", sizeof(sensor.spi.modalias) - 1); // SPI设备名字，必须和Sensor驱动中struct spi_device_id中的name一致。
 * // sensor.spi.bus_num = xx; // SPI总线地址
 * sensor.video_interface = IMPISP_SENSOR_VI_MIPI_CSI0;
 * sensor.mclk = IMPISP_SENSOR_MCLK0;
 * ret = IMP_ISP_AddSensor(IMPVI_MAIN, &sensor); // 步骤2：添加一个Sensor，在此操作之前Sensor驱动已经添加到内核。
 * if (ret < 0) {
 *	   printf("Failed to Register sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_EnableSensor(IMPVI_MAIN, &sensor); // 步骤3：使能Sensor，现在Sensor开始输出图像。
 * if (ret < 0) {
 *	   printf("Failed to EnableSensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_EnableTuning(); // 步骤4：使能ISP Tuning，然后才能调用ISP 效果调试接口。
 * if (ret < 0) {
 *	   printf("Failed to EnableTuning\n");
 *	   return -1;
 * }
 *
 * 调试接口见ISP调试接口文档。 // 步骤5：效果调试。
 *
 * @endcode
 * ISP模块的卸载步骤如下：
 * @code
 * int32_t ret = 0;
 * IMPSensorInfo sensor;
 * memset(&sensor, 0, sizeof(sensor));
 * strncpy(sensor.name, "xxx", sizeof(sensor.name) - 1);
 * ret = IMP_ISP_DisableTuning(); // 步骤1：关闭ISP Tuning
 * if (ret < 0) {
 *	   printf("Failed to disable tuning\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_DisableSensor(IMPVI_MAIN); // 步骤2：关闭Sensor，现在Sensor停止输出图像；在此操作前FrameSource必须全部关闭。
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_DelSensor(IMPVI_MAIN, &sensor); // 步骤3：删除Sensor，在此操作前Sensor必须关闭。
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_Close(); // 步骤4：清理ISP模块，在此操作前所有Sensor都必须被删除。
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 * @endcode
 * 更多使用方法见示例程序。
 * @{
 */

#define GPIO_PA(n) (0 * 32 + (n))
#define GPIO_PB(n) (1 * 32 + (n))
#define GPIO_PC(n) (2 * 32 + (n))
#define GPIO_PD(n) (3 * 32 + (n))

/**
 * ISP模块开关
 */
typedef enum {
	IMPISP_OPS_MODE_DISABLE,	/**< 不使能该模块功能 */
	IMPISP_OPS_MODE_ENABLE,		/**< 使能该模块功能 */
	IMPISP_OPS_MODE_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPOpsMode;

/**
 * ISP功能开关
 */
typedef enum {
	IMPISP_TUNING_OPS_MODE_DISABLE,		/**< 不使能该模块功能 */
	IMPISP_TUNING_OPS_MODE_ENABLE,		/**< 使能该模块功能 */
	IMPISP_TUNING_OPS_MODE_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPTuningOpsMode;

/**
 * ISP功能模式
 */
typedef enum {
	IMPISP_TUNING_OPS_TYPE_AUTO,			/**< 该模块的操作为自动模式 */
	IMPISP_TUNING_OPS_TYPE_MANUAL,			/**< 该模块的操作为手动模式 */
	IMPISP_TUNING_OPS_TYPE_BUTT,			/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPTuningOpsType;

/**
* 摄像头标号
*/
typedef enum {
	IMPVI_MAIN = 0,			   /**< 主摄像头 */
	IMPVI_SEC = 1,			   /**< 次摄像头 */
	IMPVI_THR = 2,			   /**< 第三摄像头 */
	IMPVI_FOUR = 3,			   /**< 第四摄像头 */
	IMPVI_BUTT,			   /**< 用于判断参数有效性的值，必须小于此值 */
} IMPVI_NUM;

/**
 * @fn int32_t IMP_ISP_RawCaptureRequestBuffer(IMPVI_NUM num, uint32_t required_size, IMPFixedBufPool *fixed_pool)
 *
 * 抓取raw数据前的预备操作，从rmem中申请一块内存，供 IMP_FrameSource_CreateChn_Ext 创建raw通道使用。
 *
 * 抓取raw，此函数非必须调用，用户可使用自己的内存。
 *
 * @param[in] num 需要抓取raw数据的Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]
 * @param[in] required_size 固定缓冲区所需大小，单位byte。
 * @param[out] fixed_pool 返回的固定缓冲区描述，需原样传给 IMP_FrameSource_CreateChn_Ext，调用者不要释放，也不要修改
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码（EINVAL、ESNUMOVERFLOW、EOPEN 等）
 *
 * @remark 内部优先使用空闲内存（IDLE）；
 *         只有在空闲内存不足时才复用慎用内存（CAUTION），抓raw结束由 IMP_ISP_RawCaptureFreeBuffer 恢复。
 * @remark 需在Sensor使能、FrameSource已出流之后调用；同一时刻只允许一路抓raw，不支持多路并发。
 *
 * @attention 本函数与 IMP_ISP_RawCaptureFreeBuffer 必须成对使用；中间任一步失败时内部已自动回滚，
 *             失败返回后不需要（再调用也无副作用）调用 IMP_ISP_RawCaptureFreeBuffer。
 * @attention fixed_pool 指向的地址归SDK所有，在 IMP_ISP_RawCaptureFreeBuffer 之前一直有效，期间不得被其他通道/模块占用。
 */
int32_t IMP_ISP_RawCaptureRequestBuffer(IMPVI_NUM num, uint32_t required_size, IMPFixedBufPool *fixed_pool);

/**
 * @fn int32_t IMP_ISP_RawCaptureFreeBuffer(IMPVI_NUM num)
 *
 * 抓取raw数据的结束操作，释放被 IMP_ISP_RawCaptureRequestBuffer 申请的内存。
 *
 * 此函数和IMP_ISP_RawCaptureRequestBuffer 必须成对使用。
 *
 * @param[in] num 需要抓取raw数据的Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 必须在raw通道 DestroyChn/DisableChn 之后再调用，否则固定缓冲区仍被raw通道占用。
 * @attention Begin 失败时内部已自动调用过本函数，调用者不需要额外处理。
 */
int32_t IMP_ISP_RawCaptureFreeBuffer(IMPVI_NUM num);

/**
* 摄像头控制总线类型枚举
*/
typedef enum {
	TX_SENSOR_CONTROL_INTERFACE_I2C = 1,	/**< I2C控制总线 */
	TX_SENSOR_CONTROL_INTERFACE_SPI,	/**< SPI控制总线 */
} IMPSensorControlBusType;

/**
* 摄像头控制总线类型是I2C时，需要配置的参数结构体
*/
typedef struct {
	char type[20];		/**< I2C设备名字，必须与摄像头驱动中struct i2c_device_id中name变量一致 */
	int32_t addr;		/**< I2C地址 */
	int32_t i2c_adapter_id;	/**< I2C控制器 */
} IMPI2CInfo;

/**
* 摄像头控制总线类型是SPI时，需要配置的参数结构体
*/
typedef struct {
	char modalias[32];		/**< SPI设备名字，必须与摄像头驱动中struct spi_device_id中name变量一致 */
	int32_t bus_num;		/**< SPI总线地址 */
} IMPSPIInfo;

/**
* 摄像头输入数据接口枚举
*/
typedef enum {
	IMPISP_SENSOR_VI_MIPI_CSI0 = 0,		/**< MIPI CSI0 接口 */
	IMPISP_SENSOR_VI_MIPI_CSI1 = 1,		/**< MIPI CSI1 接口 */
	IMPISP_SENSOR_VI_DVP = 2,		/**< DVP接口 */
	IMPISP_SENSOR_VI_BUTT = 3,		/**< 用于判断参数有效性的值，必须小于此值 */
} IMPSensorVinType;

/**
* 摄像头输入时钟源选择
*/
typedef enum {
	IMPISP_SENSOR_MCLK0 = 0,	/**< MCLK0时钟源 */
	IMPISP_SENSOR_MCLK1 = 1,	/**< MCLK1时钟源 */
	IMPISP_SENSOR_MCLK2 = 2,	/**< MCLK2时钟源 */
	IMPISP_SENSOR_MCLK_BUTT = 3,	/**< 用于判断参数有效性的值，必须小于此值 */
} IMPSensorMclk;

/**
 * Sensor帧率
 */
typedef struct {
	uint32_t num;  /**< 帧率分子，单位fps；当前实现按16bit打包下发，调用者应保证不超过0xffff */
	uint32_t den;  /**< 帧率分母，必须非0；当前实现按16bit打包下发，调用者应保证不超过0xffff */
} IMPISPSensorFps;

/**
* 摄像头注册信息结构体
*/
typedef struct {
	char name[32];				/**< 摄像头名字，NUL结尾字符串，必须与内核Sensor驱动注册名一致 */
	IMPSensorControlBusType cbus_type;	/**< 摄像头控制总线类型，只支持 TX_SENSOR_CONTROL_INTERFACE_I2C 或 TX_SENSOR_CONTROL_INTERFACE_SPI */
	union {
		IMPI2CInfo i2c;			/**< I2C总线信息 */
		IMPSPIInfo spi;			/**< SPI总线信息 */
	};
	int rst_gpio;				/**< 摄像头reset接口连接的GPIO；未使用时按板级驱动约定填写 */
	int pwdn_gpio;				/**< 摄像头power down接口连接的GPIO；未使用时按板级驱动约定填写 */
	int power_gpio;				/**< 摄像头power 接口链接的GPIO，注意：现在没有启用该参数 */
	int switch_gpio;			/**< 摄像头多摄情况下mipi_switch的GPIO */
	int switch_gpio_state;			/**< 摄像头多摄情况下当前Sensor mipi_switch的GPIO状态，具体高低电平由板级连接决定 */
	unsigned short sensor_id;		/**< 摄像头ID号；IMP_ISP_AddSensor 当前实现会写回为传入的 num */
	IMPSensorVinType video_interface;	/**< 摄像头数据输入接口，必须小于 IMPISP_SENSOR_VI_BUTT */
	IMPSensorMclk mclk;			/**< 摄像头Mclk时钟源，必须小于 IMPISP_SENSOR_MCLK_BUTT */
	int default_boot;			/**< 摄像头默认启动设置，保留给驱动/固件，具体取值依Sensor */
	IMPISPSensorFps fps;			/**< 摄像头初始帧率（预留字段，具体是否生效依驱动/固件实现） */
} IMPSensorInfo;

/**
 * 发送给一个虚拟sensor的数据规格
*/
typedef struct {
	uint32_t index;
	void *vaddr;
	uint32_t paddr;
	uint32_t length;
	uint64_t long_ev;
	uint64_t short_ev;
	uint32_t long_tgain;
	uint32_t short_tgain;
} IMPISPVirtualRawBuffer;

/**
*虚拟 Sensor 的一档曝光或增益范围
*/
typedef struct {
	uint32_t value;			/**< 初始值；integration_time 单位为行数，增益为 x1024 */
	uint32_t min;			/**< ISP 接受的最小值 */
	uint32_t max;			/**< ISP 接受的最大值 */
	uint32_t apply_delay;	/**< 写入新值到生效之间的帧数，最小为 1 */
} IMPISPVirtualSensorItem;

/**
 * 虚拟sensor的raw的解压缩曲线
*/
struct tx_isp_sensor_dag_attr {
	int enable;
	unsigned short curve_break[12]; /* decmp解压缩曲线 */
};

/**
 * 注册虚拟sensor所需的sensor信息
*/
typedef struct {
	uint32_t width;						/**< 有效帧宽（像素），必须与灌入的 RAW 宽度一致 */
	uint32_t height;					/**< 有效帧高（像素），必须与灌入的 RAW 高度一致 */
	IMPPixelFormat mbus_code;			/**< 灌入 RAW 的 Bayer 相位与样本位宽，取 PIX_FMT_BAYER_* 之一 */
	IMPISPVirtualSensorItem fps;		/**< 帧率；value 为 (分子 << 16) | 分母 */
	uint32_t hvflip_mode;				/**< Sensor 侧镜像/翻转，取 IMPISPHVFLIP 值；RAW 已按目标方向排布时用 IMPISP_FLIP_NORMAL_MODE */
	IMPISPVirtualSensorItem integration_time;		/**< 长曝光范围，单位行数 */
	IMPISPVirtualSensorItem integration_time_short;	/**< WDR 短曝光范围，单位行数 */
	IMPISPVirtualSensorItem again;					/**< 模拟增益范围，x1024 */
	IMPISPVirtualSensorItem again_short;			/**< 短帧模拟增益范围，x1024 */
	IMPISPVirtualSensorItem dgain;					/**< 数字增益范围，x1024 */
	IMPISPVirtualSensorItem dgain_short;			/**< 短帧数字增益范围，x1024 */
	uint32_t total_width;				/**< HTS（行数），曝光行数转微秒必需 */
	uint32_t total_height;				/**< VTS（行数），同时是积分时间的上限 */
	uint32_t hcg_base_gain;				/**< HCG 转换比，x1024；输入无 HCG 时填 0 */
	uint32_t hcg_apply_delay;			/**< HCG 转换比写入到生效之间的帧数 */
	uint32_t hcg_short_base_gain;		/**< 短帧 HCG 转换比，x1024；不用时填 0 */
	uint32_t hcg_short_apply_delay;		/**< 短帧 HCG 生效延迟 */
	unsigned int wdr_cache;
	struct tx_isp_sensor_dag_attr dag_attr; /**< 压缩曲线 */
	uint32_t wdr_mode;                      /**< 是否WDR模式 */
	char name[32];						/**< 虚拟sensor名称 */
} IMPISPVirtualSensorAttr;

/**
 * @fn int32_t IMP_ISP_Open(void)
 *
 * 打开ISP模块
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 创建ISP模块，准备向ISP添加Sensor，并开启ISP效果调试功能。
 *
 * @attention 这个函数必须在 IMP_System_Init 和 IMP_ISP_AddSensor 之前调用；典型顺序为 IMP_ISP_Open -> IMP_ISP_AddSensor -> IMP_ISP_EnableSensor -> IMP_System_Init。
 * @attention 重复调用时当前实现直接返回成功；失败通常表示设备节点打开失败、SoC类型不支持或SDK与ISP驱动版本不匹配。
 */
int32_t IMP_ISP_Open(void);

/**
 * @fn int32_t IMP_ISP_Close(void)
 *
 * 关闭ISP模块
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark ISP模块，ISP模块不再工作。
 *
 * @attention 这个函数必须在所有依赖ISP的FrameSource、Encoder、OSD等模块停止并解绑之后调用。
 * @attention 关闭顺序建议为：停止业务通道 -> IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor -> IMP_ISP_DelSensor -> IMP_ISP_Close。
 * @attention 当前实现要求所有Sensor状态不高于OPEN；只调用 IMP_ISP_DisableSensor 不够，必须先调用 IMP_ISP_DelSensor 删除已添加的Sensor。
 */
int32_t IMP_ISP_Close(void);

/**
 * @fn int32_t IMP_ISP_AddSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * 添加一个Sensor，用于向ISP模块提供数据源
 *
 * @param[in] num 需要填充的ISP Sensor 槽位
 * @param[in,out] info 对外公开的Sensor描述信息；
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 将Sensor注册到ISP驱动中，解析其默认ISP bin资源，并为后续开流准备该Sensor对应的ISP工作内存。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；本平台最多支持4路Sensor。
 * @attention info 不能为NULL；name、总线类型、I2C/SPI地址、视频接口、MCLK、GPIO等字段必须与板级连接和内核Sensor驱动匹配。
 * @attention 当前实现会在参数检查之前写 info->sensor_id 并取 gISPdev->bin[num]，因此不能依赖本接口对 info == NULL 或非法 num 做安全失败；调用方必须先保证二者有效。
 * @attention 当前实现会写回 info->sensor_id = num，调用方不要把传入对象当作只读常量。
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_Open 已成功返回。
 * @attention 在使用这个函数之前，必须保证摄像头驱动已经注册进内核.
 * @attention 多摄系统中，如果需要配置输入缓存或拼接模式，必须先调用 IMP_ISP_SetCameraInputMode，再调用本函数逐个添加Sensor。
 * @attention 多摄系统中，建议按IMPVI_NUM 0-1-2-3顺序依次添加完所有Sensor后，再继续后续ISP/FrameSource配置。
 */
int32_t IMP_ISP_AddSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_DelSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * 删除一个Sensor
 *
 * @param[in] num 需要移除的ISP Sensor 槽位
 * @param[in] info 注册该Sensor时使用的公开Sensor描述信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 将Sensor从ISP设备上摘除，并释放 IMP_ISP_AddSensor 阶段为该Sensor准备的相关资源。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；info 不能为NULL，并应与添加该Sensor时使用的描述信息一致。
 * @attention 在使用这个函数之前，必须保证摄像头已经通过 IMP_ISP_DisableSensor 停止工作，且没有FrameSource通道继续依赖它输出图像。
 * @attention 删除Sensor后才能调用 IMP_ISP_Close；否则 IMP_ISP_Close 会因Sensor仍处于INIT或RUN状态返回失败。
 */
int32_t IMP_ISP_DelSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_EnableSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * 使能一个Sensor
 *
 * @param[in] num 需要开始输出图像的Sensor槽位
 * @param[in] info 与该槽位关联的公开Sensor描述信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 选择已注册的Sensor输入，打开Sensor视频流及其子设备链路，并让ISP进入实时采图状态。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；info 不能为NULL，并应与添加该Sensor时使用的描述信息一致。
 * @attention 在使用这个函数之前，必须保证该Sensor已经通过 IMP_ISP_AddSensor 成功添加。
 * @attention 典型顺序为 IMP_ISP_AddSensor -> IMP_ISP_EnableSensor -> FrameSource创建/配置/使能；不要在Sensor未使能时启动依赖实时图像的FrameSource。
 * @attention 重复使能同一Sensor会返回状态错误。
 */
int32_t IMP_ISP_EnableSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_DisableSensor(IMPVI_NUM num)
 *
 * 关闭一个Sensor
 *
 * @param[in] num 需要停止输出的Sensor槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 关闭该Sensor的视频流并拆除对应的ISP子设备链路。完成后，FrameSource将不再从该Sensor获得图像，依赖实时来帧的ISP 调试能力也会停止推进。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在使用这个函数之前，必须保证所有依赖该Sensor的FrameSource都已停止输出图像，同时效果调试也不在使能态.
 * @attention 关闭顺序建议为：停止业务通道 -> IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor。
 * @attention Sensor未处于RUN状态时调用会返回状态错误。
 */
int32_t IMP_ISP_DisableSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_AddVirtualSensor(IMPVI_NUM num, IMPISPVirtualSensorAttr *attr)
 *
 * 添加一个虚拟sensor
 *
 * @param[in] num	需要填充的ISP Sensor 槽位，取值 [IMPVI_MAIN, IMPVI_BUTT-1]。
 * @param[in] attr	该路的 Sensor 属性，不可为 NULL。
 *
 * @retval 0 成功。
 * @retval 非 0 失败，返回错误码。
 *
 * @remark 虚拟 Sensor 没有物理 Sensor，ISP 所需的几何尺寸和曝光/增益上下限无法
 * 从 Sensor 驱动获取，改由应用通过 attr 传入。与 IMP_ISP_AddSensor 不同，本接口
 * 不注册 Sensor 驱动：ISP 输入通路直接用 attr 初始化，ISP 内存和调优 bin 按与真实
 * Sensor 相同的方式建立。
 * @remark 调优 bin 按 /etc/sensor/<attr.name>-PRJ009-<mode>.bin（及 /tmp 下的同名
 * 文件）查找，与真实 Sensor 的约定一致；如需指定路径，请先调用
 * IMP_ISP_SetDefaultBinPath。
 * @remark 本接口返回后，用 IMP_ISP_VirtualSensor_AllocBuf /
 * IMP_ISP_EnableVirtualSensor 启流，最终用 IMP_ISP_DeleteVirtualSensor 清理。
 *
 * @attention 需先调用 IMP_ISP_Open。attr 在调用内完成拷贝。
 * @attention 不支持在运行中改几何尺寸；此时应先停流、删除再重新添加该路。
 * @attention 灌入的 RAW 必须已经是 ISP 期望的 Bayer 相位；该相位不支持按路配置。
 */
int32_t IMP_ISP_AddVirtualSensor(IMPVI_NUM num, IMPISPVirtualSensorAttr *attr);

/**
 * @fn int32_t IMP_ISP_DeleteVirtualSensor(IMPVI_NUM num)
 *
 * 删除一个虚拟Sensor
 *
 * @param[in] num 需要移除的ISP 虚拟Sensor 槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 将Sensor从ISP设备上摘除，并释放 IMP_ISP_AddVirtualSensor 阶段为该Sensor准备的相关资源。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；info 不能为NULL，并应与添加该Sensor时使用的描述信息一致。
 * @attention 在使用这个函数之前，必须保证摄像头已经通过 IMP_ISP_DisableVirtualSensor 停止工作，且没有FrameSource通道继续依赖它输出图像。
 * @attention 删除Sensor后才能调用 IMP_ISP_Close；否则 IMP_ISP_Close 会因Sensor仍处于INIT或RUN状态返回失败。
 */
int32_t IMP_ISP_DeleteVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_EnableVirtualSensor(IMPVI_NUM num)
 *
 * 使能一个虚拟Sensor，允许发送raw图启动
 *
 * @param[in] num 需要开始输出图像的Sensor槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 选择已注册的Sensor输入，打开Sensor视频流及其子设备链路，并让ISP进入实时采图状态。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；info 不能为NULL，并应与添加该Sensor时使用的描述信息一致。
 * @attention 在使用这个函数之前，必须保证该Sensor已经通过 IMP_ISP_AddVirtualSensor 成功添加。
 * @attention 典型顺序为 IMP_ISP_AddVirtualSensor -> IMP_ISP_EnableVirtualSensor -> FrameSource创建/配置/使能；不要在Sensor未使能时启动依赖实时图像的FrameSource。
 * @attention 重复使能同一Sensor会返回状态错误。
 */
int32_t IMP_ISP_EnableVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_DisableVirtualSensor(IMPVI_NUM num)
 *
 * 关闭一个虚拟Sensor
 *
 * @param[in] num 需要停止输出的Sensor槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 关闭该Sensor的视频流并拆除对应的ISP子设备链路。完成后，FrameSource将不再从该Sensor获得图像，依赖实时来帧的ISP 调试能力也会停止推进。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在使用这个函数之前，必须保证所有依赖该Sensor的FrameSource都已停止输出图像，同时效果调试也不在使能态.
 * @attention 关闭顺序建议为：停止业务通道 -> IMP_ISP_DisableTuning -> IMP_ISP_DisableVirtualSensor。
 * @attention Sensor未处于RUN状态时调用会返回状态错误。
 */
int32_t IMP_ISP_DisableVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_AllocBufs(IMPVI_NUM num, uint32_t buf_count, IMPISPVirtualRawBuffer *bufs)
 *
 * 申请一个虚拟Sensor需要的内存池
 *
 * @param[in] num 需要申请raw图内存池的Sensor槽位
 * @param[in] buf_count 内存池的buf数量，最大为5
 * @param[in] bufs 返回的每个buf的地址
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 从rmem中分配内存，请保证rmem内存足够分配buf_count个buf。
 * @remark buf_count不能大于5。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 */
int32_t IMP_ISP_VirtualSensor_AllocBufs(IMPVI_NUM num, uint32_t buf_count, IMPISPVirtualRawBuffer *bufs);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_FreeBufs(IMPVI_NUM num)
 *
 * 释放一个虚拟sensor的内存池
 *
 * @param[in] num 需要释放内存池的Sensor槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 在使用这个函数之前，必须保证该sensor的所有buf都已经回收到应用层。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在调用IMP_ISP_DeleteVirtualSensor之后才调用此接口。
 */
int32_t IMP_ISP_VirtualSensor_FreeBufs(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_SendFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf)
 *
 * 发送一帧数据给虚拟sensor
 *
 * @param[in] num 需要发送数据的Sensor槽位
 * @param[in] buf 需要发送的数据的地址/索引/长度
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 选择已经使能的Sensor输入，发送一帧数据。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在调用IMP_ISP_EnableVirtualSensor和IMP_ISP_VirtualSensor_AllocBufs之后才调用此接口。
 */
int32_t IMP_ISP_VirtualSensor_SendFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_GetFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf)
 *
 * 获取一个空闲可用的buf
 *
 * @param[in] num 需要获取的Sensor槽位
 * @param[out] buf 空闲可用的buf
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 选择已经使能的Sensor输入，获取一个可用的buf。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在调用IMP_ISP_EnableVirtualSensor和IMP_ISP_VirtualSensor_AllocBufs之后才调用此接口。
 */
int32_t IMP_ISP_VirtualSensor_GetFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_FlushFrameBufs(IMPVI_NUM num)
 *
 * 将当前虚拟Sensor正在处理或者没在处理的buf处理完
 *
 * @param[in] num 需要处理底层buf的Sensor槽位
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 选择已经使能的Sensor，处理完底层所有的buf。
 * @remark 处理完成之后，将所有底层的buf刷新到应用层。
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention 在调用IMP_ISP_EnableVirtualSensor和IMP_ISP_VirtualSensor_AllocBufs之后才调用此接口。
 * @attention 此接口是阻塞的。
 */
int32_t IMP_ISP_VirtualSensor_FlushFrameBufs(IMPVI_NUM num);

/**
* 挂载的Sensor数量
*/
typedef enum {
	IMPISP_TOTAL_ONE = 1,				/**< 总共挂载一个Sensor */
	IMPISP_TOTAL_TWO,				/**< 总共挂载两个Sensor */
	IMPISP_TOTAL_THR,				/**< 总共挂载三个Sensor */
	IMPISP_TOTAL_FOU,				/**< 总共挂载四个Sensor */
	IMPISP_TOTAL_BUTT,				/**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPSensorNum;

/**
* 多摄缓存模式
*/
typedef enum {
	IMPISP_INPUT_DIRECT_MODE,			/**< 不缓存 */
	IMPISP_INPUT_CACHED_MODE,			/**< 缓存 */
	IMPISP_INPUT_BUTT,				/**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPMultiInputMode;

/**
 * 多摄缓存配置
 */
typedef struct {
	IMPISPMultiInputMode mode;			/**< 缓存模式 */
	uint32_t cache_line;				/**< 缓存行数(每行大小为多摄中最大的宽度) */
} IMPISPMultiInput;

/**
* 多摄拼接模式
*/
typedef enum {
	IMPISP_NOT_JOINT = 0,		/**< 多摄不使能拼接模式 */
	IMPISP_DOUBLE_ABOVE_UNDER,	/**< 双摄仅垂直方向拼接 */
	IMPISP_DOUBLE_LEFT_RIGHT,	/**< 双摄仅水平方向拼接 */
	IMPISP_MAIN_JOINT_BUTT,		/**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPMultiSplitJointMode;

/**
* 多摄拼接结构体
*/
typedef struct {
	IMPISPMultiSplitJointMode joint_mode;	/**< 拼接模式 */
	uint8_t joint_position[12];	/**< 拼接画面对应通道 */
} IMPISPMultiSplitJoint;

/**
* 多摄系统参数结构体
*/
typedef struct	{
	IMPISPSensorNum sensor_num;		/**< 总共挂载Sensor数量 */
	IMPISPMultiInput input;			/**< 多摄缓存配置 */
	IMPISPMultiSplitJoint joint[6];		/**< 多摄拼接模式 */
} IMPISPCameraInputMode;

/**
 * @fn int32_t IMP_ISP_SetCameraInputMode(IMPISPCameraInputMode *mode)
 *
 * 设置多摄系统的参数
 *
 * @param[in] mode 需要配置的多摄系统参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 设置多摄系统的参数，当前实现会把成功设置的配置保存到ISP内部状态。
 *
 * @attention mode 不能为NULL；mode->sensor_num 必须小于 IMPISP_TOTAL_BUTT，mode->input.mode 必须小于 IMPISP_INPUT_BUTT。
 * @attention joint 数组内容必须由调用方按驱动多摄拼接配置填写；joint_mode 应小于 IMPISP_MAIN_JOINT_BUTT，joint_position 的含义和有效范围取决于驱动多摄拼接配置。
 * @attention 此函数必须在添加Sensor之前调用，即先调用此函数，然后调用IMP_ISP_AddSensor逐个添加Sensor。
 * @attention cache_line 的有效值受驱动和多摄分辨率约束，单位为缓存行，每行大小按多摄中最大宽度计算；不使用缓存时选择 IMPISP_INPUT_DIRECT_MODE。
 */
int32_t IMP_ISP_SetCameraInputMode(IMPISPCameraInputMode *mode);

/**
 * @fn int32_t IMP_ISP_GetCameraInputMode(IMPISPCameraInputMode *mode)
 *
 * 获取多摄系统的参数
 *
 * @param[out] mode 需要获取的多摄系统参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 获取多摄系统的参数。
 *
 * @attention mode 不能为NULL。
 * @attention 当前实现仅将 mode 指向的结构体清零后返回成功，并不会返回此前 IMP_ISP_SetCameraInputMode 设置的运行态配置；不要把此接口作为当前多摄配置查询依据。
 */
int32_t IMP_ISP_GetCameraInputMode(IMPISPCameraInputMode *mode);

/**
 * @fn int32_t IMP_ISP_EnableTuning(void)
 *
 * 使能ISP效果调试功能
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_Open 已成功返回，且需要调试的Sensor已经通过 IMP_ISP_EnableSensor 成功启动。
 * @attention 重复调用时当前实现直接返回成功。
 * @attention 大多数 IMP_ISP_Tuning_* 接口和ISP侧OSD调试接口依赖本函数打开的Tuning设备；调用这些接口前必须先使能Tuning。
 */
int32_t IMP_ISP_EnableTuning(void);

/**
 * @fn int32_t IMP_ISP_DisableTuning(void)
 *
 * 不使能ISP效果调试功能
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 关闭Sensor或关闭ISP模块前，应先调用本函数关闭ISP效果调试。
 * @attention 当前实现会释放Tuning设备上下文；未打开ISP或Tuning未使能时调用基本直接返回成功。
 */
int32_t IMP_ISP_DisableTuning(void);

/**
 * 效果bin文件模式
 */
typedef enum {
	IMPISP_BIN_MODE_DAY,	/**< 日间bin模式 */
	IMPISP_BIN_MODE_NIGHT,	/**< 夜间bin模式 */
	IMPISP_BIN_MODE_DAY_WDR,	/**< 日间WDR bin模式 */
	IMPISP_BIN_MODE_NIGHT_WDR,	/**< 夜间WDR bin模式 */
	IMPISP_BIN_MODE_BUTT,	/**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPBinMode;

/**
 * WDR初始化模式。
 */
typedef enum{
	TISP_WDR_DISABLE = 0,	/**< 关闭WDR */
	TISP_WDR_FS_MODE,	/**< FS WDR初始化模式 */
	TISP_WDR_DOL_MODE,	/**< DOL WDR初始化模式 */
	TISP_WDR_NATIVE_MODE,	/**< Native WDR初始化模式 */
} IMPISPWdrInitMode;

/**
 * WDR运行模式。
 */
typedef enum {
	IMPISP_TYPE_RUN_LINEAR = 0,	/**< 线性运行模式 */
	IMPISP_TYPE_RUN_WDR,		/**< WDR运行模式 */
} IMPISPWdrRunMode;

/**
 * 日夜模式。
 */
typedef enum{
	IMPISP_DN_DAY = 0,		/**< 日间模式 */
	IMPISP_DN_NIGHT,		/**< 夜间模式 */
} IMPISPDnMode;

/**
 * WDR开启配置。
 */
typedef struct {
	IMPISPWdrRunMode rmode;		/**< WDR运行模式 */
	IMPISPWdrInitMode imode;	/**< WDR初始化模式 */
} IMPISPWdrOpenAttr;

/**
 * WDR控制下发参数。
 */
typedef struct {
	IMPISPWdrInitMode imode;	/**< WDR初始化模式 */
	uint8_t vinum;			/**< Sensor槽位编号 */
} IMPISPWdrOpen;

/**
 * bin文件切换下发属性。
 */
typedef struct IMPISPSwitchBinAttr {
	uint32_t paddr;			/**< bin数据物理地址 */
	uint32_t size;			/**< bin数据大小，单位：byte */
	IMPISPWdrRunMode wdr_mode;	/**< 目标WDR运行模式 */
	IMPISPDnMode dn_mode;		/**< 目标日夜模式 */
	uint8_t updateCsccr;		/**< 是否同步更新CSCCR参数，0不更新，非0更新 */
	uint8_t vinum;			/**< Sensor槽位编号 */
} IMPISPSwitchBinAttr;

/**
 * bin文件加载模式。
 */
typedef enum {
	TISP_BIN_MODE_DEFAULT = 0,	/**< 默认bin加载模式 */
	TISP_BIN_MODE_SELPATH,	/**< 按路径选择bin文件 */
	TISP_BIN_MODE_ADDR,	/**< 按地址加载bin数据 */
} tisp_bin_mode;

/**
 * bin文件缓存和加载属性。
 */
typedef struct {
	tisp_bin_mode binMode;		/**< bin加载模式 */
	uint32_t vaddr[6];		/**< bin缓存虚拟地址数组 */
	uint32_t paddr[6];		/**< bin缓存物理地址数组 */
	uint32_t binSize[6];		/**< bin数据大小数组，单位：byte */
	uint8_t binNum;			/**< 有效bin数量 */
	uint8_t binId;			/**< 当前bin编号 */
	uint8_t binStatic[6];		/**< bin静态标志数组 */
	uint8_t binPath[6][128];	/**< bin文件路径数组 */
} tisp_bin_attr_t;

/**
 * ISP bin文件运行信息。
 */
typedef struct IMPISPBinInfo {
	tisp_bin_attr_t binAttr;	/**< bin文件缓存和加载属性 */
	IMPISPWdrRunMode wdr_mode;	/**< 当前WDR运行模式 */
	IMPISPDnMode dn_mode;		/**< 当前日夜模式 */
	uint8_t zeratulOpen;		/**< 低功耗bin流程使能标志 */
	uint8_t optMode;		/**< 操作模式标志 */
	uint8_t vinum;			/**< Sensor槽位编号 */
	char version[8];		/**< bin版本信息 */
	char soc[8];			/**< SoC标识字符串 */
} IMPISPBinInfo;

/**
 * 默认bin文件路径
 */
typedef struct {
	IMPISPBinMode mode;			/**< 切换bin模式选择，调用 IMP_ISP_SetDefaultBinPath/GetDefaultBinPath 时必须小于 IMPISP_BIN_MODE_BUTT */
	char bname[128];		/**< bin文件的绝对路径 */
} IMPISPDefaultBinAttr;

/**
 * bin模式选择联合体。
 */
typedef union{
	int mode_i;	/**< 按整型值访问bin模式 */
	IMPISPBinMode mode;	/**< 按枚举值访问bin模式 */
	/**
	 * bin模式位域。
	 */
	struct{
		unsigned int dn:1;	/**< 日夜模式位 */
		unsigned int wdr:1;	/**< WDR模式位 */
		unsigned int reserved:30;	/**< 保留位 */
	};
}IMPISPBinModeSel;

/**
 * @fn int32_t IMP_ISP_SetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr)
 *
 * 设置ISP bin文件默认路径
 *
 * @param[in] num	需要添加Sensor的标号
 * @param[in] attr  默认bin路径属性；mode 必须小于 IMPISP_BIN_MODE_BUTT，bname 必须为有效bin文件绝对路径
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 设置启动时的图像效果bin文件绝对路径。
 *
 * @code
 * int ret = 0;
 * IMPISPDefaultBinAttr attr;
 *
 * attr.mode = IMPISP_BIN_MODE_DAY;
 * strncpy(attr.bname, "/etc/sensor/xxx-PRJ007.bin", sizeof(attr.bname) - 1);
 * attr.bname[sizeof(attr.bname) - 1] = '\0';
 *
 * ret = IMP_ISP_SetDefaultBinPath(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_SetDefaultBinPath error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 调用方必须保证 attr->mode < IMPISP_BIN_MODE_BUTT。
 * @attention 这个函数必须在添加Sensor之前被调用；Sensor已添加后调用会返回状态错误。
 * @attention 当前实现会检查 attr->bname 指向的bin文件是否可用，文件不存在或与 attr->mode 不匹配会返回失败。
 */
int32_t IMP_ISP_SetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr)
 *
 * 获取ISP bin文件默认路径
 *
 * @param[in] num	 需要添加Sensor的标号
 * @param[in,out] attr  默认bin路径属性；调用前填写 mode，成功后从 bname 读取路径
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 获取启动时的图像效果bin文件绝对路径。
 *
 * @code
 * int ret = 0;
 * IMPISPDefaultBinAttr attr;
 *
 * attr.mode = IMPISP_BIN_MODE_DAY;
 * ret = IMP_ISP_GetDefaultBinPath(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_GetDefaultBinPath error !\n");
 *	return -1;
 * }
 * printf("default bin path:%s\n", attr.bname);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 调用前必须设置 attr->mode；函数只回填 attr->bname，不会改写 mode。
 * @attention 调用方必须保证 attr->mode < IMPISP_BIN_MODE_BUTT；当前实现直接把 attr->mode 传给驱动查询。
 */
int32_t IMP_ISP_GetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr);

/**
 * @fn int32_t IMP_ISP_SetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable)
 *
 * ISP模块是否bypass输出
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] enable	是否bypass输出模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOpsMode enable;
 *
 * enable = IMPISP_OPS_MODE_ENABLE;
 * ret = IMP_ISP_SetISPBypass(IMPVI_MAIN, &enable);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_SetISPBypass error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；enable 不能为NULL，取值必须为 IMPISP_OPS_MODE_DISABLE 或 IMPISP_OPS_MODE_ENABLE。
 * @attention 必须在 IMP_ISP_Open 成功返回之后调用；不能在 IMP_ISP_Open 之前调用。
 * @attention 如果此Sensor需要bypass输出，需要在 IMP_ISP_AddSensor 之前调用此接口。
 * @attention ISP bypass配置以本接口为准，调用顺序应满足上述Open/AddSensor约束。
 */
int32_t IMP_ISP_SetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable);

/**
 * @fn int32_t IMP_ISP_GetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable)
 *
 * ISP模块是否bypass输出
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] enable	 是否bypass输出模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOpsMode enable;
 *
 * ret = IMP_ISP_GetISPBypass(IMPVI_MAIN, &enable);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_GetISPBypass error !\n");
 *	return -1;
 * }
 * printf("isp bypass:%d\n", enable);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；enable 不能为NULL。
 * @attention 当前实现要求 IMP_ISP_EnableTuning 已经调用且Tuning处于RUN状态。
 */
int32_t IMP_ISP_GetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable);

/**
 * @fn int32_t IMP_ISP_WDR_OPEN(IMPVI_NUM num, IMPISPWdrOpenAttr *attr)
 *
 * 开启 ISP WDR Mode.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	ISP WDR 属性
 *
 * @retval 0 成功.
 * @retval 非0失败，返回错误码.
 *
 * @code
 * int ret = 0;
 * IMPISPWdrOpenAttr attr;
 *
 * attr.imode = TISP_WDR_DOL_MODE;
 * attr.rmode = IMPISP_TYPE_RUN_WDR;
 * ret = IMP_ISP_WDR_OPEN(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_WDR_OPEN error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 当前实现会在打开状态检查之前访问 ispdev->soc，因此必须先调用 IMP_ISP_Open 且成功返回。
 * @attention attr->rmode 必须为 IMPISP_TYPE_RUN_LINEAR 或 IMPISP_TYPE_RUN_WDR；attr->imode 必须为 TISP_WDR_DISABLE 或 TISP_WDR_DOL_MODE。
 * @attention PRJ008平台不支持此接口；PRJ007、PRJ009/PRJ010需结合Sensor/bin和驱动能力使用。
 * @attention attr->imode 不支持 TISP_WDR_FS_MODE 和 TISP_WDR_NATIVE_MODE。
 * @attention 此函数第一次调用必须在添加Sensor之前，即先调用此函数，然后调用IMP_ISP_AddSensor逐个添加Sensor。
 */
int32_t IMP_ISP_WDR_OPEN(IMPVI_NUM num, IMPISPWdrOpenAttr *attr);

/**
 * @fn int32_t IMP_ISP_WDR_ENABLE(IMPVI_NUM num, IMPISPTuningOpsMode *mode)
 *
 * 开关ISP WDR.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] mode	ISP WDR 模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPTuningOpsMode mode;
 *
 * mode = IMPISP_TUNING_OPS_MODE_ENABLE;
 * ret = IMP_ISP_WDR_ENABLE(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_WDR_ENABLE error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 此函数第一次调用必须在添加Sensor之前，即先调用此函数，然后调用IMP_ISP_AddSensor逐个添加Sensor。
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；mode 不能为NULL，取值必须小于 IMPISP_TUNING_OPS_MODE_BUTT。
 * @attention 当前实现会在参数检查之前访问 ispdev->soc 和 ispdev->bin[num]，因此必须先调用 IMP_ISP_Open 且保证 num 有效。
 * @attention PRJ008平台不支持此接口；PRJ007、PRJ009/PRJ010需结合Sensor/bin和驱动能力使用。
 * @attention Sensor未添加时只记录目标bin模式，Sensor已添加后会尝试立即更新bin。
 */
int32_t IMP_ISP_WDR_ENABLE(IMPVI_NUM num, IMPISPTuningOpsMode *mode);

/**
 * @fn int32_t IMP_ISP_WDR_ENABLE_GET(IMPVI_NUM num, IMPISPTuningOpsMode *mode)
 *
 * 获取ISP WDR 模式.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] mode ISP WDR 模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPTuningOpsMode mode;
 *
 * ret = IMP_ISP_WDR_ENABLE_GET(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_WDR_ENABLE_GET error !\n");
 *	return -1;
 * }
 * printf("wdr enable:%d\n", mode);
 * @endcode
 *
 * @attention mode 不能为NULL，且仅在接口成功返回后其输出值可信。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；mode 不能为NULL。
 * @attention 该接口按默认bin信息读取WDR模式，不会主动切换Sensor或bin；如需改变WDR状态，应使用 @ref IMP_ISP_WDR_ENABLE。
 * @attention PRJ008不支持此接口；不要在PRJ008平台把返回值视为有效WDR状态。
 * @attention PRJ007、PRJ009/PRJ010平台需结合默认bin信息和驱动能力解释返回状态。
 */
int32_t IMP_ISP_WDR_ENABLE_GET(IMPVI_NUM num, IMPISPTuningOpsMode *mode);

/**
 * Sensor寄存器
 */
typedef struct {
		uint32_t addr;	 /**< 寄存器地址 */
		uint32_t value;  /**< 寄存器值 */
} IMPISPSensorRegister;

/**
 * @fn int32_t IMP_ISP_SetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg)
 *
 * 设置Sensor一个寄存器的值
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] reg	寄存器属性；addr 为寄存器地址，value 为待写入值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 可以直接设置一个Sensor寄存器的值。
 *
 * @code
 * int ret = 0;
 * IMPISPSensorRegister reg;
 *
 * reg.addr = 0x00;
 * reg.value = 0x00;
 * ret = IMP_ISP_SetSensorRegister(IMPVI_MAIN, &reg);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_SetSensorRegister error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；reg 不能为NULL。
 * @attention 在使用这个函数之前，必须保证摄像头已经被使能.
 * @attention 当前实现只支持I2C控制总线的Sensor；SPI Sensor会返回不支持。
 */
int32_t IMP_ISP_SetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg);

/**
 * @fn int32_t IMP_ISP_GetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg)
 *
 * 获取Sensor一个寄存器的值
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in,out] reg	寄存器属性；调用前填写 addr，成功后从 value 读取寄存器值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 可以直接获取一个Sensor寄存器的值。
 *
 * @code
 * int ret = 0;
 * IMPISPSensorRegister reg;
 *
 * reg.addr = 0x00;
 * ret = IMP_ISP_GetSensorRegister(IMPVI_MAIN, &reg);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_GetSensorRegister error !\n");
 *	return -1;
 * }
 * printf("addr:0x%x, value:0x%x\n", reg.addr, reg.value);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；reg 不能为NULL。
 * @attention 在使用这个函数之前，必须保证摄像头已经被使能.
 * @attention 当前实现只支持I2C控制总线的Sensor；SPI Sensor会返回不支持。
 */
int32_t IMP_ISP_GetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg);

/**
 * Sensor属性参数
 */
typedef struct {
	uint32_t hts;		/**< Sensor水平总时序，单位由Sensor驱动返回 */
	uint32_t vts;		/**< Sensor垂直总时序，单位由Sensor驱动返回 */
	uint32_t fps;		/**< Sensor帧率，高16位为分子，低16位为分母 */
	uint32_t width;		/**< Sensor输出宽度，单位pixel */
	uint32_t height;	/**< Sensor输出高度，单位pixel */
} IMPISPSENSORAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_GetSensorAttr(IMPVI_NUM num, IMPISPSENSORAttr *attr)
 *
 * 获取Sensor属性.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr Sensor属性参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSENSORAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetSensorAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSensorAttr error !\n");
 *	return -1;
 * }
 * printf("hts:%d, vts:%d, fps:%d/%d, width:%d, height:%d\n",
 * attr.hts, attr.vts, attr.fps >> 16, attr.fps & 0xffff, attr.width, attr.height);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableSensor 和 IMP_ISP_EnableTuning 必须已经调用成功。
 */
int32_t IMP_ISP_Tuning_GetSensorAttr(IMPVI_NUM num, IMPISPSENSORAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
 *
 * 设置摄像头输出帧率
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] fps	帧率属性；num/den 均按16bit下发，den 必须非0
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSensorFps fps;
 *
 * fps.num = 15;
 * fps.den = 1;
 * ret = IMP_ISP_Tuning_SetSensorFPS(IMPVI_MAIN, &fps);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；fps 不能为NULL，fps->den 不能为0。
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_EnableSensor 和 IMP_ISP_EnableTuning 已被调用。
 * @attention 目前 T33/T32Pro 支持多 sensor 配置帧率；T32 多 Sensor 设置帧率不推荐使用。
 * @attention 设置成功后当前实现会同步更新FrameSource内部帧率缓存，并通知已注册的AE算法 IMPISP_AE_NOTIFY_FPS_CHANGE；不要求先Get再Set。
 */
int32_t IMP_ISP_Tuning_SetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
 *
 * 获取摄像头输出帧率
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] fps	帧率属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSensorFps fps;
 *
 * ret = IMP_ISP_Tuning_GetSensorFPS(IMPVI_MAIN, &fps);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSensorFPS error !\n");
 *	return -1;
 * }
 * printf("fps:%f\n", (float)fps.num/fps.den);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；fps 不能为NULL。
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_EnableSensor 和 IMP_ISP_EnableTuning 已被调用。
 * @attention 在使能帧通道开始传输数据之前必须先调用此函数获取摄像头默认帧率。
 */
int32_t IMP_ISP_Tuning_GetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps);

/**
 * @fn int32_t IMP_ISP_Tuning_SetVideoDrop(void (*cb)(void))
 *
 * 设置视频丢失功能。当出现Sensor与主板的连接线路出现问题时，设置的回调函数会被执行。
 *
 * @param[in] cb 回调函数。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 该接口只负责注册或清除回调；视频丢失检测是否可用取决于目标SDK和板级支持，不要把该回调作为唯一断线处理机制。
 * @attention 回调指针可以为NULL，用于清除已注册回调；回调可能在SDK内部检测线程上下文执行，回调内不应执行长时间阻塞操作。
 */
int32_t IMP_ISP_Tuning_SetVideoDrop(void (*cb)(void));

/**
 * ONEBYONE 模式枚举
 */
typedef enum {
	IMPISP_ONEBYONE_MODE_MASTER = 0,	/**< 主摄模式 */
	IMPISP_ONEBYONE_MODE_SLAVE,		/**< 从摄模式 */
	IMPISP_ONEBYONE_MODE_BUTT,		/**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPOneByOneMode;

/**
 * @fn int32_t IMP_ISP_PM_SetOneByOneCallback(void (*cb)(IMPVI_NUM num, IMPISPOneByOneMode mode, void *data))
 *
 * 设置ONEBYONE模式回调函数；当IMP_ISP_PM_SetMode调用时，设置的回调函数会被执行。
 *
 * @param[in] cb 回调函数指针。
 *               num - 摄像头编号，预留参数无实际作用
 *               mode - 主模式或从模式
 *               data - 用户数据，预留参数无实际作用
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 当前实现只保存函数指针；cb 可为NULL用于清除回调。
 * @attention 回调由 IMP_ISP_PM_SetMode 同步调用，运行在调用 IMP_ISP_PM_SetMode 的线程上下文；不要在回调中递归调用会再次触发该回调的PM切换接口。
 */
int32_t IMP_ISP_PM_SetOneByOneCallback(void (*cb)(IMPVI_NUM num, IMPISPOneByOneMode mode, void *data));

/**
 * ISP Wait Frame irq 参数。
 */

typedef enum {
	IMPISP_IRQ_FD = 0,	/**< 帧结束 */
	IMPISP_IRQ_FS = 1,	/**< 帧开始 */
} IMPISPIrqType;

/**
 * ISP Wait Frame 参数。
 */
typedef struct {
	uint32_t timeout;		/**< 输入：超时时间，单位ms，具体0值语义由驱动 IMAGE_TUNING_CID_ISP_WAIT_FRAME_ATTR 实现决定 */
	uint64_t cnt;			/**< 输出：Frame统计；调用前设置无效 */
	IMPISPIrqType irqtype;		/**< 输出：Frame中断类型；调用前设置无效，成功后通常为 IMPISP_IRQ_FD 或 IMPISP_IRQ_FS */
} IMPISPWaitFrameAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_WaitFrameDone(IMPVI_NUM num, IMPISPWaitFrameAttr *attr)
 *
 * 等待帧结束
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in,out] attr 等待帧结束属性；调用前设置 timeout，成功后读取 cnt 和 irqtype
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWaitFrameAttr attr;
 *
 * attr.timeout = 100;
 * ret = IMP_ISP_Tuning_WaitFrameDone(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_WaitFrameDone error !\n");
 *	return -1;
 * }
 * printf("this total number of frames: %llu, irq type:%s\n",
 * (unsigned long long)attr.cnt, attr.irqtype ? "帧开始" : "帧完成");
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableSensor 和 IMP_ISP_EnableTuning 必须已经调用成功。
 * @attention 这是阻塞等待接口，最长等待时间由 attr->timeout 交给驱动处理；超时或驱动错误均以非0返回码体现，当前头文件不能区分具体错误码。
 */
int32_t IMP_ISP_Tuning_WaitFrameDone(IMPVI_NUM num, IMPISPWaitFrameAttr *attr);

/**
 * ISP抗闪频功能模式结构体。
 */
typedef enum {
	IMPISP_ANTIFLICKER_DISABLE_MODE,		/**< 不使能ISP抗闪频功能 */
	IMPISP_ANTIFLICKER_NORMAL_MODE,			/**< 使能ISP抗闪频功能的正常模式，即曝光最小值为第一个步进，不能达到Sensor的最小值 */
	IMPISP_ANTIFLICKER_AUTO_MODE,			/**< 使能ISP抗闪频功能的自动模式，最小曝光可以达到Sensor曝光的最小值 */
	IMPISP_ANTIFLICKER_BUTT,			/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPAntiflickerMode;

/**
 * ISP抗闪频功能频率结构体。
 */
typedef enum {
	IMPISP_ANTIFLICKER_FREQ_50HZ = 50,		/**< 50Hz抗频闪 */
	IMPISP_ANTIFLICKER_FREQ_60HZ = 60,		/**< 60Hz抗频闪 */
	IMPISP_ANTIFLICKER_FREQ_BUTT,			/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPAntiflickerFreq;

/**
 * ISP抗闪频属性参数结构体。
 */
typedef struct {
	IMPISPAntiflickerMode mode;			/**< ISP抗闪频功能模式选择，必须小于 IMPISP_ANTIFLICKER_BUTT */
	IMPISPAntiflickerFreq freq;			/**< 设置抗闪的工频；当前实现作为8bit值下发，启用抗闪时通常使用50或60 */
} IMPISPAntiflickerAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
 *
 * 设置ISP抗闪频属性
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] pattr 设置参数值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAntiflickerAttr attr;
 *
 * attr.mode = IMPISP_ANTIFLICKER_NORMAL_MODE;
 * attr.freq = IMPISP_ANTIFLICKER_FREQ_50HZ;
 * ret = IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAntiFlickerAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；pattr 不能为NULL。
 * @attention 在使用这个函数之前，必须保证ISP效果Tuning功能已使能。
 * @attention pattr->mode 必须小于 IMPISP_ANTIFLICKER_BUTT；mode 非DISABLE时，freq 作为8bit值下发，建议只使用 IMPISP_ANTIFLICKER_FREQ_50HZ 或 IMPISP_ANTIFLICKER_FREQ_60HZ。
 * @attention 该接口会立即下发到Tuning驱动，建议在AE运行稳定后配置；频繁切换抗闪频可能导致曝光步进变化和短时亮度波动。
 */
int32_t IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
 *
 * 获得ISP抗闪频属性
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] pattr 获取参数值指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAntiflickerAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAntiFlickerAttr error !\n");
 *	return -1;
 * }
 * printf("antiflicker mode:%d, antiflicker freq:%d\n", attr.mode, attr.freq);
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；pattr 不能为NULL。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 * @attention 输出值来自Tuning驱动当前状态；调用方无需预初始化 *pattr，但只有成功返回后字段才可信。
 */
int32_t IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr);

/**
 * HV Flip 模式
 */
typedef enum {
	IMPISP_FLIP_NORMAL_MODE = 0,	/**< 正常模式 */
	IMPISP_FLIP_H_MODE,		/**< 镜像模式 */
	IMPISP_FLIP_V_MODE,		/**< 翻转模式 */
	IMPISP_FLIP_HV_MODE,		/**< 镜像翻转模式 */
	IMPISP_FLIP_MODE_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPHVFLIP;

/**
 * HV Flip属性
 */
typedef struct {
	IMPISPHVFLIP sensor_mode;	/**< Sensor对应的翻转模式，必须小于 IMPISP_FLIP_MODE_BUTT */
	IMPISPHVFLIP isp_mode[3];	/**< ISP每个通道对应的flip模式，数组元素必须小于 IMPISP_FLIP_MODE_BUTT */
} IMPISPHVFLIPAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr)
 *
 * 设置HV Flip的模式.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	flip属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPHVFLIPAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetHVFLIP(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetHVFLIP error !\n");
 *	return -1;
 * }
 * attr.sensor_mode = IMPISP_FLIP_H_MODE;
 * attr.isp_mode[0] = IMPISP_FLIP_V_MODE;
 * ret = IMP_ISP_Tuning_SetHVFLIP(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetHVFLIP error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @remark 使用IVDC直通模块时，通道0没有ISP Vflip功能，需要使用Sensor的Vflip功能.
 * @remark Sensor HVFlip功能与ISP HVFlip为前后级关系，禁止Sensor和ISP同时镜像或同时翻转
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 当前实现会校验 sensor_mode 和 isp_mode[0..2] 均在 [IMPISP_FLIP_NORMAL_MODE, IMPISP_FLIP_MODE_BUTT)；不要求先Get再Set，但建议先Get再修改，避免覆盖其他通道已有flip配置。
 */
int32_t IMP_ISP_Tuning_SetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr)
 *
 * 获取HV Flip的模式.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	flip属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPHVFLIPAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetHVFLIP(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetHVFLIP error !\n");
 *	return -1;
 * }
 * printf("hvflip mode:...\n", ...);
 * @endcode
 *
 * @remark 使用IVDC直通模块时，通道0没有ISP Vflip功能，需要使用Sensor的Vflip功能.
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr);

/**
 * ISP 工作模式配置，正常模式或夜视模式。
 */
typedef enum {
	IMPISP_RUNNING_MODE_DAY = 0,		/**< 正常模式 */
	IMPISP_RUNNING_MODE_NIGHT = 1,		/**< 夜视模式 */
	IMPISP_RUNNING_MODE_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPRunningMode;

/**
 * @fn int32_t IMP_ISP_Tuning_SetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *mode)
 *
 * 设置ISP工作模式，正常模式或夜视模式；默认为正常模式。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] mode	运行模式参数，必须小于 IMPISP_RUNNING_MODE_BUTT
 *
 * @remark ISP工作模式，如果选用定制模式需要添加特殊的bin文件，此模式可用于星光夜视的专门调节
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPRunningMode mode;
 *
 * if( it is during a night now){
 *		mode = IMPISP_RUNNING_MODE_NIGHT
 * }else{
 *	mode = IMPISP_RUNNING_MODE_DAY;
 * }
 * ret = IMP_ISP_Tuning_SetISPRunningMode(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetISPRunningMode error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；mode 不能为NULL。
 * @attention 当前实现会在参数检查之前访问 ispdev->bin[num]，因此必须先调用 IMP_ISP_Open 且保证 num 有效。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 当前实现通过切换bin更新日夜模式；设置成功后会触发LDC online bin更新。可直接Set，不要求先Get。
 */
int32_t IMP_ISP_Tuning_SetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *mode);

/**
 * @fn int32_t IMP_ISP_Tuning_GetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *pmode)
 *
 * 获取ISP工作模式。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] pmode 操作参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPRunningMode mode;
 *
 * mode = IMPISP_RUNNING_MODE_DAY;
 * ret = IMP_ISP_Tuning_GetISPRunningMode(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetISPRunningMode error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]；pmode 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 当前实现通过默认bin信息读取日夜模式，返回的是ISP/bin当前运行模式，不等同于外部光敏器件状态。
 * @attention pmode 只有在接口成功返回后可信；若Tuning未处于RUN状态会失败。
 */
int32_t IMP_ISP_Tuning_GetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *pmode);

/**
 * @fn int32_t IMP_ISP_Tuning_SetBrightness(IMPVI_NUM num, unsigned char *bright)
 *
 * 设置ISP 综合效果图片亮度
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] bright	图片亮度参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加亮度，小于128降低亮度。
 *
 * @code
 * int ret = 0;
 * unsigned char bright = 128;
 *
 * ret = IMP_ISP_Tuning_SetBrightness(IMPVI_MAIN, &bright);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetBrightness error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention bright 不能为NULL；取值范围为 [0, 255]，默认值128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_SetBrightness(IMPVI_NUM num, unsigned char *bright);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBrightness(IMPVI_NUM num, unsigned char *pbright)
 *
 * 获取ISP 综合效果图片亮度
 *
 * @param[in] num		  对应的Sensor槽位编号
 * @param[out] pbright	  图片亮度参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加亮度，小于128降低亮度。
 *
 * @code
 * int ret = 0;
 * unsigned char bright;
 *
 * ret = IMP_ISP_Tuning_GetBrightness(IMPVI_MAIN, &bright);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetBrightness error !\n");
 *	return -1;
 * }
 * printf("brightness:%d\n", bright);
 * @endcode
 *
 * @attention pbright 不能为NULL；当前实现返回SDK内部缓存值，默认初始化为128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_GetBrightness(IMPVI_NUM num, unsigned char *pbright);

/**
 * @fn int32_t IMP_ISP_Tuning_SetContrast(IMPVI_NUM num, unsigned char *contrast)
 *
 * 设置ISP 综合效果图片对比度
 *
 * @param[in] num 对应的Sensor槽位编号
 * @param[in] contrast 图片对比度参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加对比度，小于128降低对比度。
 *
 * @code
 * int ret = 0;
 * unsigned char contrast = 128;
 *
 * ret = IMP_ISP_Tuning_SetContrast(IMPVI_MAIN, &contrast);
 * if(ret){
 *	IMP_LOG_ERR(TAG, " error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention contrast 不能为NULL；取值范围为 [0, 255]，默认值128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_SetContrast(IMPVI_NUM num, unsigned char *contrast);

/**
 * @fn int32_t IMP_ISP_Tuning_GetContrast(IMPVI_NUM num, unsigned char *contrast)
 *
 * 获取ISP 综合效果图片对比度
 *
 * @param[in] num		 对应的Sensor槽位编号
 * @param[out] contrast 图片对比度参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加对比度，小于128降低对比度。
 *
 * @code
 * int ret = 0;
 * unsigned char contrast;
 *
 * ret = IMP_ISP_Tuning_GetContrast(IMPVI_MAIN, &contrast);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetContrast error !\n");
 *	return -1;
 * }
 * printf("contrast:%d\n", contrast);
 * @endcode
 *
 * @attention contrast 不能为NULL；当前实现返回SDK内部缓存值，默认初始化为128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_GetContrast(IMPVI_NUM num, unsigned char *contrast);

 /**
  * @fn int32_t IMP_ISP_Tuning_SetSharpness(IMPVI_NUM num, unsigned char *sharpness)
  *
  * 设置ISP 综合效果图片锐度
  *
  * @param[in] num		对应的Sensor槽位编号
  * @param[in] sharpness		图片锐度参数值
  *
  * @retval 0 成功
  * @retval 非0 失败，返回错误码
  *
  * @remark 默认值为128，大于128增加锐度，小于128降低锐度。
  *
  * @code
  * int ret = 0;
  * unsigned char sharpness = 128;
  *
  * ret = IMP_ISP_Tuning_SetSharpness(IMPVI_MAIN, &sharpness);
  * if(ret){
  *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSharpness error !\n");
  *	return -1;
  * }
  * @endcode
  *
  * @attention sharpness 不能为NULL；取值范围为 [0, 255]，默认值128。
  * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
  */
int32_t IMP_ISP_Tuning_SetSharpness(IMPVI_NUM num, unsigned char *sharpness);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSharpness(IMPVI_NUM num, unsigned char *sharpness)
 *
 * 获取ISP 综合效果图片锐度
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] sharpness 图片锐度参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加锐度，小于128降低锐度。
 *
 * @code
 * int ret = 0;
 * unsigned char sharpness;
 *
 * ret = IMP_ISP_Tuning_GetSharpness(IMPVI_MAIN, &sharpness);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSharpness error !\n");
 *	return -1;
 * }
 * printf("sharpness:%d\n", sharpness);
 * @endcode
 *
 * @attention sharpness 不能为NULL；当前实现返回SDK内部缓存值，默认初始化为128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_GetSharpness(IMPVI_NUM num, unsigned char *sharpness);

/**
 * @fn int32_t IMP_ISP_Tuning_SetSaturation(IMPVI_NUM num, unsigned char *saturation)
 *
 * 设置ISP 综合效果图片饱和度
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] saturation	图片饱和度参数值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加饱和度，小于128降低饱和度。
 *
 * @code
 * int ret = 0;
 * unsigned char saturation = 128;
 *
 * ret = IMP_ISP_Tuning_SetSaturation(IMPVI_MAIN, &saturation);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSaturation error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention saturation 不能为NULL；取值范围为 [0, 255]，默认值128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_SetSaturation(IMPVI_NUM num, unsigned char *saturation);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSaturation(IMPVI_NUM num, unsigned char *saturation)
 *
 * 获取ISP 综合效果图片饱和度
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] saturation	图片饱和度参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128增加饱和度，小于128降低饱和度。
 *
 * @code
 * int ret = 0;
 * unsigned char saturation;
 *
 * ret = IMP_ISP_Tuning_GetSaturation(IMPVI_MAIN, &saturation);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSaturation error !\n");
 *	return -1;
 * }
 * printf("saturation:%d\n", saturation);
 * @endcode
 *
 * @attention saturation 不能为NULL；当前实现返回SDK内部缓存值，默认初始化为128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_GetSaturation(IMPVI_NUM num, unsigned char *saturation);

/**
 * @fn int32_t IMP_ISP_Tuning_SetBcshHue(IMPVI_NUM num, unsigned char *hue)
 *
 * 设置图像的色调值
 *
 * @param[in] num 对应的Sensor槽位编号
 * @param[in] hue 图像的色调参考值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128正向调节色调，小于128反向调节色调，调节范围0~255。
 *
 * @code
 * int ret = 0;
 * unsigned char hue = 128;
 *
 * ret = IMP_ISP_Tuning_SetBcshHue(IMPVI_MAIN, &hue);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetBcshHue error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention hue 不能为NULL；取值范围为 [0, 255]，默认值128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_SetBcshHue(IMPVI_NUM num, unsigned char *hue);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBcshHue(IMPVI_NUM num, unsigned char *hue)
 *
 * 获取图像的色调值。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] hue	图像的色调参数指针。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 默认值为128，大于128代表正向调节色调，小于128代表反向调节色调，范围0~255。
 *
 * @code
 * int ret = 0;
 * unsigned char hue;
 *
 * ret = IMP_ISP_Tuning_GetBcshHue(IMPVI_MAIN, &hue);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetBcshHue error !\n");
 *	return -1;
 * }
 * printf("bcsh hue:%d\n", hue);
 * @endcode
 *
 * @attention hue 不能为NULL；当前实现返回SDK内部缓存值，默认初始化为128。
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能。
 */
int32_t IMP_ISP_Tuning_GetBcshHue(IMPVI_NUM num, unsigned char *hue);

/**
 * BCSH RGB offset属性，对应Tiziano coefft_wb接口。
 */
typedef struct {
	unsigned short offset_r;	/**< R通道offset */
	unsigned short offset_g;	/**< G通道offset */
	unsigned short offset_b;	/**< B通道offset */
} IMPISPBCSHRGBOffsetAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset)
 *
 * 设置BCSH RGB offset参数。
 *
 * @param[in] num		对应sensor的标号
 * @param[in] offset	BCSH RGB offset参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能.
 */
int32_t IMP_ISP_Tuning_SetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset)
 *
 * 获取BCSH RGB offset参数。
 *
 * @param[in] num		对应sensor的标号
 * @param[out] offset	BCSH RGB offset参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，必须保证ISP效果调试功能已使能.
 */
int32_t IMP_ISP_Tuning_GetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset);

/**
 * ISP各个模块旁路开关
 */
typedef union {
	uint32_t key;	/**< 各个模块bypass开关 */
	struct {
		unsigned int bitBypassDPC	: 1;	/**< [0] DPC模块bypass开关 */
		unsigned int bitBypassGIB	: 1;	/**< [1] GIB模块bypass开关 */
		unsigned int bitBypassLSC	: 1;	/**< [2] LSC模块bypass开关 */
		unsigned int bitBypassAWBG	: 1;	/**< [3] AWBG模块bypass开关 */
		unsigned int bitBypassTMO	: 1;	/**< [4] TMO模块bypass开关 */
		unsigned int bitBypassDMSC	: 1;	/**< [5] DMSC模块bypass开关 */
		unsigned int bitBypassCCM	: 1;	/**< [6] CCM模块bypass开关 */
		unsigned int bitBypassGAMMA 	: 1;	/**< [7] GAMMA模块bypass开关 */
		unsigned int bitBypassDEFOG 	: 1;	/**< [8] DEFOG模块bypass开关 */
		unsigned int bitBypassCSC	: 1;	/**< [9] CSC模块bypass开关 */
		unsigned int bitBypassLCE	: 1;	/**< [10] LCE模块bypass开关 */
		unsigned int bitBypassMDNS	: 1;	/**< [11] MDNS模块bypass开关 */
		unsigned int bitBypassYDNS	: 1;	/**< [12] YDNS模块bypass开关 */
		unsigned int bitBypassBCSH	: 1;	/**< [13] BCSH模块bypass开关 */
		unsigned int bitBypassCLM	: 1;	/**< [14] CLM模块bypass开关 */
		unsigned int bitBypassYSP	: 1;	/**< [15] YSP模块bypass开关 */
		unsigned int bitBypassSDNS	: 1;	/**< [16] SDNS模块bypass开关 */
		unsigned int bitBypassCDNS	: 1;	/**< [17] CDNS模块bypass开关 */
		unsigned int bitBypassCSCCR 	: 1;	/**< [18] CSCCR模块bypass开关 */
		unsigned int bitBypassRDNS	: 1;	/**< [19] RDNS模块bypass开关 */
		unsigned int bitBypassDECMP 	: 1;	/**< [20] DECMP模块bypass开关 */
		unsigned int bitRsv0 		: 1;	/**< [21] 保留位 */
		unsigned int bitBypassWDR	: 1;	/**< [22] WDR模块bypass开关 */
		unsigned int bitRsv1 		: 9;	/**< [23~31] 保留位 */
	};
} IMPISPModuleCtl;

/**
 * @fn int32_t IMP_ISP_Tuning_SetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule)
 *
 * 设置ISP各个模块bypass功能
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] ispmodule		ISP各个模块bypass功能.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPModuleCtl ctl;
 *
 * ret = IMP_ISP_Tuning_GetModuleControl(IMPVI_MAIN, &ctl);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModuleControl error !\n");
 *	return -1;
 * }
 *
 * ctl.bitBypassGIB = 1;
 * //...
 *
 * ret = IMP_ISP_Tuning_SetModuleControl(IMPVI_MAIN, &ctl);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetModuleControl error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention ispmodule 不能为NULL。建议先 IMP_ISP_Tuning_GetModuleControl 获取当前值，
 * 再修改需要的具名bit字段后Set，避免覆盖其他模块状态。
 * @attention 跨平台代码不要依赖 key 的固定二进制布局；模块位是否有效以目标平台驱动能力为准。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule);

/**
 * @fn int32_t IMP_ISP_Tuning_GetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule)
 *
 * 获取ISP各个模块bypass功能.
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] ispmodule	ISP各个模块bypass功能
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPModuleCtl ctl;
 *
 * ret = IMP_ISP_Tuning_GetModuleControl(IMPVI_MAIN, &ctl);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModuleControl error !\n");
 *	return -1;
 * }
 * printf("module conctrol:0x%x\n", ctl.key);
 * @endcode
 *
 * @attention ispmodule 不能为NULL。返回值可作为后续Set的模板；跨平台代码不要依赖
 * key 的固定二进制布局，也不要把保留位作为业务状态判断依据。
 * @attention 只按需要关注的具名bit字段读取或修改模块状态，字段是否有效以目标平台驱动能力为准。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule);

/**
 * ISP 模块强度配置数组的下标
 */
typedef enum {
	IMP_ISP_MODULE_SINTER = 0, /**< 2D降噪下标 */
	IMP_ISP_MODULE_TEMPER,	   /**< 3D降噪下标 */
	IMP_ISP_MODULE_DRC,	   /**< 数字宽动态下标 */
	IMP_ISP_MODULE_DPC,	   /**< 动态去坏点下标 (ps：默认强度128，强度越小，坏点越明显；强度越大，去坏点能力越好)*/
	IMP_ISP_MODULE_DEFOG,	   /**< 去雾模块的强度下标 */
	IMP_ISP_MODULE_BUTT,	   /**< 用于判断参数有效性的值，必须小于此值 */
} IMPISPModuleRatioArrayList;

/**
 * ISP 模块强度配置单元
 */
typedef struct {
	IMPISPTuningOpsMode en;		/**< 模块强度配置功能使能，必须小于 IMPISP_TUNING_OPS_MODE_BUTT */
	uint8_t ratio;			/**< 模块强度配置功能强度，128为默认强度，大于128增加强度，小于128降低强度 */
} IMPISPRatioUnit;

/**
 * ISP 模块强度配置
 */
typedef struct {
	IMPISPRatioUnit ratio_attr[16];  /**< 各个模块强度配置功能属性；公开枚举只定义到 IMP_ISP_MODULE_BUTT - 1，其余数组项为驱动预留 */
} IMPISPModuleRatioAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio)
 *
 * 设置各个模块的强度。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] ratio 各个模块的强度配置功能属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPModuleRatioAttr ratio;
 *
 * ret = IMP_ISP_Tuning_GetModule_Ratio(IMPVI_MAIN, &ratio);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModule_Ratio error !\n");
 *	return -1;
 * }
 *
 * ratio.ratio_attr[IMP_ISP_MODULE_SINTER].en = IMPISP_TUNING_OPS_MODE_ENABLE;
 * ratio.ratio_attr[IMP_ISP_MODULE_SINTER].ratio = 128;
 * //...
 *
 * ret = IMP_ISP_Tuning_SetModule_Ratio(IMPVI_MAIN, &ratio);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetModule_Ratio error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention ratio 不能为NULL。当前实现不逐项校验 ratio_attr[]，调用方应保证要使用的索引小于 IMP_ISP_MODULE_BUTT，en 小于 IMPISP_TUNING_OPS_MODE_BUTT。
 * @attention 建议先 IMP_ISP_Tuning_GetModule_Ratio 获取当前值，再修改需要的模块后Set，避免覆盖其他模块强度。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio);

/**
 * @fn int32_t IMP_ISP_Tuning_GetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio)
 *
 * 获取各个模块的强度。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] ratio		各个模块的强度配置功能属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPModuleRatioAttr ratio;
 *
 * ret = IMP_ISP_Tuning_GetModule_Ratio(IMPVI_MAIN, &ratio);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModule_Ratio error !\n");
 *	return -1;
 * }
 * printf("sinter en:%d, sinter ratio:%d\n", ratio.ratio_attr[IMP_ISP_MODULE_SINTER].en,
 * ratio.ratio_attr[IMP_ISP_MODULE_SINTER].ratio);
 * @endcode
 *
 * @attention ratio 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio);

/**
 * ISP CSC转换矩阵标准与模式结构体
 */
typedef enum {
        IMP_ISP_CG_BT601_FULL,		/**< BT601 full range */
        IMP_ISP_CG_BT601_LIMITED,	/**< BT601 非full range */
        IMP_ISP_CG_BT709_FULL,		/**< BT709 full range */
        IMP_ISP_CG_BT709_LIMITED,	/**< BT709 非full range */
        IMP_ISP_CG_BT2020_FULL,         /**< BT2020 full range */
        IMP_ISP_CG_BT2020_LIMITED,      /**< BT2020 非full range */
        IMP_ISP_CG_USER,		/**< 用户自定义模式，只有该模式下 Matrix 和 MatrixIn 参数会被当前实现下发 */
        IMP_ISP_CG_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPCSCColorGamut;

/**
 * ISP CSC转换矩阵结构体
 */
typedef struct {
        float CscCoef[9];			/**< 3x3矩阵；当前实现按定点系数转换，下发时乘65536，读取时除65535 */
        unsigned char CscOffset[2];		/**< [0] Y偏移值 [1] UV偏移值 */
        unsigned char CscClip[4];		/**< 分别为Y最小值、Y最大值、UV最小值、UV最大值 */
} IMPISPCscMatrix;

/**
 * ISP CSC属性结构体
 */
typedef struct {
        IMPISPCSCColorGamut ColorGamut;		/**< RGB转YUV的标准矩阵，必须小于 IMP_ISP_CG_BUTT */
        IMPISPCscMatrix Matrix;			/**< 客户自定义的RGB2YUV转换矩阵 */
        IMPISPCscMatrix MatrixIn;           /**< 客户自定义的YUV2RGB转换矩阵 */
} IMPISPCSCAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc)
 *
 * 设置CSC属性.
 *
 * @param[in] num 对应的Sensor槽位编号
 * @param[in] csc CSC属性参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPCSCAttr csc;
 *
 * memset(&csc, 0, sizeof(csc));
 * csc.ColorGamut = mode;
 *
 * if (csc.ColorGamut == IMP_ISP_CG_USER) {
 *		float CscCoef[] = {...};
 *		unsigned char CscOffset[] = {...};
 *		unsigned char CscClip[] = {...};
 *
 *		memcpy(csc.Matrix.CscCoef, CscCoef, sizeof(CscCoef));
 *		memcpy(csc.Matrix.CscOffset, CscOffset, sizeof(CscOffset));
 *		memcpy(csc.Matrix.CscClip, CscClip, sizeof(CscClip));
 *		memcpy(csc.MatrixIn.CscCoef, CscCoef, sizeof(CscCoef));
 *		memcpy(csc.MatrixIn.CscOffset, CscOffset, sizeof(CscOffset));
 *		memcpy(csc.MatrixIn.CscClip, CscClip, sizeof(CscClip));
 * }
 * ret = IMP_ISP_Tuning_SetISPCSCAttr(IMPVI_MAIN, &csc);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetISPCSCAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention csc 不能为NULL，csc->ColorGamut 必须小于 IMP_ISP_CG_BUTT。
 * @attention ColorGamut != IMP_ISP_CG_USER 时当前实现只下发标准矩阵选择，Matrix 和 MatrixIn 内容不会被使用。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc);

/**
 * @fn int32_t IMP_ISP_Tuning_GetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc)
 *
 * 获取CSC属性.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] csc	CSC属性参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPCSCAttr csc;
 *
 * memset(&csc, 0, sizeof(csc));
 *
 * ret = IMP_ISP_Tuning_GetISPCSCAttr(IMPVI_MAIN, &csc);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetISPCSCAttr error !\n");
 *	return -1;
 * }
 * printf("csc color gamut:%d\n", csc.ColorGamut);
 * if (csc.ColorGamut == IMP_ISP_CG_USER) {
 *		printf("CscCoef:%f ..., CscOffset:%d ..., CscClip:%d ...\n", ...);
 * }
 * @endcode
 *
 * @attention csc 不能为NULL。当前实现中，如果返回的 ColorGamut 不是 IMP_ISP_CG_USER，会先清零整个结构体再写回 ColorGamut，矩阵字段不表示有效矩阵。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc);

/**
 * ISP 颜色矩阵属性
 */
typedef struct {
	IMPISPTuningOpsMode ManualEn;		/**< 手动CCM使能；当前实现作为8bit值下发，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISPTuningOpsMode SatEn;		/**< 手动模式下饱和度使能；当前实现作为8bit值下发，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	float ColorMatrix[9];			/**< 颜色矩阵；当前实现按1/1024定点格式下发 */
} IMPISPCCMAttr;
/**
 * @fn int32_t IMP_ISP_Tuning_SetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm)
 *
 * 设置CCM属性.
 *
 * @param[in] num 对应的Sensor槽位编号
 * @param[in] ccm CCM属性参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPCCMAttr attr;
 * float ColorMatrix[9] = {...};
 *
 * attr.ManualEn = IMPISP_TUNING_OPS_MODE_ENABLE;
 * attr.SatEn = IMPISP_TUNING_OPS_MODE_ENABLE;
 * memcpy(attr.ColorMatrix, ColorMatrix, sizeof(ColorMatrix));
 *
 * ret = IMP_ISP_Tuning_SetCCMAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetCCMAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention ccm 不能为NULL。当前实现未校验 ManualEn/SatEn 的枚举范围，调用方应使用 IMPISP_TUNING_OPS_MODE_DISABLE 或 IMPISP_TUNING_OPS_MODE_ENABLE。
 * @attention 当前实现处理负系数时会把调用方传入的 ccm->ColorMatrix[i] 原地改为其绝对值；如果调用方还需要原始矩阵，应在调用前自行保留副本。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm);

/**
 * @fn int32_t IMP_ISP_Tuning_GetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm)
 *
 * 获取CCM属性.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] ccm	CCM属性参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPCCMAttr attr;
 *
 * memset(&attr, 0x0, sizeof(IMPISPCCMAttr));
 * ret = IMP_ISP_Tuning_GetCCMAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetCCMAttr error !\n");
 *	return -1;
 * }
 * printf("manual_en:%d, sat_en:%d\n", attr.ManualEn, attr.SatEn);
 * printf("color matrix:...", ...);
 * @endcode
 *
 * @attention ccm 不能为NULL。成功后 ColorMatrix 按1/1024定点格式还原；返回非0时不要使用输出内容。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm);

/**
 * ISP Gamma模式枚举
 */
typedef enum {
	IMP_ISP_GAMMA_CURVE_DEFAULT,	/**< 默认gamma模式 */
	IMP_ISP_GAMMA_CURVE_SRGB,	/**< 标准SRGB gamma模式 */
	IMP_ISP_GAMMA_CURVE_REC709,	/**< REC709 gamma模式 */
	IMP_ISP_GAMMA_CURVE_HDR,	/**< HDR Gamma模式 */
	IMP_ISP_GAMMA_CURVE_USER,	/**< 用户自定义gamma模式，只有该模式下 gamma[129] 会作为自定义曲线使用 */
	IMP_ISP_GAMMA_CURVE_BUTT,	/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPGammaCurveType;

/**
 * gamma属性结构体
 */
typedef struct {
	IMPISPGammaCurveType Curve_type; /**< gamma模式，必须小于 IMP_ISP_GAMMA_CURVE_BUTT */
	uint16_t gamma[129];		/**< gamma参数数组，有129个点；Curve_type 为 IMP_ISP_GAMMA_CURVE_USER 时有效 */
} IMPISPGammaAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma)
 *
 * 设置GAMMA参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] gamma gamma参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPGammaAttr attr;
 * uint16_t gamma[129] = {...};
 *
 * attr.Curve_type = mode;
 * if (attr.Curve_type == IMP_ISP_GAMMA_CURVE_USER) {
 *		memcpy(attr.gamma, gamma, sizeof(gamma));
 * }
 * ret = IMP_ISP_Tuning_SetGammaAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetGammaAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention gamma 不能为NULL，gamma->Curve_type 必须小于 IMP_ISP_GAMMA_CURVE_BUTT。
 * @attention PRJ008平台不支持 IMP_ISP_GAMMA_CURVE_HDR；PRJ007、PRJ009/PRJ010是否可用以目标ISP驱动能力为准。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma);

/**
 * @fn int32_t IMP_ISP_Tuning_GetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma)
 *
 * 获取GAMMA参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] gamma	gamma参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPGammaAttr attr;
 *
 * memset(&attr, 0, sizeof(IMPISPGammaAttr));
 * ret = IMP_ISP_Tuning_GetGammaAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetGammaAttr error !\n");
 *	return -1;
 * }
 * printf("curve type:%d\n", attr.Curve_type);
 * if (attr.Curve_type == IMP_ISP_GAMMA_CURVE_USER) {
 *		printf("gamma:...", ...);
 * }
 * @endcode
 *
 * @attention gamma 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma);

/**
 * 统计值直方图统计色域结构体
 */
typedef enum {
	IMP_ISP_HIST_ON_RAW,    /**< Raw域 */
	IMP_ISP_HIST_ON_YUV,    /**< YUV域 */
} IMPISPHistDomain;

/**
 * 统计范围结构体
 */
typedef struct {
	unsigned int start_h;   /**< 横向起始点，单位为像素 AF统计值横向起始点：[1 ~ width]，且取奇数 */
	unsigned int start_v;   /**< 纵向起始点，单位为像素 AF统计值垂直起始点 ：[3 ~ height]，且取奇数 */
	unsigned char node_h;   /**< 横向统计区域块数； AE 固定15，AWB支持 15 ～ 32 */
	unsigned char node_v;   /**< 纵向统计区域块数;  AE 固定15，AWB支持 15 ～ 32 */
} IMPISP3AStatisLocation;

/**
 * AE统计值属性结构体
 */
typedef struct {
	IMPISPTuningOpsMode ae_sta_en;  /**< AE统计功能开关，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;   /**< AE统计区域 */
	IMPISPHistDomain hist_domain;   /**< AE统计色域(预留) */
	unsigned char histThresh[4];    /**< AE直方图的分段 */
} IMPISPAEStatisAttr;

/**
 * AWB统计值属性结构体
 */
typedef enum {
	IMP_ISP_AWB_ORIGIN,     /**< 原始统计值 */
	IMP_ISP_AWB_LIMITED,    /**< 加限制条件后的统计值 */
} IMPISPAWBStatisMode;

/**
 * AWB统计值属性结构体
 */
typedef struct {
	IMPISPTuningOpsMode awb_sta_en;         /**< AWB统计功能开关，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;		/**< AWB统计范围 */
	IMPISPAWBStatisMode mode;		/**< AWB统计属性(预留) */
} IMPISPAWBStatisAttr;

/**
 * AF统计属性结构体
 */
typedef struct {
	IMPISPTuningOpsMode af_sta_en;      /**< AF统计功能开关，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;       /**< AF统计范围 */
	unsigned char af_metrics_shift;     /**< AF统计值缩小参数 默认是0，1代表缩小2倍*/
	unsigned short af_delta;            /**< AF统计低通滤波器的权重 [0 ~ 64]*/
	unsigned short af_theta;            /**< AF统计高通滤波器的权重 [0 ~ 64]*/
	unsigned short af_hilight_th;       /**< AF高亮点统计阈值 [0 ~ 255]*/
	unsigned short af_alpha_alt;        /**< AF统计低通滤波器的水平与垂直方向的权重 [0 ~ 64]*/
	unsigned short af_belta_alt;        /**< AF统计低通滤波器的水平与垂直方向的权重 [0 ~ 64]*/
} IMPISPAFStatisAttr;

/**
 * 统计信息属性结构体
 */
typedef struct {
	IMPISPAEStatisAttr ae;      /**< AE 统计信息属性 */
	IMPISPAWBStatisAttr awb;    /**< AWB 统计信息属性 */
	IMPISPAFStatisAttr af;      /**< AF 统计信息属性 */
} IMPISPStatisConfig;

/**
 * @fn int32_t IMP_ISP_Tuning_SetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config)
 *
 * 设置统计信息参数.
 *
 * @param[in] num               对应的Sensor槽位编号
 * @param[in] statis_config    统计信息属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPStatisConfig config;
 * unsigned char histThresh[4] = {...};
 *
 * ret = IMP_ISP_Tuning_GetStatisConfig(IMPVI_MAIN, &config);
 * if(ret){
 * 	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetStatisConfig error !\n");
 * 	return -1;
 * }
 *
 * config.ae.ae_sta_en = ae_mode;
 * if (config.ae.ae_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      memcpy(config.ae.histThresh, histThresh, sizeof(histThresh));
 * }
 *
 * config.awb.awb_sta_en = awb_mode;
 * if (config.awb.awb_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      config.awb.local.start_h = 1;
 *      config.awb.local.start_v = 1;
 *      config.awb.local.node_h = 15;
 *      config.awb.local.node_v = 15;
 * }
 *
 * config.af.af_sta_en = af_mode;
 * if (config.af.af_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      config.af.local.start_h = 1;
 *      config.af.local.start_v = 3;
 *      config.af.local.node_h = 15;
 *      config.af.local.node_v = 15;
 *      config.af.af_metrics_shift = 0;
 *      config.af.af_delta = 1;
 *      config.af.af_theta = 1;
 *      config.af.af_hilight_th = 1;
 *      config.af.af_alpha_alt = 1;
 *      config.af.af_belta_alt = 1;
 * }
 *
 * ret = IMP_ISP_Tuning_SetStatisConfig(IMPVI_MAIN, &config);
 * if(ret){
 * 	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetStatisConfig error !\n");
 * 	return -1;
 * }
 * @endcode
 *
 * @attention statis_config 不能为NULL；统计窗口、节点数、阈值和权重范围应按字段说明和驱动能力填写。
 * @attention 该接口整体覆盖统计配置，建议先 IMP_ISP_Tuning_GetStatisConfig，再修改需要的字段后Set。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention AF统计配置通过本结构体的 af 字段设置；区域/全局统计值通过对应AF统计读取接口获取。
 */
int32_t IMP_ISP_Tuning_SetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config);

/**
 *  @fn int32_t IMP_ISP_Tuning_GetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config)
 *
 * 获取统计信息参数.
 *
 * @param[in] num               对应的Sensor槽位编号
 * @param[out] statis_config    统计信息属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPStatisConfig config;
 *
 * ret = IMP_ISP_Tuning_GetStatisConfig(IMPVI_MAIN, &config);
 * if(ret){
 * 	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetStatisConfig error !\n");
 * 	return -1;
 * }
 *
 * printf("ae config mode:%s\n", config.ae.ae_sta_en ? "enable" : "disable");
 * if (config.ae.ae_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      printf("ae config:...", ...);
 * }
 *
 * printf("awb config mode:%s\n", config.awb.awb_sta_en ? "enable" : "disable");
 * if (config.awb.awb_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      printf("awb config:...", ...);
 * }
 *
 * printf("af config mode:%s\n", config.af.af_sta_en ? "enable" : "disable");
 * if (config.af.af_sta_en == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *      printf("af config:...", ...);
 * }
 * @endcode
 *
 * @attention statis_config 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 输出结构由Tuning驱动整体填充；调用方无需预初始化，但只有成功返回后字段才可信。
 * @attention 若用于修改统计配置，应按“Get -> 修改少数字段 -> Set”流程，避免覆盖AE/AWB/AF其它统计窗口。
 * @attention 若只需要读取AF统计值，使用 IMP_ISP_Tuning_GetAfStatistics 或
 * IMP_ISP_Tuning_GetAFMetricesInfo。
 */
int32_t IMP_ISP_Tuning_GetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config);

/**
 * AE曝光时间单位
 */
typedef enum {
	ISP_CORE_EXPR_UNIT_LINE,		/**< 单位为曝光行 */
	ISP_CORE_EXPR_UNIT_US,			/**< 单位：us */
} IMPISPAEIntegrationTimeUnit;

/**
 * AE曝光信息
 */
typedef struct {
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;	/**< AE曝光时间单位 */
	IMPISPTuningOpsType AeMode;				/**< AE 冻结使能 */
	IMPISPTuningOpsType AeIntegrationTimeMode;		/**< AE曝光手动模式使能 */
	IMPISPTuningOpsType AeAGainManualMode;			/**< AE Sensor模拟增益手动模式使能 */
	IMPISPTuningOpsType AeDGainManualMode;			/**< AE Sensor数字增益手动模式使能(预留) */
	IMPISPTuningOpsType AeIspDGainManualMode;		/**< AE ISP 数字增益手动模式使能 */
	uint32_t AeIntegrationTime;				/**< AE手动模式下的曝光值 */
	uint32_t AeAGain;					/**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeDGain;					/**< AE Sensor数字增益值，单位是倍数 x 1024(预留) */
	uint32_t AeIspDGain;					/**< AE ISP 数字增益值，单位倍数 x 1024*/

	IMPISPTuningOpsType AeMinIntegrationTimeMode;		/**< AE最小曝光使能位(预留) */
	IMPISPTuningOpsType AeMinAGainMode;			/**< AE最小模拟增益使能位 */
	IMPISPTuningOpsType AeMinDgainMode;			/**< AE最小数字增益使能位(预留) */
	IMPISPTuningOpsType AeMinIspDGainMode;			/**< AE最小ISP数字增益使能位(预留) */
	IMPISPTuningOpsType AeMaxIntegrationTimeMode;		/**< AE最大曝光使能位 */
	IMPISPTuningOpsType AeMaxAGainMode;			/**< AE最大Sensor模拟增益使能位 */
	IMPISPTuningOpsType AeMaxDgainMode;			/**< AE最大Sensor数字增益使能位 */
	IMPISPTuningOpsType AeMaxIspDGainMode;			/**< AE最大ISP数字增益使能位 */
	uint32_t AeMinIntegrationTime;				/**< AE最小曝光时间 */
	uint32_t AeMinAGain;					/**< AE最小Sensor模拟增益，单位是倍数 x 1024 */
	uint32_t AeMinDgain;					/**< AE最小Sensor数字增益，单位是倍数 x 1024(预留) */
	uint32_t AeMinIspDGain;					/**< AE最小ISP数字增益，单位是倍数 x 1024 */
	uint32_t AeMaxIntegrationTime;				/**< AE最大曝光时间 */
	uint32_t AeMaxAGain;					/**< AE最大Sensor模拟增益，单位是倍数 x 1024 */
	uint32_t AeMaxDgain;					/**< AE最大Sensor数字增益，单位是倍数 x 1024(预留) */
	uint32_t AeMaxIspDGain;					/**< AE最大ISP数字增益，单位是倍数 x 1024 */

	/* WDR模式下短帧的AE 手动模式属性*/
	IMPISPTuningOpsType AeShortMode;			/**< AE 冻结使能 */
	IMPISPTuningOpsType AeShortIntegrationTimeMode;		/**< AE曝光手动模式使能 */
	IMPISPTuningOpsType AeShortAGainManualMode;		/**< AE Sensor模拟增益手动模式使能 */
	IMPISPTuningOpsType AeShortDGainManualMode;		/**< AE Sensor数字增益手动模式使能 */
	IMPISPTuningOpsType AeShortIspDGainManualMode;		/**< AE ISP 数字增益手动模式使能 */
	uint32_t AeShortIntegrationTime;			/**< AE手动模式下的曝光值 */
	uint32_t AeShortAGain;					/**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeShortDGain;					/**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeShortIspDGain;				/**< AE ISP 数字增益值，单位倍数 x 1024*/

	IMPISPTuningOpsType AeShortMinIntegrationTimeMode;	/**< AE最小曝光使能位(预留) */
	IMPISPTuningOpsType AeShortMinAGainMode;		/**< AE最小模拟增益使能位 */
	IMPISPTuningOpsType AeShortMinDgainMode;		/**< AE最小数字增益使能位(预留) */
	IMPISPTuningOpsType AeShortMinIspDGainMode;		/**< AE最小ISP数字增益使能位(预留) */
	IMPISPTuningOpsType AeShortMaxIntegrationTimeMode;	/**< AE最大曝光使能位 */
	IMPISPTuningOpsType AeShortMaxAGainMode;		/**< AE最大Sensor模拟增益使能位 */
	IMPISPTuningOpsType AeShortMaxDgainMode;		/**< AE最大Sensor数字增益使能位 */
	IMPISPTuningOpsType AeShortMaxIspDGainMode;		/**< AE最大ISP数字增益使能位 */
	uint32_t AeShortMinIntegrationTime;			/**< AE最小曝光时间 */
	uint32_t AeShortMinAGain;				/**< AE最小Sensor模拟增益 */
	uint32_t AeShortMinDgain;				/**< AE最小Sensor数字增益 */
	uint32_t AeShortMinIspDGain;				/**< AE最小ISP数字增益 */
	uint32_t AeShortMaxIntegrationTime;			/**< AE最大曝光时间 */
	uint32_t AeShortMaxAGain;				/**< AE最大Sensor模拟增益 */
	uint32_t AeShortMaxDgain;				/**< AE最大Sensor数字增益 */
	uint32_t AeShortMaxIspDGain;				/**< AE最大ISP数字增益 */
} IMPISPAEExprInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
 *
 * 设置AE曝光信息.
 *
 * @param[in] num			对应的Sensor槽位编号
 * @param[in] exprinfo			 AE曝光信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAEExprInfo info;
 *
 * ret = IMP_ISP_Tuning_GetAeExprInfo(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeExprInfo error !\n");
 *	return -1;
 * }
 *
 * //手动模式主开关。
 * info.AeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 *
 * info.AeIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeIntegrationTimeUnit = ISP_CORE_EXPR_UNIT_LINE;
 * info.AeIntegrationTime = 100;
 * info.AeAGainManualMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeAGain = 1024;
 *
 * info.AeMinIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeIntegrationTimeUnit = ISP_CORE_EXPR_UNIT_LINE;
 * info.AeMinIntegrationTime = 4;
 * info.AeMinAGainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeMinAGain = 1024;
 *
 * //短帧手动模式主开关。
 * info.AeShortMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 *
 * info.AeShortIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeIntegrationTimeUnit = ISP_CORE_EXPR_UNIT_LINE;
 * info.AeShortIntegrationTime = 10;
 *
 * info.AeShortMinIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
 * info.AeIntegrationTimeUnit = ISP_CORE_EXPR_UNIT_LINE;
 * info.AeShortMinIntegrationTime = 4;
 *
 * ret = IMP_ISP_Tuning_SetAeExprInfo(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeExprInfo error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention exprinfo 不能为NULL；各个 IMPISPTuningOpsType 字段和曝光/增益取值范围应按Sensor、ISP和驱动能力填写。
 * @attention 该接口整体下发AE曝光结构，建议先 IMP_ISP_Tuning_GetAeExprInfo，再修改需要的字段后Set，避免覆盖WDR短帧等未关注字段。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
 *
 * 获取AE曝光信息.
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] exprinfo		 AE曝光信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAEExprInfo info;
 *
 * ret = IMP_ISP_Tuning_GetAeExprInfo(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeExprInfo error !\n");
 *	return -1;
 * }
 *
 * printf("ae integration time:%d\n", info.AeIntegrationTime);
 * printf("ae min integration time:%d\n", info.AeMinIntegrationTime);
 * printf("ae short integration time:%d\n", info.AeShortIntegrationTime);
 * printf("ae short min integration time:%d\n", info.AeShortMinIntegrationTime);
 * @endcode
 *
 * @attention exprinfo 不能为NULL。
 * @attention 总增益、曝光值、AE收敛状态等只读运行态信息请使用 IMP_ISP_Tuning_GetAeOnlyReadAttr 获取。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo);

/**
 * AE只读属性
 */
typedef struct {
	uint32_t TotalGainDb;			/**< AE总增益，单位为dB */
	uint32_t TotalGainDbShort;		/**< AE短帧总增益，单位为dB */
	uint64_t ExposureValue;			/**< AE 曝光值，为曝光时间 x 模拟增益 x 数字增益 */
	uint32_t EVLog2;			/**< AE 曝光值，此值经过对数运算 */
	uint32_t luma;				/**< AE亮度值 */
	uint32_t luma_scence;			/**< AE场景亮度值 */
	int stable;				/**< AE 收敛状态 */
	uint32_t target;			/**< 当前的目标亮度 */
	uint32_t ae_mean;			/**< 叠加权重之后，AE的当前的统计平均值 */
	uint32_t bv;				/**< 环境亮度 */
} IMPISPAeOnlyReadAttr;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_NUM num, IMPISPAeOnlyReadAttr *OnlyReadAttr)
 *
 * 获取Ae只读属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 OnlyReadAttr		Ae属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention OnlyReadAttr 不能为NULL；该结构只由Get接口回填，没有对应Set接口。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_NUM num, IMPISPAeOnlyReadAttr *OnlyReadAttr);

/**
 * 目标亮度表
 */
typedef struct {
	IMPISPTuningOpsMode enable;	/**< 目标亮度表使能，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint64_t at[15];	/**< 目标亮度表 */
} IMPISPAeAtList;

/**
 * 曝光增益表
 */
typedef struct {
	IMPISPTuningOpsMode enable;		/**< 曝光增益表使能，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint64_t list[15];			/**< 曝光增益表 */
} IMPISPAeEvList;

/**
 * AE目标属性
 */
typedef struct {
	IMPISPTuningOpsMode atCompEn;		/**< AE 目标亮度补偿使能，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t atComp;			/**< AE 目标亮度调节强度（0 ~ 255，小于128变暗，大于128变亮） */
	IMPISPAeAtList at;			/**< 目标亮度表 */
	IMPISPAeEvList ev;			/**< 曝光增益表 */
} IMPISPAeTargetAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr)
 *
 * 设置AE目标属性
 *
 * @param[in]	 num			对应的Sensor槽位编号
 * @param[in]	 attr			AE目标属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL；enable/atCompEn 应使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE。
 * @attention 该接口整体覆盖AE目标属性，建议先Get再修改后Set。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr)
 *
 * 获取AE目标属性
 *
 * @param[in]	 num			对应的Sensor槽位编号
 * @param[out]	 attr			AE目标属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr);

/**
 * AE起始点属性
 */
typedef struct {
	IMPISPTuningOpsMode enable;		/**< AE 起始点功能使能，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t value;				/**< AE 起始点EV值 */
} IMPISPAeStartAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr)
 *
 * 设置AE起始点属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[in]	 attr		ae起始点属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_Open 成功返回之后调用；不依赖 IMP_ISP_EnableTuning。
 * @attention num 必须为有效Sensor槽位，范围为 [IMPVI_MAIN, IMPVI_BUTT - 1]。
 * @attention attr 不能为NULL；enable 应使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE。
 * @attention enable参数生效后会自清为disable。
 */
int32_t IMP_ISP_Tuning_SetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr)
 *
 * 获取AE起始点属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 attr		ae起始点属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 调用前必须保证 IMP_ISP_Open 已成功返回；本接口不依赖 IMP_ISP_EnableTuning。
 * @attention num 必须为有效Sensor槽位，attr 不能为NULL。
 * @attention 该接口的平台支持情况与目标SDK/ISP驱动版本有关，发布应用使用前应在目标SDK上确认返回数据有效。
 */
int32_t IMP_ISP_Tuning_GetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr);

/**
 * 强光抑制或者背光补偿模式
 */
typedef enum {
    IMPISP_HBLC_DISABLE,	/**< 关闭强光抑制和背光补偿 */
    IMPISP_HLC_ENABLE,	/**< 使能强光抑制 */
    IMPISP_BLC_ENABLE,	/**< 使能背光补偿 */
} IMPISPAeLightCompensationMode;

/**
 * 强光抑制或者背光补偿属性
 */
typedef struct {
    IMPISPAeLightCompensationMode mode;	/**< 强光抑制或背光补偿模式 */
    uint8_t strength;	/**< 强度，范围1~128 */
}IMPISPAeLightCompensationAttr;
/**
 * @fn int32_t IMP_ISP_Tuning_SetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr)
 *
 * 设置AE强光抑制或者背光补偿属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[in]	 attr		ae强光抑制或者背光补偿属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL；mode 和 strength 应按字段说明填写。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr)
 *
 * 获取AE强光抑制或者背光补偿属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 attr		ae强光抑制或者背光补偿属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr);

/**
 * 白平衡增益属性
 */
typedef struct {
	uint32_t rgain;		/**< 白平衡R通道增益 */
	uint32_t bgain;		/**< 白平衡B通道增益 */
} IMPISPAWBGain;

/**
 * 白平衡模式
 */
typedef enum {
	ISP_CORE_WB_MODE_AUTO = 0,		/**< 自动模式 */
	ISP_CORE_WB_MODE_MANUAL,		/**< 手动模式 */
	ISP_CORE_WB_MODE_DAY_LIGHT,		/**< 晴天 */
	ISP_CORE_WB_MODE_CLOUDY,		/**< 阴天 */
	ISP_CORE_WB_MODE_INCANDESCENT,		/**< 白炽灯 */
	ISP_CORE_WB_MODE_FLOURESCENT,		/**< 荧光灯 */
	ISP_CORE_WB_MODE_TWILIGHT,		/**< 黄昏 */
	ISP_CORE_WB_MODE_SHADE,			/**< 阴影 */
	ISP_CORE_WB_MODE_WARM_FLOURESCENT,	/**< 暖色荧光灯 */
	ISP_CORE_WB_MODE_COLORTEND,		/**< 自定义模式 */
} IMPISPAWBMode;

/**
 * 白平衡自定义模式属性
 */
typedef struct {
	IMPISPTuningOpsMode customEn;	/**< 白平衡自定义模式使能 */
	IMPISPAWBGain gainH;		/**< 白平衡高色温通道增益偏移 */
	IMPISPAWBGain gainM;		/**< 白平衡中色温通道增益偏移 */
	IMPISPAWBGain gainL;		/**< 白平衡低色温通道增益偏移 */
	uint32_t ct_node[4];		/**< 白平衡通道增益偏移的节点 */
} IMPISPAWBCustomModeAttr;

/**
 * 白平衡属性
 */
typedef struct isp_core_wb_attr{
	IMPISPAWBMode mode;				/**< 白平衡模式 */
	IMPISPAWBGain gain_val;				/**< 白平衡通道增益，手动模式时有效 */
	IMPISPTuningOpsMode awb_frz;			/**< 白平衡冻结使能*/
	IMPISPAWBCustomModeAttr custom;			/**< 白平衡自定义模式属性 */
} IMPISPWBAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr)
 *
 * 设置AWB属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[in]	 attr		awb属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWBAttr attr;
 * uint32_t ct_node[4] = {...};
 *
 * ret = IMP_ISP_Tuning_GetAwbAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbAttr error !\n");
 *	return -1;
 * }
 *
 * attr.mode = ISP_CORE_WB_MODE_MANUAL;
 * attr.gain_val.rgain = 200;
 * attr.gain_val.bgain = 200;
 *
 * attr.awb_frz = IMPISP_TUNING_OPS_MODE_ENABLE;
 *
 * attr.custom.customEn = IMPISP_TUNING_OPS_MODE_ENABLE;
 * attr.custom.gainH.rgain = 100;
 * attr.custom.gainH.bgain = 100;
 * attr.custom.gainM.rgain = 100;
 * attr.custom.gainM.bgain = 100;
 * attr.custom.gainL.rgain = 100;
 * attr.custom.gainL.bgain = 100;
 * memcpy(attr.custom.ct_node, ct_node, sizeof(ct_node));
 *
 * ret = IMP_ISP_Tuning_SetAwbAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAwbAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention attr 不能为NULL；AWB模式和各开关枚举应使用本头文件定义的模式和 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE。
 * @attention 该接口整体覆盖AWB属性，建议先Get再修改后Set；手动增益仅在 mode = ISP_CORE_WB_MODE_MANUAL 时有意义。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr)
 *
 * 获取AWB属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 attr		awb属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWBAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetAwbAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbAttr error !\n");
 *	return -1;
 * }
 * printf("awb mode:%d, rgain:%d, bgain:%d\n", attr.mode, attr.gain_val.rgain, attr.gain_val.bgain);
 * printf("awb freeze:%d\n", attr.awb_frz);
 * printf("awb custom en:%d", attr.custom.customEn);
 * if (attr.custom.customEn == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *		printf("awb custom:...", ...);
 * }
 * @endcode
 *
 * @attention attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr);

/**
 * AF统计区域权重表。
 */
typedef struct {
	unsigned char weight[15][15];	/**< 15x15 AF统计区域权重 */
} IMPISPWeight;
/**
 * @fn int32_t IMP_ISP_Tuning_SetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight)
 *
 * 设置AF统计区域的权重。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] af_weight 各区域权重信息。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWeight af;
 * unsigned char weight[15*15] = {...};
 *
 * memcpy(af.weight, weight, sizeof(weight));
 * ret = IMP_ISP_Tuning_SetAfWeight(IMPVI_MAIN, &af);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAfWeight error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention af_weight 不能为NULL；该接口整体覆盖15x15 AF权重表，调用方需要填满整个结构。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight)
 *
 * 获取AF统计区域的权重。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] af_weight	各区域权重信息。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWeight af;
 *
 * ret = IMP_ISP_Tuning_GetAfWeight(IMPVI_MAIN, &af);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAfWeight error !\n");
 *	return -1;
 * }
 * printf("af weight:...\n", ...);
 * @endcode
 *
 * @attention af_weight 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight);

/**
 * AWB统计区域权重表。
 */
typedef struct {
	unsigned char weight[32][32];	/**< 32x32 AWB统计区域权重 */
} IMPISPAwbWeight;
/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight)
 *
 * 设置AWB统计区域的权重。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] awb_weight	各区域权重信息。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAwbWeight weight;
 * unsigned char w[32*32] = {...};
 *
 * memcpy(weight.weight, w, sizeof(w));
 * ret = IMP_ISP_Tuning_SetAwbWeight(IMPVI_MAIN, &weight);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAwbWeight error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention awb_weight 不能为NULL；该接口整体覆盖32x32 AWB权重表，调用方需要填满整个结构。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight)
 *
 * 获取AWB统计区域的权重。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] awb_weight	各区域权重信息。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAwbWeight weight;
 *
 * ret = IMP_ISP_Tuning_GetAwbWeight(IMPVI_MAIN, &weight);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbWeight error !\n");
 *	return -1;
 * }
 * printf("awb weight:...\n", ...);
 * @endcode
 *
 * @attention awb_weight 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight);

/**
 * AWB单通道统计分区值。
 */
typedef struct {
	unsigned int zone[32][32];	/**< 32x32统计分区值 */
}IMPISPAwbStatisZone;
/**
 * AWB统计信息
 */
typedef struct {
	IMPISPAwbStatisZone awb_r;	  /**< AWB R通道统计值 */
	IMPISPAwbStatisZone awb_g;	  /**< AWB G通道统计值 */
	IMPISPAwbStatisZone awb_b;	  /**< AWB B通道统计值 */
} IMPISPAWBStatisInfo;

/**
* @fn int32_t IMP_ISP_Tuning_GetAwbStatistics(IMPVI_NUM num, IMPISPAWBStatisInfo *awb_statis)
*
* 获取AWB统计值.
*
* @param[in]	num			对应的Sensor槽位编号
* @param[out]	awb_statis		awb统计信息
*
* @retval 0 成功
* @retval 非0 失败，返回错误码
*
* @attention awb_statis 不能为NULL；该接口只读取统计值。
* @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
*/
int32_t IMP_ISP_Tuning_GetAwbStatistics(IMPVI_NUM num, IMPISPAWBStatisInfo *awb_statis);

/**
 * AWB 全局统计信息
 */
typedef struct {
	IMPISPAWBGain statis_weight_gain;	/**< 白平衡全局加权统计值 */
	IMPISPAWBGain statis_gol_gain;		/**< 白平衡全局统计值 */
} IMPISPAWBGlobalStatisInfo;

/**
* @fn int32_t IMP_ISP_Tuning_GetAwbGlobalStatistics(IMPVI_NUM num, IMPISPAWBGlobalStatisInfo *awb_statis)
*
* 获取AWB统计值.
*
* @param[in]	num			对应的Sensor槽位编号
* @param[out]	awb_statis		awb统计信息
*
* @retval 0 成功
* @retval 非0 失败，返回错误码
*
* @attention awb_statis 不能为NULL；该接口只读取统计值。
* @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
*/
int32_t IMP_ISP_Tuning_GetAwbGlobalStatistics(IMPVI_NUM num, IMPISPAWBGlobalStatisInfo *awb_statis);

/**
 * 各区域统计信息
 */
typedef struct {
	uint32_t statis[15][15];	/**< 15x15区域统计值 */
}  __attribute__((packed, aligned(1))) IMPISPStatisZone;

/**
 * AE统计信息
 */
typedef struct {
	unsigned short ae_hist_5bin[5];			/**< AE统计直方图bin值 [0 ~ 65535]*/
	uint32_t ae_hist_256bin[256];			/**< AE统计直方图桶值, 为每个桶的实际像素数量*/
	IMPISPStatisZone ae_statis;			/**< AE统计信息 */
}  __attribute__((packed, aligned(1))) IMPISPAEStatisInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeStatistics(IMPVI_NUM num, IMPISPAEStatisInfo *ae_statis)
 *
 * 获取AE统计信息.
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] ae_statis	AE统计信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAEStatisInfo info;
 *
 * ret = IMP_ISP_Tuning_GetAeStatistics(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeStatistics error !\n");
 *	return -1;
 * }
 *
 * printf("ae hist 5bin:...\n", info.ae_hist_5bin[...]);
 * printf("ae hist 256bin:...\n", info.ae_hist_256bin[...]);
 * printf("ae statis:...\n", info.ae_statis.statis[...][...]);
 * @endcode
 *
 * @attention ae_statis 不能为NULL；该接口只读取统计值。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeStatistics(IMPVI_NUM num, IMPISPAEStatisInfo *ae_statis);

/**
 * AF各区域统计信息
 */
typedef struct {
	IMPISPStatisZone Af_Fir0;		/**< AF FIR0统计值 */
	IMPISPStatisZone Af_Fir1;		/**< AF FIR1统计值 */
	IMPISPStatisZone Af_Iir0;		/**< AF IIR0统计值 */
	IMPISPStatisZone Af_Iir1;		/**< AF IIR1统计值 */
	IMPISPStatisZone Af_YSum;		/**< AF亮度和统计值 */
	IMPISPStatisZone Af_HighLumaCnt;	/**< AF高亮像素计数统计值 */
} IMPISPAFStatisInfo;
/**
 * @fn int32_t IMP_ISP_Tuning_GetAfStatistics(IMPVI_NUM num, IMPISPAFStatisInfo *af_statis)
 *
 * 获取AF统计值。
 *
 * @param[in]	num		对应的Sensor槽位编号
 * @param[out]	af_statis	AF统计值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAFStatisInfo info;
 *
 * ret = IMP_ISP_Tuning_GetAfStatistics(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAfStatistics error !\n");
 *	return -1;
 * }
 * printf("af statis:...\n", ...);
 * @endcode
 *
 * @attention af_statis 不能为NULL；该接口只读取统计值。
 * @attention PRJ008当前实现会先从驱动读取线性数组，再转换为公开的6个15x15区域。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 该接口只读取区域统计结果；AF统计窗口、shift、阈值等配置应通过
 * IMP_ISP_Tuning_GetStatisConfig -> 修改 IMPISPStatisConfig.af -> IMP_ISP_Tuning_SetStatisConfig 完成。
 * @attention AF统计配置和统计结果读取应分别使用公开的统计配置接口和AF统计读取接口。
 */
int32_t IMP_ISP_Tuning_GetAfStatistics(IMPVI_NUM num, IMPISPAFStatisInfo *af_statis);

/**
 * AE统计区域权重表。
 */
typedef struct {
	unsigned char weight[15][15];	/**< 15x15 AE统计区域权重 */
} IMPISPAeWeight;
/**
 * AE权重信息
 */
typedef struct {
	IMPISPTuningOpsMode weight_enable; /**< 全局权重设置使能，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISPAeWeight ae_weight;			 /**< 全局权重值(0~ 8) */
} IMPISPAEWeightAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight)
 *
 * 设置AE权重信息.
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] ae_weight	权重信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAEWeightAttr attr;
 * unsigned char weight[15*15] = {...};
 *
 * attr.weight_enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 * memcpy(attr.ae_weight.weight, weight, sizeof(weight));
 *
 * ret = IMP_ISP_Tuning_SetAeWeight(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeWeight error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention ae_weight 不能为NULL；该接口整体覆盖15x15 AE权重表，调用方需要填满整个结构。
 * @attention weight_enable 和权重值范围应按字段说明填写；权重值使用0~8。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight)
 *
 * 获取统计信息参数.
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] ae_weight	权重信息
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAEWeightAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetAeWeight(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeWeight error !\n");
 *	return -1;
 * }
 *
 * if (attr.weight_enable == IMPISP_TUNING_OPS_MODE_ENABLE) {
 *		printf("ae global weight:...\n", attr.ae_weight.weight[...][...]);
 * }
 * @endcode
 *
 * @attention metric 不能为NULL；该接口只读取AF全局统计值。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight);

/**
 * AF全局统计值信息
 */
 typedef struct {
	 uint32_t af_metrics;		/**< AF主统计值*/
	 uint32_t af_metrics_alt;	/**< AF次统计值*/
	 uint8_t af_frame_num;		/**< AF帧数*/
 } IMPISPAFMetricsInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_GetAFMetricesInfo(IMPVI_NUM num, IMPISPAFMetricsInfo *metric)
 *
 * 获取AF统计值。
 *
 * @param[in]	num		对应的Sensor槽位编号
 * @param[out]	metric		AF全局统计值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAFMetricsInfo info;
 *
 * ret = IMP_ISP_Tuning_GetAFMetricesInfo(IMPVI_MAIN, &info);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAFMetricesInfo error !\n");
 *	return -1;
 * }
 * printf("af metrics:%d, af metrics alt:%d, frame num:%d\n", info.af_metrics, info.af_metrics_alt, info.af_frame_num);
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 该接口读取全局AF metrics；若需要区域统计，使用 IMP_ISP_Tuning_GetAfStatistics；
 * 若需要调整AF统计参数，使用 IMP_ISP_Tuning_SetStatisConfig 的 af 字段。
 */
int32_t IMP_ISP_Tuning_GetAFMetricesInfo(IMPVI_NUM num, IMPISPAFMetricsInfo *metric);

/**
 * AE曝光表属性
 */
typedef struct {
	IMPISPTuningOpsMode mode;	/**< 曝光表开关，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t elist[5*16];	/**< 列顺序说明：预留 | 曝光时间(us) | 模拟增益 | 数字增益 | 预留 */
} IMPISPAeExpListAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr)
 *
 * 设置AE曝光表
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL；mode 和 elist 内容应按字段说明和Sensor能力填写。
 * @attention 该接口整体覆盖AE曝光表；建议先Get再修改后Set。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr)
 *
 * 获取AE曝光表
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	返回属性的结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr);

/**
 * AE flicker状态标志。
 */
typedef struct {
		int flag;	/**< flicker状态标志 */
} IMPISPFlickerFlag;

/**
 * @fn int32_t IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_NUM num, IMPISPFlickerFlag *attr);
 *
 * 获取flicker状态
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	返回属性的结构体
 *
 * @code
 * int ret = 0;
 * IMPISPFlickerFlag attr;
 * ret = IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_MAIN,  &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAEFlickerFlag error !\n");
 *		return -1;
 *	}
 * @endcode
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention attr 不能为NULL；该接口只读取AE flicker状态。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 在使用这个函数时，只会返回环境稳定状态下的结果。如环境一直在变，可能会导致状态获取不及时。
 */
int32_t IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_NUM num, IMPISPFlickerFlag *attr);

/**
 * 白平衡只读属性
 */
typedef struct {
	unsigned int ct;		/**< 白平衡当前色温值 */
} IMPISPAwbOnlyReadAttr;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAwbOnlyReadAttr(IMPVI_NUM num, IMPISPAwbOnlyReadAttr *Attr)
 *
 * 获取AWB只读属性
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 Attr		awb属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention Attr 不能为NULL；该结构只由Get接口回填，没有对应Set接口。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAwbOnlyReadAttr(IMPVI_NUM num, IMPISPAwbOnlyReadAttr *Attr);

/**
 * 白平衡稳定状态
 */
typedef struct {
	unsigned int awb_state;		/**< AWB算法的稳定状态 0:稳定 1:不稳定*/
} IMPISPAwbStableStatus;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAwbStable(IMPVI_NUM num, IMPISPAwbStableStatus *status)
 *
 * 获取AWB稳定状态
 *
 * @param[in]	 num		对应的Sensor槽位编号
 * @param[out]	 status		AWB稳定状态
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention status 不能为NULL；该结构只由Get接口回填，没有对应Set接口。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAwbStable(IMPVI_NUM num, IMPISPAwbStableStatus *status);

/**
 * 自动对焦属性
 */
typedef struct {
	int32_t zoom_chx_en[3];		/**< 数字自动对焦功能通道使能，0关闭，非0启用 */
	int32_t zoom_left[3];		/**< 自动对焦区域横向起始点，需要小于原始图像的宽度 */
	int32_t zoom_top[3];		/**< 自动对焦区域纵向起始点，需要小于原始图像的高度 */
	int32_t zoom_width[3];		/**< 自动对焦区域的宽度 */
	int32_t zoom_height[3];		/**< 自动对焦区域的高度 */
} IMPISPAutoZoom;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom)
 *
 * 设置自动对焦功能的属性。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[in] ispautozoom	自动对焦功能的属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPAutoZoom zoom;
 *
 * ret = IMP_ISP_Tuning_GetAutoZoom(IMPVI_MAIN, &zoom);
 *
 * zoom.zoom_chx_en[0] = 1;
 * zoom.zoom_left[0] = 10;
 * zoom.zoom_top[0] = 10;
 * zoom.zoom_width[0] = 640;
 * zoom.zoom_height[0] = 480;
 *
 * ret = IMP_ISP_Tuning_SetAutoZoom(IMPVI_MAIN, &zoom);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAutoZoom error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention ispautozoom 不能为NULL；每个启用通道的 left/top/width/height 必须落在原始图像范围内。
 * @attention 该接口整体覆盖3个通道的AutoZoom配置，建议先Get再修改后Set。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom)
 *
 * 获取自动对焦功能的属性。
 *
 * @param[in] num		对应的Sensor槽位编号
 * @param[out] ispautozoom	自动对焦功能的属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int i;
 * int ret = 0;
 * IMPISPAutoZoom zoom;
 *
 * ret = IMP_ISP_Tuning_GetAutoZoom(IMPVI_MAIN, &zoom);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAutoZoom error !\n");
 *	return -1;
 * }
 * for(i=0; i<3; i++){
 *		if (zoom.zoom_chx_en[i]) {
 *				printf("ch:%d, left:%d, top:%d, width:%d, height:%d\n", i,
 *				zoom.zoom_left[i], zoom.zoom_top[i], zoom.zoom_width[i], zoom.zoom_height[i]);
 *		}
 * }
 * @endcode
 *
 * @attention ispautozoom 不能为NULL。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom);

/**
 * 填充数据类型
 */
typedef enum {
		IMPISP_MASK_TYPE_RGB = 0, /**< RGB；SetMaskBlock/SetDrawBlock启用时当前实现会按BT.601公式转换为YUV后下发 */
		IMPISP_MASK_TYPE_YUV = 1, /**< YUV */
} IMPISP_MASK_TYPE;

/**
 * 填充数据
 */
typedef struct color_value {
	/**
	 * RGB填充值。
	 */
	struct {
		unsigned char r_value;	/**< R 值 */
		unsigned char g_value;	/**< G 值 */
		unsigned char b_value;	/**< B 值 */
	} argb;				/**< RGB */
	/**
	 * YUV填充值。
	 */
	struct {
		unsigned char y_value;	/**< Y 值 */
		unsigned char u_value;	/**< U 值 */
		unsigned char v_value;	/**< V 值 */
	} ayuv;				/**< YUV */
} IMP_ISP_COLOR_VALUE;

/**
 * 每个通道的填充属性
 */
typedef struct isp_mask_block_par {
	uint8_t chx;			/**< 通道号(范围: 0~2) */
	uint8_t pinum;			/**< 块号(范围: 0~3) */
	uint8_t mask_en;		/**< 填充使能，0关闭，非0启用 */
	uint16_t mask_pos_top;	  	/**< 填充位置y坐标*/
	uint16_t mask_pos_left;   	/**< 填充位置x坐标  */
	uint16_t mask_width;	  	/**< 填充数据宽度 */
	uint16_t mask_height;	  	/**< 填充数据高度 */
	IMPISP_MASK_TYPE mask_type;	/**< 填充数据类型 */
	IMP_ISP_COLOR_VALUE mask_value;  /**< 填充数据值 */
} IMPISPMaskBlockAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask)
 *
 * 设置填充参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] mask	填充参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPMaskBlockAttr block;
 *
 * if (en) {
 *		block.chx = 0;
 *		block.pinum = 0;
 *		block.mask_en = 1;
 *		block.mask_pos_top = 10;
 *		block.mask_pos_left = 100;
 *		block.mask_width = 200;
 *		block.mask_height = 200;
 *		block.mask_type = IMPISP_MASK_TYPE_YUV;
 *		block.mask_value.ayuv.y_value = 100;
 *		block.mask_value.ayuv.u_value = 100;
 *		block.mask_value.ayuv.v_value = 100;
 * } else {
 *		block.mask_en = 0;
 * }
 *
 * ret = IMP_ISP_Tuning_SetMaskBlock(IMPVI_MAIN, &block);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMaskBlock error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention mask 不能为NULL；chx 应为0~2，pinum 应为0~3，mask_type 应为 IMPISP_MASK_TYPE_RGB 或 IMPISP_MASK_TYPE_YUV。
 * @attention 启用时，位置和尺寸必须保证区域落在目标通道图像范围内。
 * @attention mask_type == IMPISP_MASK_TYPE_RGB 且启用时，当前实现会修改 mask->mask_value，把RGB值换算成YUV值后再下发。
 * @attention 当前实现缓存索引使用 chx * pinum，不是线性唯一索引；Get返回的颜色类型和值可能受该实现影响。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask)
 *
 * 获取填充参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] mask 填充参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPMaskBlockAttr attr;
 *
 * attr.chx = 0;
 * attr.pinum = 0;
 * ret = IMP_ISP_Tuning_GetMaskBlock(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetMaskBlock error !\n");
 *	return -1;
 * }
 * printf("chx:%d, pinum:%d, en:%d\n", attr.chx, attr.pinum, attr.mask_en);
 * if (attr.mask_en) {
 *		printf("top:%d, left:%d ...\n", ...);
 * }
 * @endcode
 *
 * @attention 调用前需要填写 mask->chx 和 mask->pinum；mask 不能为NULL。
 * @attention 当前实现从驱动读取块属性后，还会用SDK内部缓存覆盖 mask_type 和RGB颜色字段；缓存索引使用 chx * pinum。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask);

/**
 * 填充图片格式
 */
typedef enum {
	IMP_ISP_PIC_ARGB_8888,	/**< ARGB8888 */
	IMP_ISP_PIC_ARGB_1555,	/**< ARBG1555 */
	IMP_ISP_PIC_ARGB_1100,	/**< AC 2bit */
} IMPISPPICTYPE;

/**
 * 填充格式
 */
typedef enum {
	IMP_ISP_ARGB_TYPE_BGRA = 0,	/**< BGRA分量排列 */
	IMP_ISP_ARGB_TYPE_GBRA,		/**< GBRA分量排列 */
	IMP_ISP_ARGB_TYPE_BRGA,		/**< BRGA分量排列 */
	IMP_ISP_ARGB_TYPE_RBGA,		/**< RBGA分量排列 */
	IMP_ISP_ARGB_TYPE_GRBA,		/**< GRBA分量排列 */
	IMP_ISP_ARGB_TYPE_RGBA,		/**< RGBA分量排列 */

	IMP_ISP_ARGB_TYPE_ABGR = 8,	/**< ABGR分量排列 */
	IMP_ISP_ARGB_TYPE_AGBR,		/**< AGBR分量排列 */
	IMP_ISP_ARGB_TYPE_ABRG,		/**< ABRG分量排列 */
	IMP_ISP_ARGB_TYPE_AGRB,		/**< AGRB分量排列 */
	IMP_ISP_ARGB_TYPE_ARBG,		/**< ARBG分量排列 */
	IMP_ISP_ARGB_TYPE_ARGB,		/**< ARGB分量排列 */
} IMPISPARGBType;

/**
 * ISP OSD 图片块属性。
 */
typedef struct {
	uint8_t  pinum;		/**< 图片块编号，当前有效范围为 0~7 */
	uint8_t  osd_enable;	/**< 图片块使能，0 表示关闭并清空该块，非 0 表示启用 */
	uint16_t osd_left;	/**< 图片块左上角 X 坐标；启用时需保证 osd_left + osd_width 不越过当前裁剪宽度 */
	uint16_t osd_top;	/**< 图片块左上角 Y 坐标；启用时需保证 osd_top + osd_height 不越过当前裁剪高度 */
	uint16_t osd_width;	/**< 图片块宽度；启用时不能超过当前裁剪宽度 */
	uint16_t osd_height;	/**< 图片块高度；启用时不能超过当前裁剪高度 */
	char *osd_image;	/**< 图片缓冲区首地址；调用期间必须保持有效，是否由驱动拷贝由目标平台定义 */
	uint16_t osd_stride;	/**< 图片每行步长，单位：byte；例如 320x240 的 RGBA8888 图片应为 320 * 4 */
} IMPISPOSDBlockAttr;

/**
 * 2bit 图片模式下的 4 档调色板值。
 */
typedef struct {
	uint8_t osd_value_r[4];		/**< 2bit 像素值 0~3 对应的红色分量 */
	uint8_t osd_value_g[4];		/**< 2bit 像素值 0~3 对应的绿色分量 */
	uint8_t osd_value_b[4];		/**< 2bit 像素值 0~3 对应的蓝色分量 */
	uint8_t osd_value_alpha[4];	/**< 2bit 像素值 0~3 对应的 Alpha 分量 */
} tisp_osd_2bit_value;

/**
 * ISP OSD 组级属性。
 */
typedef struct {
	IMPISPPICTYPE osd_type;				/**< 目标组的图片格式 */
	IMPISPARGBType osd_argb_type;			/**< ARGB 图片的分量排列方式 */
	IMPISPTuningOpsMode osd_pixel_alpha_disable;    /**< 是否忽略图片中每个像素自带的 Alpha 值 */
	tisp_osd_2bit_value osd_rgb_value;		/**< osd_type 为 2bit 时使用的调色板 */
	uint8_t osd_overlap;				/**< 重叠处理开关；接口作为该 Sensor OSD 路径的全局设置 */
	uint8_t osd_group;				/**< 目标组号，当前有效范围为 0~1 */
} IMPISPOSDAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr)
 *
 * 设置 ISP OSD 的组级格式属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr 组级属性。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOSDAttr attr;
 *
 * attr.osd_type = IMP_ISP_PIC_ARGB_8888;
 * attr.osd_argb_type = IMP_ISP_ARGB_TYPE_BGRA;
 * attr.osd_pixel_alpha_disable = IMPISP_TUNING_OPS_MODE_ENABLE;
 *
 * if(ret){
 *	IMP_LOG_ERR(TAG, " error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @remark attr->osd_group 用于选择组 0 或组 1；图片格式、ARGB 排列、像素 Alpha 策略和 2bit 调色板都会写入该组。
 * @remark attr->osd_overlap 是当前 Sensor OSD 路径共享的重叠处理开关。
 *
 * @attention attr 不能为NULL；osd_type、osd_argb_type、osd_pixel_alpha_disable 应使用本头文件定义值。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用且 Tuning 正在运行。
 * @attention attr->osd_group 必须位于 0~1 范围内。
 */
int32_t IMP_ISP_Tuning_SetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr)
 *
 * 获取 ISP OSD 的组级格式属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr 组级属性。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOSDAttr attr;
 *
 * ret = IMP_ISP_Tuning_GetOSDAttr(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetOSDAttr error !\n");
 *	return -1;
 * }
 * printf("type:%d, argb_type:%d, mode:%d\n", attr.osd_type,
 * attr.osd_argb_type, attr.osd_pixel_alpha_disable);
 * @endcode
 *
 * @remark 调用前需要先在 attr->osd_group 中填写目标组号（0 或 1），返回值对应该组当前配置。
 *
 * @attention attr 不能为NULL；调用前必须先填写 attr->osd_group。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用且 Tuning 正在运行。
 * @attention attr->osd_group 必须位于 0~1 范围内。
 */
int32_t IMP_ISP_Tuning_GetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr)
 *
 * 设置 ISP OSD 图片块属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr 图片块属性。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOSDBlockAttr block;
 *
 * block.pinum = pinum;
 * block.osd_enable = enable;
 * block.osd_left = left / 2 * 2;
 * block.osd_top = top / 2 * 2;
 * block.osd_width = width;
 * block.osd_height = height;
 * block.osd_image = image;
 * block.osd_stride = stride;
 *
 * ret = IMP_ISP_Tuning_SetOSDBlock(IMPVI_MAIN, &block);
 * if(ret){
 *	imp_log_err(tag, "imp_isp_tuning_setosdblock error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @remark attr->pinum 用于选择要配置的图片块，当前有效范围为 0~7。
 * @remark 当 attr->osd_enable 非 0 时，接口会检查图片块宽高以及 left + width、top + height 是否落在当前裁剪输出范围内。
 * @remark 当 attr->osd_enable 为 0 时，接口会清空该块的已保存配置。
 *
 * @attention attr 不能为NULL。osd_image 指向的缓冲区至少必须在本次调用期间保持有效；当前用户态封装不拷贝图片内容。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用且 Tuning 正在运行。
 */
int32_t IMP_ISP_Tuning_SetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr)
 *
 * 获取 ISP OSD 图片块属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr 图片块属性。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPOSDBlockAttr attr;
 *
 * attr.pinum = 0;
 * ret = IMP_ISP_Tuning_GetOSDBlock(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetOSDBlock error !\n");
 *	return -1;
 * }
 * printf("pinum:%d, en:%d\n", attr.pinum, attr.osd_enable);
 * if (attr.osd_enable) {
 *		printf("top:%d, left:%d ...\n", ...);
 * }
 * @endcode
 *
 * @remark 调用前需要先在 attr->pinum 中填写目标图片块编号。
 * @remark 若该图片块当前未启用，返回结果中的 osd_enable 为 0，其余位置、尺寸、地址和步长字段也会被清零或置空。
 *
 * @attention attr 不能为NULL；调用前必须先填写 attr->pinum。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用且 Tuning 正在运行。
 */
int32_t IMP_ISP_Tuning_GetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr);

/**
 * 画窗功能属性
 */
typedef struct {
	uint8_t  enable;		/**< 画窗功能使能，0关闭，非0启用 */
	uint16_t left;			/**< 画窗功能横向起始点 */
	uint16_t top;			/**< 画窗功能纵向起始点 */
	uint16_t width;			/**< 画窗宽度 */
	uint16_t height;		/**< 画窗高度 */
	IMP_ISP_COLOR_VALUE color; 	/**< 画窗颜色 */
	uint8_t  line_width;	   	/**< 窗口边框宽度 */
	uint8_t  alpha;			/**< 宽口边框alpha（3bit） */
	uint8_t  msk_en;		/**< 马赛克开关 */
}IMPISPDrawWindAttr;

/**
 * 画四角窗功能属性
 */
typedef struct {
	uint8_t  enable;		   /**< 画四角窗功能使能，0关闭，非0启用 */
	uint16_t left;			   /**< 画四角窗功能横向起始点 */
	uint16_t top;			   /**< 画四角窗功能纵向起始点 */
	uint16_t width;			   /**< 画四角窗宽度 */
	uint16_t height;		   /**< 画四角窗高度 */
	IMP_ISP_COLOR_VALUE color; 	   /**< 画四角窗颜色 */
	uint8_t  line_width;	   	   /**< 画四角窗边框宽度 */
	uint8_t  alpha;			   /**< 四角窗边框alpha （3bit） */
	uint16_t extend;		   /**< 四角窗边框长度 */
	uint8_t  msk_en;		   /**< 马赛克开关 */
} IMPISPDrawRangAttr;

/**
 * 画线功能属性
 */
typedef struct {
	uint8_t  enable;			/**< 画线功能使能，0关闭，非0启用 */
	uint16_t startx;			/**< 画线横向起始点 */
	uint16_t starty;			/**< 画线纵向起始点 */
	uint16_t endx;				/**< 画线横向结束点 */
	uint16_t endy;				/**< 画线纵向结束点 */
	IMP_ISP_COLOR_VALUE color;		/**< 线条颜色 */
	uint8_t  width;				/**< 线宽 */
	uint8_t  alpha;				/**< 线条Alpha值 */
} IMPISPDrawLineAttr;

/**
 * 画遮挡功能属性
 */
typedef struct {
	uint8_t  enable;		   /**< 画遮挡功能使能，0关闭，非0启用 */
	uint16_t x;			   /**< 画遮挡横向起始点 */
	uint16_t y;			   /**< 画遮挡纵向起始点 */
	uint16_t width;			   /**< 画遮挡宽度 */
	uint16_t height;		   /**< 画遮挡高度 */
	IMP_ISP_COLOR_VALUE color;	   /**< 画遮挡颜色 */
	uint8_t  line_width;		   /**< 画遮挡边框宽度 */
	uint8_t  alpha;			   /**< 画遮挡Alpha值 */
	uint8_t  msk_en;		   /**< 马赛克开关 */
} IMPISPDrawCoverAttr;

/**
 * 画图功能类型
 */
typedef enum {
	IMP_ISP_DRAW_WIND,			/**< 画框 */
	IMP_ISP_DRAW_RANGE,			/**< 画四角窗 */
	IMP_ISP_DRAW_LINE,			/**< 画线 */
	IMP_ISP_DRAW_COVER,			/**< 画遮挡 */
} IMPISPDrawType;

/**
 * 画图功能属性
 */
typedef struct {
	uint8_t pinum;				/**< 块号(范围: 0~19) */
	uint8_t msk_size;			/**< MSK的大小(范围：8～64) */
	IMPISPDrawType type;			/**< 画图类型 */
	IMPISP_MASK_TYPE color_type;		/**< 填充数据类型 */
	union {
		IMPISPDrawWindAttr wind;	/**< 画框属性 */
		IMPISPDrawRangAttr rang;	/**< 画四角窗属性 */
		IMPISPDrawLineAttr line;	/**< 画线属性 */
		IMPISPDrawCoverAttr cover;	/**< 画遮挡属性 */
	} cfg;					/**< 画图属性 */
} IMPISPDrawBlockAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr)
 *
 * 设置绘图功能参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	绘图功能参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPDrawBlockAttr block;
 *
 * block.pinum = pinum;
 * block.type = (IMPISPDrawType)2;
 * block.color_type = (IMPISP_MASK_TYPE)ctype;
 * block.cfg.line.enable = en;
 * block.cfg.line.startx = left / 2 * 2;
 * block.cfg.line.starty = top / 2 * 2;
 * block.cfg.line.endx = w / 2 * 2;
 * block.cfg.line.endy = h / 2 * 2;
 * block.cfg.line.color.ayuv.y_value = y;
 * block.cfg.line.color.ayuv.u_value = u;
 * block.cfg.line.color.ayuv.v_value = v;
 * block.cfg.line.width = lw / 2 * 2;
 * block.cfg.line.alpha = alpha;
 * IMP_ISP_Tuning_SetDrawBlock(IMPVI_MAIN, &block);
 *
 * IMPISPDrawBlockAttr block;
 *
 * block.pinum = pinum;
 * block.type = (IMPISPDrawType)0;
 * block.color_type = (IMPISP_MASK_TYPE)ctype;
 * block.cfg.wind.enable = en;
 * block.cfg.wind.left = left / 2 * 2;
 * block.cfg.wind.top = top / 2 * 2;
 * block.cfg.wind.width = w / 2 * 2;
 * block.cfg.wind.height = h / 2 * 2;
 * block.cfg.wind.color.ayuv.y_value = y;
 * block.cfg.wind.color.ayuv.u_value = u;
 * block.cfg.wind.color.ayuv.v_value = v;
 * block.cfg.wind.line_width = lw / 2 * 2;
 * block.cfg.wind.alpha = alpha;
 *
 * IMP_ISP_Tuning_SetDrawBlock(IMPVI_MAIN, &block);
 * IMPISPDrawBlockAttr block;
 *
 * block.pinum = pinum;
 * block.type = (IMPISPDrawType)1;
 * block.color_type = (IMPISP_MASK_TYPE)ctype;
 * block.cfg.rang.enable = en;
 * block.cfg.rang.left = left / 2 * 2;
 * block.cfg.rang.top = top / 2 * 2;
 * block.cfg.rang.width = w / 2 * 2;
 * block.cfg.rang.height = h / 2 * 2;
 * block.cfg.rang.color.ayuv.y_value = y;
 * block.cfg.rang.color.ayuv.u_value = u;
 * block.cfg.rang.color.ayuv.v_value = v;
 * block.cfg.rang.line_width = lw / 2 * 2;
 * block.cfg.rang.alpha = alpha;
 * block.cfg.rang.extend = extend / 2 * 2;
 *
 * IMP_ISP_Tuning_SetDrawBlock(IMPVI_MAIN, &block);
 * @endcode
 *
 * @attention attr 不能为NULL，type 应为 IMP_ISP_DRAW_WIND/RANGE/LINE/COVER，color_type 应为 IMPISP_MASK_TYPE_RGB 或 IMPISP_MASK_TYPE_YUV。
 * @attention PRJ007不支持 IMP_ISP_DRAW_COVER；PRJ008、PRJ009/PRJ010需结合目标驱动能力使用该类型。
 * @attention color_type == IMPISP_MASK_TYPE_RGB 且对应图元启用时，当前实现会把RGB颜色按BT.601公式换算成YUV后下发。
 * @attention 绘制坐标、尺寸、线宽、alpha和块号范围必须落在目标图像和驱动能力范围内。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_SetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr)
 *
 * 获取绘图功能参数.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr  绘图功能参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPDrawBlockAttr attr;
 *
 * attr.pinum = 0;
 * ret = IMP_ISP_Tuning_GetDrawBlock(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetDrawBlock error !\n");
 *	return -1;
 * }
 * printf("pinum:%d, type:%d, color type:%d\n", attr.pinum, attr.type, attr.color_type);
 * switch (attr.type) {
 *		case IMP_ISP_DRAW_WIND:
 *			printf("enable:%d\n", attr.cfg.wind.enable);
 *			if (attr.cfg.wind.enable) {
 *				printf("left:%d, ...\n", ...);
 *			}
 *			break;
 *		case IMP_ISP_DRAW_RANGE:
 *			printf("enable:%d\n", attr.cfg.rang.enable);
 *			if (attr.cfg.rang.enable) {
 *				printf("left:%d, ...\n", ...);
 *			}
 *			break;
 *		case IMP_ISP_DRAW_LINE:
 *			printf("enable:%d\n", attr.cfg.line.enable);
 *			if (attr.cfg.line.enable) {
 *				printf("left:%d, ...\n", ...);
 *			}
 *			break;
 *		default:
 *			break;
 * }
 * @endcode
 *
 * @attention attr 不能为NULL；调用前需要至少填写目标 pinum，驱动返回后当前实现还会用SDK内部缓存补回颜色类型和RGB颜色字段。
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 */
int32_t IMP_ISP_Tuning_GetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr);

/**
 * Tuning bin文件功能属性
 */
typedef struct {
	IMPISPTuningOpsMode enable;		/**< 切换bin功能开关，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
    IMPISPBinMode mode;				/**< 切换bin模式选择，必须小于 IMPISP_BIN_MODE_BUTT */
	char bname[128];			/**< bin文件的绝对路径；enable 为 IMPISP_TUNING_OPS_MODE_ENABLE 时必须填写有效NUL结尾字符串 */
} IMPISPBinAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SwitchBin(IMPVI_NUM num, IMPISPBinAttr *attr)
 *
 * 切换Bin文件.
 *
 * @param[in] num	   对应的Sensor槽位编号
 * @param[in] attr	   需要切换的bin文件属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPBinAttr attr;
 * char name[] = "/etc/sensor/xxx-PRJ009.bin";
 *
 * attr.enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 * attr.mode = IMPISP_BIN_MODE_DAY;
 * strncpy(attr.bname, name, sizeof(attr.bname) - 1);
 * attr.bname[sizeof(attr.bname) - 1] = '\0';
 * ret = IMP_ISP_Tuning_SwitchBin(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SwitchBin error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_Open 和 IMP_ISP_EnableTuning 已被调用。
 * @attention attr 不能为NULL；num 必须为有效Sensor槽位。当前实现会在参数检查前访问 ispdev->bin[num]，不能依赖接口层安全拦截非法 num 或未Open状态。
 * @attention 调用方必须保证 attr->mode < IMPISP_BIN_MODE_BUTT。
 * @attention attr->enable 建议只使用 IMPISP_TUNING_OPS_MODE_DISABLE 或 IMPISP_TUNING_OPS_MODE_ENABLE。使能时会检查并记录 bname，随后触发bin更新和LDC在线bin更新；禁用时会清空对应模式的active bin，如果禁用模式不是当前active mode则直接返回成功。
 */
int32_t IMP_ISP_Tuning_SwitchBin(IMPVI_NUM num, IMPISPBinAttr *attr);

/**
 * WDR输出模式
 */
typedef enum {
	IMPISP_WDR_OUTPUT_MODE_FUS_12BIT_FRAME,		/**< 12bit混合模式 */
	IMPISP_WDR_OUTPUT_MODE_LONG_FRAME,		/**< 长帧模式 */
	IMPISP_WDR_OUTPUT_MODE_SHORT_FRAME,		/**< 短帧模式 */
	IMPISP_WDR_OUTPUT_MODE_FUS_16BIT_FRAME,		/**< 16bit混合模式 */
	IMPISP_WDR_OUTPUT_MODE_BUTT,			/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPWdrOutputMode;

/**
 * @fn int32_t IMP_ISP_Tuning_SetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode)
 *
 * 设置WDR图像输出模式。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] mode	输出模式.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWdrOutputMode mode;
 *
 * mode = IMPISP_WDR_OUTPUT_MODE_FUS_12BIT_FRAME;
 * ret = IMP_ISP_Tuning_SetWdrOutputMode(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetWdrOutputMode error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 仅在WDR模式下使用有效。
 * @attention mode 不能为NULL，*mode 必须小于 IMPISP_WDR_OUTPUT_MODE_BUTT。
 * @attention PRJ008不支持此接口；不要在PRJ008平台依赖该接口配置WDR输出模式。
 * @attention PRJ007、PRJ009/PRJ010平台需结合WDR运行模式和驱动能力使用。
 */
int32_t IMP_ISP_Tuning_SetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode);

/**
 * @fn int32_t IMP_ISP_Tuning_GetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode)
 *
 * 获取WDR图像输出模式。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] mode	输出模式.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPWdrOutputMode mode;
 *
 * ret = IMP_ISP_Tuning_GetWdrOutputMode(IMPVI_MAIN, &mode);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetWdrOutputMode error !\n");
 *	return -1;
 * }
 * printf("wdr output mode:%d\n", mode);
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention 仅在WDR模式下使用有效。
 * @attention mode 不能为NULL；PRJ008不支持此接口，不会返回有效WDR输出模式。
 * @attention PRJ007、PRJ009/PRJ010平台需结合WDR运行模式和驱动能力解释返回值。
 */
int32_t IMP_ISP_Tuning_GetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode);

/**
 * 丢帧参数
 */
typedef struct {
	IMPISPTuningOpsMode enable;	/**< 使能标志，建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint8_t lsize;			/**< 一个周期的最大帧序号；普通丢帧接口范围0~31，单次丢帧接口范围0~15 */
	uint32_t fmark;			/**< 位标志，低 lsize + 1 位有效；1输出，0丢弃 */
} IMPISPFrameDrop;

/**
 * 丢帧属性
 */
typedef struct {
	IMPISPFrameDrop fdrop[3];	/**< 各个通道的丢帧参数 */
} IMPISPFrameDropAttr;

/**
 * @fn int32_t IMP_ISP_SetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * 设置丢帧属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	丢帧属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 每接收(lsize+1)帧就会丢(fmark低 lsize + 1 位中为0的帧)。
 * @remark 例如：lsize=3,fmark=0x5(每4帧丢第2和第4帧)
 *
 * @code
 * int i;
 * int ret = 0;
 * IMPISPFrameDropAttr attr;
 *
 * for (i=0; i<3; i++) {
 *	   if (en[i]) {
 *		   attr.fdrop[i].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 *		   attr.fdrop[i].lsize = 3;
 *		   attr.fdrop[i].fmark = 0x5;
 *	   } else {
 *		   attr.fdrop[i].enable = IMPISP_TUNING_OPS_MODE_DISABLE;
 *	   }
 *
 * }
 * ret = IMP_ISP_SetFrameDrop(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_SetFrameDrop error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_Open 已被调用。
 * @attention attr 不能为NULL；enable 建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE，lsize 必须不大于31。
 * @attention 此接口会根据Sensor FPS估算内部丢帧FPS；Sensor FPS必须为有效值。
 */
int32_t IMP_ISP_SetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * 获取丢帧属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	丢帧属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 每接收(lsize+1)帧就会丢(fmark低 lsize + 1 位中为0的帧)。
 * @remark 例如：lsize=3,fmark=0x5(每4帧丢第2和第4帧)
 *
 * @code
 * int i;
 * int ret = 0;
 * IMPISPFrameDropAttr attr;
 *
 * ret = IMP_ISP_GetFrameDrop(IMPVI_MAIN, &attr);
 * if(ret){
 *	   IMP_LOG_ERR(TAG, "IMP_ISP_GetFrameDrop error !\n");
 *	   return -1;
 * }
 * for (i=0; i<3; i++) {
 *	   printf("ch:%d, enable:%d\n", i, attr.fdrop[i].enable);
 *	   if (attr.fdrop[i].enable) {
 *		   printf("lsize:%d, fmark:0x%x\n", ...);
 *	   }
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_Open 已被调用。
 * @attention attr 不能为NULL；此接口直接返回驱动中的三个通道丢帧属性。
 * @attention 输出只反映驱动当前配置，不表示已经丢弃了多少帧；若需要临时丢帧一轮，应使用
 * @ref IMP_ISP_SetFrameDropOnce / @ref IMP_ISP_GetFrameDropOnce。
 */
int32_t IMP_ISP_GetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * 缩放模式
 */
typedef enum {
			IMPISP_SCALER_FITTING_CRUVE,	/**< 曲线拟合缩放模式 */
			IMPISP_SCALER_FIXED_WEIGHT,	/**< 固定权重缩放模式 */
			IMPISP_SCALER_BUTT,     	/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPScalerMode;

/**
 * 缩放效果参数
 */
typedef struct {
			uint8_t chx;	/**< 通道号，范围0~2 */
			IMPISPScalerMode mode;	/**< 缩放方法，必须小于 IMPISP_SCALER_BUTT */
			uint8_t level;	/**< 缩放清晰度等级，范围0~128 */
} IMPISPScalerLvAttr;

/**
 * @fn IMP_ISP_Tuning_SetScalerLv(IMPVI_NUM num, IMPISPScalerLvAttr *attr)
 *
 * Set Scaler 缩放的方法及等级.
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	mscaler等级属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPScalerLvAttr attr;
 *
 * attr.chx = 0;
 * attr.mode = IMPISP_SCALER_FIXED_WEIGHT;
 * attr.level = 64;
 * ret = IMP_ISP_Tuning_SetScalerLv(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetScalerLv error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention attr 不能为NULL；chx、mode、level 必须按结构体字段范围填写。
 */
int32_t IMP_ISP_Tuning_SetScalerLv(IMPVI_NUM num, IMPISPScalerLvAttr *attr);

/**
 * @fn IMP_ISP_StartNightMode(IMPVI_NUM num)
 *
 * 起始夜视模式.
 *
 * @param[in] num	对应的Sensor槽位编号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 *
 * ret = IMP_ISP_StartNightMode(IMPVI_MAIN);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_StartNightMode error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 使用范围：IMP_ISP_Open 之后、IMP_ISP_AddSensor 之前；当前实现要求目标Sensor槽位仍处于Open状态，AddSensor之后调用会返回状态错误。
 * @attention 当前实现会在参数检查前访问 ispdev->bin[num]，调用方必须保证 num 为有效Sensor槽位且ISP已Open。
 * @attention 此接口根据当前active bin模式切到夜间bin：日间/夜间线性模式切到 IMPISP_BIN_MODE_NIGHT，日间/夜间WDR模式切到 IMPISP_BIN_MODE_NIGHT_WDR；其它模式返回错误。
 */
int32_t IMP_ISP_StartNightMode(IMPVI_NUM num);

/**
 * ISP 输出复用源类型。
 */
typedef enum {
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA0,	/**< 固定 ISP DMA 输出 0；接口仅支持查询，手动设置不会生效 */
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA1,	/**< 固定 ISP DMA 输出 1；接口仅支持查询，手动设置不会生效 */
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA2,	/**< 固定 ISP DMA 输出 2；接口仅支持查询，手动设置不会生效 */
	TX_ISP_INTERNAL_CHANNEL_ISP_IR,		/**< ISP IR 输出；仅在Sensor支持IR输出时可用 */
	TX_ISP_INTERNAL_CHANNEL_VIC_DMA0,	/**< MIPIbypass输出 0；使用时需同时填写 vc_index */
	TX_ISP_INTERNAL_CHANNEL_VIC_DMA1,	/**< MIPIbypass输出 1；使用时需同时填写 vc_index */
	TX_ISP_INTERNAL_CHANNEL_VIC_BUTT,	/**< 哨兵值，仅用于参数范围检查，不能作为实际配置值 */
} IMPISPInternalChnType;

/**
 * 单个 ISP 输出通道的复用源配置。
 */
typedef struct {
	IMPISPInternalChnType type;	/**< 该输出通道绑定的复用源类型 */
	uint8_t vc_index;		/**< 选择bypass源时对应的 MIPI 虚拟通道号；其他类型下忽略 */
} IMPISPInternalChn;

/**
 * 三路 ISP 外部输出的复用源映射关系。
 */
typedef struct {
	IMPISPInternalChn ch[3];	/**< ch[0..2] 分别对应三路 ISP 外部输出的复用源配置 */
} IMPISPInternalChnAttr;

/**
 * @fn int32_t IMP_ISP_SetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr)
 *
 * 设置三路 ISP 外部输出的复用源映射关系。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr 输出映射属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 建议先调用 IMP_ISP_GetInternalChnAttr 获取当前配置，再按需修改后回写。
 * @remark TX_ISP_INTERNAL_CHANNEL_ISP_DMA0/1/2 为固定输出源，接口仅支持查询，手动设置不会生效。
 * @remark 同一个复用源不能同时绑定到多个外部输出通道。
 * @remark 选择 TX_ISP_INTERNAL_CHANNEL_VIC_DMA0/1 时，应同时填写对应的 vc_index。
 * @remark 使用 TX_ISP_INTERNAL_CHANNEL_ISP_IR 前，请先确认Sensor支持IR输出。
 *
 * @attention 建议在完成 ISP/System初始化后、FrameSource对应输出通道初始化前完成配置。
 * @attention attr 不能为NULL；type 必须小于 TX_ISP_INTERNAL_CHANNEL_VIC_BUTT，vc_index 和源唯一性必须符合驱动多输出映射能力，调用方应先Get再改。
 */
int32_t IMP_ISP_SetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr)
 *
 * 获取三路 ISP 外部输出当前使用的复用源映射关系。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr 输出映射属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 返回结果可作为后续 IMP_ISP_SetInternalChnAttr 的修改模板。
 *
 * @attention 接口需要 ISP 设备已经完成打开/初始化；建议在 IMP_System_Init 之后调用。
 * @attention attr 不能为NULL；此接口直接返回驱动当前映射，可作为后续Set的模板。
 */
int32_t IMP_ISP_GetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr);

#define MAXSUPCHNMUN 4	/*ISPOSD最大支持4个通道*/
#define MAXISPOSDPIC 8	/*ISPOSD每个通道支持绘制的最大图片个数,目前最大只支持8个*/

/**
 * 区域状态
 */
typedef enum {
	IMP_ISP_OSD_RGN_FREE,	/**< ISPOSD区域未创建或已释放 */
	IMP_ISP_OSD_RGN_BUSY,	/**< ISPOSD区域已创建 */
}IMPIspOsdRngStat;

/**
 * 模式选择
 */
typedef enum {
	ISP_OSD_REG_INV		  = 0, /**< 未定义的 */
	ISP_OSD_REG_PIC		  = 1, /**< ISP绘制图片*/
}IMPISPOSDType;
typedef struct IMPISPOSDNode IMPISPOSDNode;

/**
   * 填充功能通道属性
	*/
typedef struct {
	IMPISPOSDAttr chnOSDAttr;			/**< 填充功能通道属性 共两组(pic中的pinum 0~3为一组, 4~7为一组, 通过该参数group属性区分 */
	IMPISPOSDBlockAttr pic;				/**< 填充图片属性，每个通道最多可以填充8张图片 */
} IMPISPOSDSingleAttr;

/**
 * ISPOSD属性集合
 */
typedef struct {
	IMPISPOSDType type;	/**< ISPOSD区域类型 */
	union {
	IMPISPOSDSingleAttr stsinglepicAttr;	/**< pic类型的ISPOSD属性 */
	};
}IMPIspOsdAttrAsm;

/**
 * @fn int IMP_ISP_Tuning_SetOsdPoolSize(int size)
 *
 * 创建ISPOSD使用的rmem内存大小
 *
 * @param[in] size ISPOSD使用的rmem内存大小
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 应在初始化或使用ISPOSD区域前配置该内存池大小。
 *
 * @attention 内存池大小需要覆盖应用中所有ISP OSD图片区域的内存需求。
 */
int IMP_ISP_Tuning_SetOsdPoolSize(int size);

/**
 * @fn int IMP_ISP_Tuning_CreateOsdRgn(int chn,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 创建ISPOSD区域
 *
 * @param[in] chn 需要创建ISPOSD的Sensor标号，范围0~3
 * @param[in] pIspOsdAttr 预留的ISPOSD属性指针
 *
 * @retval >=0 成功，返回区域句柄号
 * @retval <0 失败
 *
 * @remarks 该接口只分配ISP OSD区域句柄；显示前应通过
 * @ref IMP_ISP_Tuning_SetOsdRgnAttr 设置区域属性。
 *
 * @attention 当前创建流程中 pIspOsdAttr 为预留参数，建议传入NULL。
 * 空闲区域节点不足时创建失败；调用方必须把 chn 限制为有效sensor下标。
 */
int IMP_ISP_Tuning_CreateOsdRgn(int chn,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_SetOsdRgnAttr(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 设置ISPOSD 通道区域的属性
 *
 * @param[in] chn 需要设置ISPOSD的Sensor标号，范围0~3
 * @param[in] handle ISPOSD区域句柄
 * @param[in] pIspOsdAttr ISPOSD属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 输入图片数据会被复制到SDK持有的rmem中，因此该接口返回后调用者
 * 可以释放自己的源缓冲。
 * @remarks 已配置区域不支持动态改变图片尺寸；尺寸变化时应销毁后重新创建。
 *
 * @attention pIspOsdAttr 必须有效，当前仅支持图片类型ISP OSD区域。
 * 配置后需调用 @ref IMP_ISP_Tuning_ShowOsdRgn 才会应用到ISP输出。
 */
int IMP_ISP_Tuning_SetOsdRgnAttr(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_GetOsdRgnAttr(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 获取ISPOSD 通道号中的区域属性
 *
 * @param[in] chn 需要获取ISPOSD属性的Sensor标号，范围0~3
 * @param[in] handle ISPOSD区域句柄
 * @param[out] pIspOsdAttr ISPOSD属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 成功时会将SDK保存的ISP OSD区域属性复制到 pIspOsdAttr。
 *
 * @attention pIspOsdAttr 必须是有效输出指针。
 */
int IMP_ISP_Tuning_GetOsdRgnAttr(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_ShowOsdRgn( int chn,int handle, int showFlag)
 *
 * 设置ISPOSD通道号中的handle对应的显示状态
 *
 * @param[in] chn 需要使能/关闭ISPOSD显示的Sensor标号，范围0~3
 * @param[in] handle ISPOSD区域句柄
 * @param[in] showFlag 使能ISPOSD显示，0表示隐藏，非0表示显示
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该接口会更新显示状态，并将当前区域属性应用到ISP输出。
 * @remarks 同类图片区域发生重叠时，SDK可能临时关闭后面的区域以避免异常叠加输出。
 *
 * @attention 显示前应先创建并配置区域。
 */
int IMP_ISP_Tuning_ShowOsdRgn(int chn,int handle, int showFlag);

/**
 * @fn int IMP_ISP_Tuning_DestroyOsdRgn(int chn,int handle)
 *
 * 销毁通道中对应的handle节点
 *
 * @param[in] chn 需要销毁ISPOSD区域的Sensor标号，范围0~3
 * @param[in] handle ISPOSD区域句柄
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 如果区域仍处于显示状态，该接口会先隐藏区域，再释放SDK持有的图片
 * 缓冲并将区域节点放回空闲链表。
 *
 * @attention 销毁成功后不要继续使用该区域句柄。
 */
int IMP_ISP_Tuning_DestroyOsdRgn(int chn,int handle);

/**
 * CSCCR工作模式。
 */
typedef enum {
	IMPISP_TUNING_CSCCR_DEFAULT_MODE,	 /**< 默认模式 */
	IMPISP_TUNING_CSCCR_STRETCH_MODE,	 /**< STRETCH模式 */
	IMPISP_TUNING_CSCCR_COMPRESS_MODE,	 /**< COMPRESS模式 */
	IMPISP_TUNING_CSCCR_CUSTOMER_MODE,	 /**< 自定义模式 */
} IMPISPCsccrMode;

/**
 * CSCCR自定义亮度/色度映射阈值。
 */
typedef struct{
	uint8_t input_y_min;	/**< 输入Y最小值 */
	uint8_t input_y_max;	/**< 输入Y最大值 */
	uint8_t output_y_min;	/**< 输出Y最小值 */
	uint8_t output_y_max;	/**< 输出Y最大值 */
	uint8_t input_uv_min;	/**< 输入UV最小值 */
	uint8_t input_uv_max;	/**< 输入UV最大值 */
	uint8_t output_uv_min;	/**< 输出UV最小值 */
	uint8_t output_uv_max;	/**< 输出UV最大值 */
}IMPISPCsccrValue;

/**
 * CSCCR模式及自定义参数。
 */
typedef struct {
	IMPISPCsccrMode mode;		/**< CSCCR工作模式；没有公开 *_BUTT，调用方只能传上面列出的4个枚举值 */
	IMPISPCsccrValue parameters;	/**< 自定义模式下使用的映射参数；每个字段单位为Y/UV码值，范围由uint8_t限定为0~255 */
}IMPISPCsccrModeAttr;

/**
 * @fn int32_t IMP_ISP_SetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);
 *
 * 设置CSCR的工作模式（注意：parameters只有在自定义模式下才需要配置，其他模式不需要去设置参数）
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	通道属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用，目标Sensor对应的tuning状态必须为RUN。
 * @attention attr 不能为NULL；mode 必须使用公开枚举值，自定义阈值大小关系必须符合驱动能力。
 * @attention Set会覆盖CSCCR完整配置；只修改部分字段时建议先Get，再修改目标字段后Set。
 */
int32_t IMP_ISP_SetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	通道属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用，目标Sensor对应的tuning状态必须为RUN。
 * @attention attr 不能为NULL；成功时驱动返回的完整CSCCR配置会写入该结构体。
 */
int32_t IMP_ISP_GetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);

/**
 * AWB色温倾向调节
 */
typedef struct {
	uint16_t thres_lm;	/**< AWB 色温倾向调节的中低CT阈值，单位K；大于该阈值为中色温，低于该阈值为低色温 */
	uint16_t thres_hm;	/**< AWB 色温倾向调节的中高CT阈值，单位K；大于该阈值为高色温，低于该阈值为中色温 */
	IMPISPAWBGain gain_h; /**< AWB 色温倾向调节的高色温段增益偏移 */
	IMPISPAWBGain gain_m; /**< AWB 色温倾向调节的中色温段增益偏移 */
	IMPISPAWBGain gain_l; /**< AWB 色温倾向调节的低色温段增益偏移 */
} IMPISPAwbCtTrendOffset;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset)
 *
 * 设置AWB色温倾向调节
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] offset	倾向参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用，目标Sensor对应的tuning状态必须为RUN。
 * @attention offset 不能为NULL；阈值顺序和增益范围必须符合驱动能力。
 * @attention Set会覆盖完整AWB色温倾向配置；只修改部分字段时建议先Get，再修改目标字段后Set。
 */
int32_t IMP_ISP_Tuning_SetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset)
 *
 * 获取AWB色温倾向调节
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] offset	倾向参数
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning 已被调用，目标Sensor对应的tuning状态必须为RUN。
 * @attention offset 不能为NULL；成功时驱动返回的完整AWB色温倾向配置会写入该结构体。
 */
int32_t IMP_ISP_Tuning_GetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset);

/**
 * LDC参数
 */
typedef struct {
	uint32_t width;		/**< LDC处理宽度 */
	uint32_t height;	/**< LDC处理高度 */
	uint32_t y_str;		/**< Y分量行步长 */
	uint32_t uv_str;	/**< UV分量行步长 */
	uint32_t k1_x;		/**< X方向k1校正系数 */
	uint32_t k2_x;		/**< X方向k2校正系数 */
	uint32_t k1_y;		/**< Y方向k1校正系数 */
	uint32_t k2_y;		/**< Y方向k2校正系数 */
	uint32_t r2_rep;	/**< R2_REP参数 */
	uint32_t len_cofe;	/**< 长度系数参数 */
	int16_t y_shift_lut[256];	/**< Y分量位移LUT */
	int16_t uv_shift_lut[256];	/**< UV分量位移LUT */
	uint32_t reserve[32];		/**< 保留字段 */
} IMPISPLDCParams;

/**
 * LDC优先级
 */
typedef enum {
	IMPISP_LDC_PRIOY_FIRST,		/**< 高优先级 */
	IMPISP_LDC_PRIOY_SECOND,	/**< 中优先级 */
	IMPISP_LDC_PRIOY_THIRD,		/**< 低优先级 */
	IMPISP_LDC_PRIOY_BUTT,		/**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPLDCPriorityType;

/**
 * LDC初始化通道属性
 */
typedef struct {
	IMPISPOpsMode mode;		/**< 模块开关 */
	IMPISPOpsMode enable;		/**< 使能开关 */
	IMPISPLDCPriorityType prioy;	/**< 优先级 */
	IMPISPLDCParams params;		/**< 参数 */
} IMPISPLDCInitChAttr;

/**
 * LDC初始化属性
 */
typedef struct {
	IMPISPLDCInitChAttr cattr[3];	/**< LDC初始化通道属性数组 */
} IMPISPLDCInitAttr;

/**
 * @fn int32_t IMP_ISP_LDC_INIT(IMPVI_NUM num, IMPISPLDCInitAttr *attr)
 *
 * LDC模块初始化
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] attr	属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPLDCInitAttr attr;
 * int32_t ret = 0;
 *
 * attr.cattr[0].mode = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[0].enable = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[0].prioy = IMPISP_LDC_PRIOY_FIRST;
 * memcpy(&attr.cattr[0].params, &ldc_default_params[0], sizeof(IMPISPLDCParams));
 *
 * attr.cattr[1].mode = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[1].enable = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[1].prioy = IMPISP_LDC_PRIOY_FIRST;
 * memcpy(&attr.cattr[1].params, &ldc_default_params[0], sizeof(IMPISPLDCParams));
 *
 * ret = IMP_ISP_LDC_INIT(IMPVI_MAIN, &attr);
 * @endcode
 *
 * @attention 此接口已经废弃，禁止新代码调用；attr 中的LDC初始化参数不作为有效配置入口。
 * @attention 需要配置LDC时使用后续LDC属性接口，并确认目标SDK实际支持对应LDC流程。
 */
int32_t IMP_ISP_LDC_INIT(IMPVI_NUM num, IMPISPLDCInitAttr *attr); //接口已经弃用，禁止使用。

/**
 * LDC通道属性
 */
typedef struct {
	IMPISPOpsMode enable;		/**< 使能开关 */
	IMPISPLDCPriorityType prioy;	/**< 优先级 */
	IMPISPLDCParams params;		/**< 参数 */
} IMPISPLDCChannelAttr;

/**
 * LDC属性
 */
typedef struct {
	IMPISPLDCChannelAttr cattr[3];	/**< LDC通道属性数组 */
} IMPISPLDCAttr;

/**
 * @fn int32_t IMP_ISP_LDC_GetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr)
 *
 * 获取LDC属性
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] attr	属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPLDCAttr attr;
 * int32_t ret = 0;
 *
 * ret = IMP_ISP_LDC_GetAttr(IMPVI_MAIN, &attr);
 * @endcode
 *
 * @attention 在IMP_ISP_Open之后调用。
 * @attention 此接口已经弃用，禁止使用。
 */
int32_t IMP_ISP_LDC_GetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr);

/**
 * @fn int32_t IMP_ISP_LDC_SetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr)
 *
 * 设置LDC属性
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] attr	属性结构体
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPLDCAttr attr;
 * int32_t ret = 0;
 *
 * ret = IMP_ISP_LDC_GetAttr(IMPVI_MAIN, &attr);
 *
 * attr.cattr[0].enable = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[0].prioy = IMPISP_LDC_PRIOY_FIRST;
 * memcpy(&attr.cattr[0].params, &ldc_default_params[0], sizeof(IMPISPLDCParams));
 *
 * attr.cattr[1].enable = IMPISP_OPS_MODE_ENABLE;
 * attr.cattr[1].prioy = IMPISP_LDC_PRIOY_FIRST;
 * memcpy(&attr.cattr[1].params, &ldc_default_params[0], sizeof(IMPISPLDCParams));
 *
 * ret = IMP_ISP_LDC_SetAttr(IMPVI_MAIN, &attr);
 * @endcode
 *
 * @attention 在IMP_ISP_Open之后调用。
 * @attention 此接口已经弃用，禁止使用。
 */
int32_t IMP_ISP_LDC_SetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr);

/**
 * PM运行模式。
 */
typedef enum {
    TISP_NORMAL_MODE = 0,	/**< 普通连续输出模式 */
    TISP_AOV_MODE,		/**< 低功耗/单帧风格的AOV模式 */
} IMPISPPMAttr;

/**
 * @fn int32_t IMP_ISP_PM_SetMode(IMPVI_NUM num, IMPISPPMAttr *attr);
 *
 * 设置PM模式
 *
 * @param[in] num 需要配置PM模式的Sensor槽位；双摄共用模式时传0即可
 * @param[in] attr 目标PM模式（TISP_NORMAL_MODE 或 TISP_AOV_MODE）
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 在非PRJ007 V系列平台上，切换到 TISP_AOV_MODE 会在内部启用ISP的one-shot/AOV路径，并可能触发一次one-shot tick；切回 TISP_NORMAL_MODE 时则恢复普通驱动路径。
 *
 * @attention 单摄场景配置一次即可；双摄场景下PM模式为全局状态，建议在流已经准备好后仅通过Sensor0进行配置。
 * @attention attr 不能为NULL，取值只能为 TISP_NORMAL_MODE 或 TISP_AOV_MODE；num 必须为有效Sensor槽位。
 * @attention PRJ007 V系列平台要求目标Sensor已经处于Run状态；非PRJ007 V系列平台要求ISP已Open，并通过 IMP_ISP_GET_DriverMode 查询当前驱动模式。
 * @attention 非PRJ007 V系列平台切换模式时，IMP_ISP_PM_SetOneByOneCallback 注册的回调会在本函数调用线程内同步执行；回调返回后才继续one-shot enable/tick/disable流程。
 */
int32_t IMP_ISP_PM_SetMode(IMPVI_NUM num, IMPISPPMAttr *attr);

/**
 * @fn int32_t IMP_ISP_PM_GetMode(IMPVI_NUM num, IMPISPPMAttr *attr);
 *
 * 获取PM模式
 *
 * @param[in] num 需要查询PM模式的Sensor槽位；双摄共用模式时传0即可
 * @param[out] attr 返回当前PM模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 在PRJ007 V系列平台上，该接口从Sensor的PM控制路径读取当前状态；在其他支持平台上，则根据当前ISP驱动模式推导结果。
 *
 * @attention 双摄场景下，建议仅查询Sensor0，因为两路共用同一PM状态。
 * @attention attr 不能为NULL；PRJ007 V系列平台要求目标Sensor已经处于Run状态，非PRJ007 V系列平台要求ISP已Open。
 */
int32_t IMP_ISP_PM_GetMode(IMPVI_NUM num, IMPISPPMAttr *attr);

/**
 * @fn int32_t IMP_ISP_PM_WaitAllDone(IMPISPOpsMode *mode);
 *
 * 等待all done 的信号量
 *
 * @param[in] mode 兼容性保留参数；接口不会解引用该指针，仅为保持API形态保留
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 该接口会在主运行Sensor路径上等待PM/all-done握手完成后再返回。
 *
 * @attention 仅在主Sensor流已经处于运行状态时调用；双摄场景下仍通过主路完成等待。
 * @attention 必须在 IMP_ISP_Open 成功之后调用；mode 为保留参数。
 * @attention 此接口无用户可配置超时参数，阻塞等待和返回码由底层 TISP_VIDIOC_SET_PM_ALL_DONE ioctl 决定。
 */
int32_t IMP_ISP_PM_WaitAllDone(IMPISPOpsMode *mode);

/**
 * @fn int32_t IMP_ISP_HB_GetAttr(IMPVI_NUM num, uint16_t *time);
 *
 * 获取双摄情况下主次摄之间hb大小
 *
 * @param[in] num 需要查询HB间隔的Sensor槽位
 * @param[out] time 返回HB间隔值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 该接口通过ISP调试路径读取当前双摄主次路之间的HB间隔配置。
 *
 * @attention 仅应在ISP调试已经开启、且相关双摄链路处于可用状态时调用。
 */
int32_t IMP_ISP_HB_GetAttr(IMPVI_NUM num, uint16_t *time);

/**
 * @fn int32_t IMP_ISP_HB_SetAttr(IMPVI_NUM num, uint16_t *time);
 *
 * 设置双摄情况下主次摄之间hb大小
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] time Double HB时间参数指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * @endcode
 *
 * @attention time 不能为NULL；在使用这个函数之前，IMP_ISP_EnableTuning 已被调用。
 * @attention HB取值单位、范围和平台支持由目标SDK驱动/调试路径定义，调用方必须按目标平台能力填写。
 */
int32_t IMP_ISP_HB_SetAttr(IMPVI_NUM num, uint16_t *time);

/**
 * 人脸功能属性
 */
typedef struct {
	IMPISPTuningOpsMode enable; /**< 人脸功能开关；应使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	unsigned int left;   /**< 人脸区域左起始点，单位pixel */
	unsigned int top;    /**< 人脸区域上起始点，单位pixel */
	unsigned int right;  /**< 人脸区域右结束点，单位pixel，应大于left */
	unsigned int bottom; /**< 人脸区域下结束点，单位pixel，应大于top */
	unsigned int target; /**< 人脸区域目标亮度；AE说明中建议10~200 */
} IMPISPFaceAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *gaeattr)
 *
 * 获取人脸曝光功能参数.
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] gaeattr  face ae参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPFaceAttr attr;
 * int ret=0;
 * attract.enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 * ret = IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM ,&saeattr);
 * @endcode
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention gaeattr 不能为NULL；成功时驱动返回的完整Face AE配置会写入该结构体。
 */
int32_t IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *gaeattr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *saeattr)
 *
 * 设置人脸曝光功能参数。
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] saeattr  face ae参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPFaceAttr attr;
 * int ret=0;
 * attract.enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 * attr.left = 10;
 * attr.top = 20;
 * attr.right = 30;
 * attr.bottom = 40;
 * attr.target = 300;
 * ret = IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM ,&saeattr);
 * @endcode
 *
 * @remark faceae功能需要每帧调用
 * @remark saeattr->target的范围位10-200
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention saeattr 不能为NULL；enable、坐标范围和 target 必须符合字段说明及驱动能力。
 * @attention Face AE需要应用侧持续更新ROI时每帧调用；若ROI不变，是否持续生效由驱动算法决定。
 */
int32_t IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *saeattr);

/**
 *	人脸AE权重
 */
typedef struct {
	uint32_t global_weight;	/**< 全局区域AE权重 */
	uint32_t roi_weight;	/**< 人脸ROI区域AE权重 */
	uint32_t smooth;	/**< 平滑系数，范围1~15 */
} IMPISPFaceAeWeiget;

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget)
 *
 * 设置人脸相关AE权重.
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] weiget   权重.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPFaceAeWeiget attr;
 * ret = IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_MAIN, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetFaceAeWeiget error !\n");
 *		return -1;
 *	}
 * @endcode
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 不需要每帧调用，调用一次即可持续生效
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention weiget 不能为NULL；权重范围必须符合字段说明和驱动能力。
 */
int32_t IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget);

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget)
 *
 * 获取人脸相关AE权重.
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] weiget   权重.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPFaceAeWeiget attr;
 * ret = IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_MAIN, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAeWeiget error !\n");
 *		return -1;
 *	}
 * @endcode
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention weiget 不能为NULL；成功时驱动返回的完整Face AE权重会写入该结构体。
 */
int32_t IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget);

/**
 * 人脸AE相关亮度值.
 */
typedef struct {
	uint32_t global;	/**< 全局区域亮度值 */
	uint32_t roi;	/**< 人脸ROI区域亮度值 */
} IMPISPFaceAeLuma;

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_NUM num, IMPISPFaceAeLuma *luma)
 *
 * 获取人脸相关亮度值
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] luma     亮度输出指针。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * @endcode
 * int ret = 0;
 * IMPISPFaceAeLuma attr;
 * ret = IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_MAIN, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAeLuma error !\n");
 *		return -1;
 * }
 * @endcode
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention luma 不能为NULL；该接口只读Face AE亮度统计，没有匹配的Set接口。
 */
int32_t IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_NUM num, IMPISPFaceAeLuma *luma);

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *gawbattr)
 *
 * 获取人脸白平衡功能参数.
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] gawbattr  face awb参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention gawbattr 不能为NULL；成功时驱动返回的完整Face AWB配置会写入该结构体。
 */
int32_t IMP_ISP_Tuning_GetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *gawbattr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *sawbattr)
 *
 * 设置人脸白平衡功能参数.
 *
 * @param[in] num      对应的Sensor槽位编号
 * @param[in] sawbattr  face awb参数.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention sawbattr 不能为NULL；enable、坐标范围和 target 必须符合字段说明及驱动能力。
 */
int32_t IMP_ISP_Tuning_SetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *sawbattr);

/**
 * TMO人脸区域提亮参数。
 */
typedef struct{
		uint8_t tmo_roinum;         /**< 可提亮区域个数，范围[0,6] */
		uint16_t tmo_xcent[6];      /**< 区域中心横坐标 */
		uint16_t tmo_ycent[6];      /**< 区域中心纵坐标 */
		uint16_t tmo_distep[6];     /**< 区域半径 */
		uint16_t tmo_uplumthr[6];   /**< 提亮阈值 */
		uint8_t tmo_upk[6];         /**< 提亮斜率 */
} IMPISPTmoFaceae;

/**
 * @fn int32_t IMP_ISP_Tuning_SetTmoFaceae(IMPVI_NUM num, IMPISPTmoFaceae *attr);
 *
 * 设置多块棱形区域提亮
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] attr	TMO人脸区域提亮参数结构体
 *
 * @code
 *      IMPISPTmoFaceae attr;
 *      attr.tmo_roinum=6;
 *      for(int i= 0;i<6;i++)
 *      {
 *          attr.tmo_xcent[i]=i*100;
 *          attr.tmo_ycent[i]=i*100;
 *          attr.tmo_distep[i]=100;
 *          attr.tmo_uplumthr[i]=1023;
 *          attr.tmo_upk[i]=127;
 *      }
 *      ret = IMP_ISP_Tuning_SetTmoFaceae(IMPVI_MAIN,  &attr);
 *      if(ret){
 *      		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetTmoFaceae error !\n");
 *      		return -1;
 *      }
 * @endcode
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention attr 不能为NULL；tmo_roinum 有效范围为 [0, 6]，数组字段只应填写前 tmo_roinum 个元素。
 */
int32_t IMP_ISP_Tuning_SetTmoFaceae(IMPVI_NUM num, IMPISPTmoFaceae *attr);

/**
 * GPIO切换目标状态
 */
typedef enum {
	IMP_ISP_GPIO_VALUE_OUT0 = 4,	/**< GPIO输出0状态；当前公开枚举没有 *_BUTT */
	IMP_ISP_GPIO_VALUE_OUT1 = 5	/**< GPIO输出1状态；当前公开枚举没有 *_BUTT */
} IMPISPGPIOState;

/**
 * GPIO切换属性
 */
typedef struct {
	int gpio;	/**< GPIO编号；必须是平台有效GPIO编号 */
	IMPISPGPIOState state;	/**< 目标GPIO状态；只能传 IMP_ISP_GPIO_VALUE_OUT0/OUT1 */
} IMPISPGPIOSwitchAttr;

/**
 * @fn int32_t IMP_ISP_GPIOSwitchConfig(IMPVI_NUM num, IMPISPGPIOSwitchAttr *attr)
 *
 * GPIO状态切换
 *
 * @param[in] num   对应的Sensor槽位编号
 * @param[in] attr  GPIO相关属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * IMPISPGPIOSwitchAttr attr;
 *
 * attr.gpio = GPIO_PB(29);
 * attr.state = IMP_ISP_GPIO_VALUE_OUT0;
 *
 * IMP_ISP_GPIOSwitchConfig(IMPVI_MAIN, &attr);
 * IMP_ISP_GPIOSwitchTrigger(IMPVI_MAIN);
 * @endcode
 *
 * @remark IMP_ISP_GPIOSwitchConfig接口支持多次调用，每次配置的数据会被暂存而不立即生效。
 * @remark 当调用IMP_ISP_GPIOSwitchTrigger接口时，所有暂存的配置将在下一个帧尾统一生效，随后暂存信息会被清空。
 * @remark 例如：需要同时配置GPIO0和GPIO1时，需分别调用两次IMP_ISP_GPIOSwitchConfig接口（分别对应GPIO0和GPIO1），
 * @remark 再调用一次IMP_ISP_GPIOSwitchTrigger触发生效。单次配置触发流程（一组Config+Trigger）仅能修改一次GPIO状态。
 * @remark 此外，关于GPIO数量限制：每个VIC最多支持配置2个GPIO，其中IMPVI_MAIN和IMPVI_THR挂载在VIC0上，
 * @remark IMPVI_SEC和IMPVI_FOUR也挂载在VIC1上。
 *
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_EnableSensor 被执行且返回成功；当前实现检查的是Sensor0处于RUN状态。
 * @attention attr 不能为NULL；attr->state 必须使用公开枚举值。
 * @attention 接口调用设置后不会立即生效，需要调用 IMP_ISP_GPIOSwitchTrigger 接口生效。
 */
int32_t IMP_ISP_GPIOSwitchConfig(IMPVI_NUM num, IMPISPGPIOSwitchAttr *attr);

/**
 * @fn int32_t IMP_ISP_GPIOSwitchTrigger(IMPVI_NUM num)
 *
 * 触发GPIO状态切换
 *
 * @param[in] num   对应的Sensor槽位编号
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 在使用这个函数之前，必须保证 IMP_ISP_EnableSensor 被执行且返回成功；当前实现检查的是Sensor0处于RUN状态。
 * @attention 接口单独调用没有效果，需要配合 IMP_ISP_GPIOSwitchConfig 接口使用。
 */
int32_t IMP_ISP_GPIOSwitchTrigger(IMPVI_NUM num);

/**
 * 多摄时，摄像头效果同步描述结构体。
 * 注意：全局模式暂时不支持
 */
typedef struct {
	bool	sync_effect_enable;	/**< 效果同步使能；关闭时各摄像头图像效果独立调整，开启时按本结构体配置联动调整 */
	bool	master_mode;	/**< 效果同步主从模式使能；开启时从摄参考主摄效果，关闭时使用全局模式统一调整；当前文档说明全局模式暂不支持 */
	IMPVI_NUM master_vinum;	/**< 主从模式下主摄编号，应小于 IMPVI_BUTT；全局模式下无效 */
	IMPVI_NUM sensors_map[IMPVI_BUTT][IMPVI_BUTT];	/**< 摄像头相对位置表，左上对齐填写，有效Sensor编号应小于 IMPVI_BUTT，无效位置填0xff */
} IMPISPSensorSyncEffect;

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorAeEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * 设置摄像头拼接时AE效果属性.
 *
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头AE效果属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 * 设置摄像头图像拼接后效果配置，选择主从模式，第二摄像头为主，第一和第三摄像头为从。
 * 水平方向拼接，第一摄像头在最左边，第三摄像头在中间，第二摄像头在最右边。
 * attr.sync_effect_enable = true;	//使能拼接效果调整功能
 * attr.master_mode = true;		//选择主从模式
 * attr.master_vinum = IMPVI_SEC; //选择第二摄像头为主
 * attr.sensors_map = {
 * 						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorAeEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 该接口为平台/版本相关能力，使用前应确认目标SDK支持多Sensor AE效果同步。
 * @attention sync_effect 应为有效指针；主从模式下 master_vinum 和 sensors_map 内有效Sensor编号都应小于 IMPVI_BUTT，无效位置填0xff。
 */
int32_t IMP_ISP_Tuning_SetMultiSensorAeEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorAeEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * 获取摄像头拼接时AE效果属性.
 *
 * @param[in] vinum		FrameSource拼接情况下，Sensor ID;
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头AE效果属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPVI_NUM vinum = IMPVI_MAIN;
 * IMPISPSensorSyncEffect attr;
 *
 * ret = IMP_ISP_Tuning_GetMultiSensorAeEffect(vinum, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetMultiSensorAeEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 该接口为平台/版本相关能力，使用前应确认目标SDK支持多Sensor AE效果同步。
 * @attention vinum 应小于 IMPVI_BUTT，sync_effect 必须是有效输出指针。
 */
int32_t IMP_ISP_Tuning_GetMultiSensorAeEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorAWBEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * 设置摄像头拼接时AWB效果属性.
 *
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头AWB效果属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 *
 * attr.sync_effect_enable = true;	//使能拼接效果调整功能
 * attr.master_mode = true;		//选择主从模式
 * attr.master_vinum = IMPVI_SEC; //选择第二摄像头为主
 * attr.sensors_map = {
 * 						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorAWBEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMultiSensorAWBEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 该接口为平台/版本相关能力，使用前应确认目标SDK支持多Sensor AWB效果同步。
 * @attention sync_effect 应为有效指针；主从模式下 master_vinum 和 sensors_map 内有效Sensor编号都应小于 IMPVI_BUTT，无效位置填0xff。
 */
int32_t IMP_ISP_Tuning_SetMultiSensorAWBEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorAWBEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * 获取摄像头拼接时AWB效果属性.
 *
 * @param[in] vinum		FrameSource拼接情况下，Sensor ID;
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头AWB效果属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPVI_NUM vinum = IMPVI_MAIN;
 * IMPISPSensorSyncEffect attr;
 *
 * ret = IMP_ISP_Tuning_GetMultiSensorAWBEffect(vinum, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetMultiSensorAWBEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 该接口为平台/版本相关能力，使用前应确认目标SDK支持多Sensor AWB效果同步。
 * @attention vinum 应小于 IMPVI_BUTT，sync_effect 必须是有效输出指针。
 */
int32_t IMP_ISP_Tuning_GetMultiSensorAWBEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * 设置摄像头拼接时ISP效果属性.
 *
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头ISP所有效果属性指针.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 *
 * attr.sync_effect_enable = true;	//使能拼接效果调整功能
 * attr.master_mode = true;		//选择主从模式
 * attr.master_vinum = IMPVI_SEC; //选择第二摄像头为主
 * attr.sensors_map = {
 * 						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 						{0xff,	0xff, 0xff, 0xff},
 * 					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMultiSensorEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 暂不支持该接口。
 */
int32_t IMP_ISP_Tuning_SetMultiSensorEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * 获取摄像头拼接时ISP效果属性.
 *
 * @param[in] vinum		FrameSource拼接情况下，Sensor ID;
 * @param[in] sync_effect	FrameSource拼接情况下，摄像头ISP所有效果属性指针.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @code
 * int ret = 0;
 * IMPVI_NUM vinum = IMPVI_MAIN;
 * IMPISPSensorSyncEffect attr;
 *
 * ret = IMP_ISP_Tuning_GetMultiSensorEffect(vinum, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetMultiSensorEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_EnableTuning已被调用。
 * @attention 摄像头图像拼接方式已经确定。
 * @attention 暂不支持该接口。
 */
int32_t IMP_ISP_Tuning_GetMultiSensorEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_OneShotEnable(void)
 *
 * ISP OneShot 单帧模式使能.假如该函数调用前Sensor正常输出图像，ISP正常处理图像，调用该函数后
 * 所有Sensor将停止输出图像，ISP停止处理图像。
 * 该函数为阻塞函数，函数返回成功表示所有Sensor和ISP已经停止。
 *
 * OneShot 单帧模式具体是ISP 及 所有Sensor 单帧出流模式；
 * Sensor输出一帧数据后关闭输出，ISP 处理Sensor输出一帧后停止输出。
 * 该功能主要有三个API配合使用:
 * IMP_ISP_OneShotEnable(); 进入 OneShot 模式
 * IMP_ISP_OneShotTick();	触发所有Sensor出一帧
 * IMP_ISP_OneShotDisable(); 退出 OneShot 模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * 例如：单Sensor场景。
 * @code
 *
 * int ret = 0;
 * int saveframe = 10;
 * int chn = 0,
 * IMPEncoderStream stream;
 *
 * ...
 * ret = IMP_ISP_OneShotEnable();
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_OneShotEnable error !\n");
 *	return -1;
 * }
 *
 * while(saveframe--){
 * 		ret = IMP_ISP_OneShotTick();
 * 		if(ret){
 *			IMP_LOG_ERR(TAG, "IMP_ISP_OneShotTick error !\n");
 *			break;
 *		}
 *
 *		ret = IMP_FrameSource_GetFrameStatus(chn);
 * 		if(ret){
 *			IMP_LOG_ERR(TAG, "IMP_ISP_OneShotTick error !\n");
 *			continue;
 *		}
 *
 *		ret = IMP_FrameSource_GetFrameStatus(chn);
 * 		if(ret){
 *			IMP_LOG_ERR(TAG, "IMP_ISP_OneShotTick error !\n");
 *			continue;
 *		}
 *
 *		ret = IMP_Encoder_PollingStream(chn, 100); //Polling码流Buffer，等待可获取状态
 * 		if (ret < 0) {
 *    		printf("Polling stream timeout\n");
 *			continue;
 * 		}
 *
 * 		ret = IMP_Encoder_GetStream(chn, &stream, 0); //获取一帧码流，非阻塞方式
 * 		if (ret < 0) {
 *			printf("Get Stream failed\n");
 *			continue;
 * 		}
 * 	}
 *
 * ret = IMP_ISP_OneShotDisable();
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_OneShotEnable error !\n");
 *	return -1;
 * }
 *
 * @endcode
 *
 * @attention 需要在IMP_ISP_Open()之后调用。
 * @attention 如果是多摄时需要在IMP_ISP_SetCameraInputMode()之后调用。
 * @attention 此接口无用户可配置超时参数，阻塞等待和返回码由底层 TISP_VIDIOC_ONESHOT_CONTROL ioctl 决定。
 */
int32_t IMP_ISP_OneShotEnable(void);

/**
 * @fn int32_t IMP_ISP_OneShotDisable(void)
 *
 * ISP 退出 OneShot 单帧模式.
 * 该函数为阻塞函数，函数返回成功表示所有Sensor和ISP都恢复常出流模式。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在IMP_ISP_Open() 和 IMP_ISP_OneShotEnable()之后调用。
 * @attention 此接口无用户可配置超时参数，阻塞等待和返回码由底层 TISP_VIDIOC_ONESHOT_CONTROL ioctl 决定。
 */
int32_t IMP_ISP_OneShotDisable(void);

/**
 * @fn int32_t IMP_ISP_OneShotTick(void)
 *
 * ISP OneShot模式触发单帧输出.
 * 该函数为阻塞函数，函数返回成功表示所有Sensor已经输出一帧。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在IMP_ISP_OneShotEnable()之后调用。
 * @attention 建议在获取相关码流后，再次调用。
 * @attention 此接口无用户可配置超时参数，阻塞等待和返回码由底层 TISP_VIDIOC_ONESHOT_CONTROL ioctl 决定。
 */
int32_t IMP_ISP_OneShotTick(void);

/**
 * @fn int32_t IMP_ISP_OneShotDropCnt(int32_t cnt)
 *
 * @param[in] cnt 丢弃的帧数
 * 当IMP_ISP_OneShotDisable或者IMP_ISP_PM_SetMode为TISP_NORMAL_MODE的时候丢弃前cnt帧。
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 * @attention 需要在IMP_ISP_OneShotDisable或者IMP_ISP_PM_SetMode TISP_NORMAL_MODE之前
 * @attention cnt 必须大于0；当前实现只校验正数，最大值由底层驱动决定。
 * */
int32_t IMP_ISP_OneShotDropCnt(int32_t cnt);

/**
 * ISP驱动运行模式。
 */
typedef enum {
	IMPISP_DRIVER_NORMAL_MODE = 0,	/**< 普通连续出流模式 */
	IMPISP_DRIVER_ONESHOT_MODE,	/**< OneShot 模式 */
	IMPISP_DRIVER_MODE_BUTT, /**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPDriverMode;

/**
 * @fn int32_t IMP_ISP_GET_DriverMode(IMPISPDriverMode *mode)
 *
 * 获取ISP驱动当前运行的模式。
 *
 * @param[out] mode 返回ISP驱动当前运行模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在IMP_ISP_Open()之后调用。
 * @attention mode 不能为NULL；成功时返回 IMPISP_DRIVER_NORMAL_MODE 或 IMPISP_DRIVER_ONESHOT_MODE。
 */
int32_t IMP_ISP_GET_DriverMode(IMPISPDriverMode *mode);

/**
 * 客户自定义自动曝光库的AE初始属性
 */
typedef struct {
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  /**< AE曝光时间单位 */

	/* WDR模式下长帧或者线性模式下的AE属性*/
	uint32_t AeIntegrationTime;                         /**< AE的曝光值 */
	uint32_t AeAGain;                                   /**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeDGain;                                   /**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeIspDGain;                                /**< AE ISP 数字增益值，单位倍数 x 1024*/

	uint32_t AeMinIntegrationTime;                      /**< AE最小曝光时间 */
	uint32_t AeMinAGain;                                /**< AE最小Sensor模拟增益 */
	uint32_t AeMinDgain;                                /**< AE最小Sensor数字增益 */
	uint32_t AeMinIspDGain;                             /**< AE最小ISP数字增益 */
	uint32_t AeMaxIntegrationTime;                      /**< AE最大曝光时间 */
	uint32_t AeMaxAGain;                                /**< AE最大Sensor模拟增益 */
	uint32_t AeMaxDgain;                                /**< AE最大Sensor数字增益 */
	uint32_t AeMaxIspDGain;                             /**< AE最大ISP数字增益 */

	/* WDR模式下短帧的AE属性*/
	uint32_t AeShortIntegrationTime;                    /**< AE的曝光值 */
	uint32_t AeShortAGain;                              /**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeShortDGain;                              /**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeShortIspDGain;                           /**< AE ISP 数字增益值，单位倍数 x 1024*/

	uint32_t AeShortMinIntegrationTime;                 /**< AE最小曝光时间 */
	uint32_t AeShortMinAGain;                           /**< AE最小Sensor模拟增益 */
	uint32_t AeShortMinDgain;                           /**< AE最小Sensor数字增益 */
	uint32_t AeShortMinIspDGain;                        /**< AE最小ISP数字增益 */
	uint32_t AeShortMaxIntegrationTime;                 /**< AE最大曝光时间 */
	uint32_t AeShortMaxAGain;                           /**< AE最大Sensor模拟增益 */
	uint32_t AeShortMaxDgain;                           /**< AE最大Sensor数字增益 */
	uint32_t AeShortMaxIspDGain;                        /**< AE最大ISP数字增益 */

	uint32_t fps;                                       /**< Sensor帧率 */
	IMPISPAEStatisAttr AeStatis;			    /**< AE统计属性 */
} IMPISPAeInitAttr;

/**
 * 客户自定义自动曝光库的AE信息
 */
typedef struct {
	IMPISPAEStatisInfo ae_info;				/**< AE统计值 */
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  	/**< AE曝光时间单位 */
	uint32_t AeIntegrationTime;                     	/**< AE的曝光值 */
	uint32_t AeAGain;                              		/**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeDGain;                                   	/**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeIspDGain;                                	/**< AE ISP 数字增益值，单位倍数 x 1024*/
	uint32_t AeShortIntegrationTime;                    	/**< AE的曝光值 */
	uint32_t AeShortAGain;                              	/**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeShortDGain;                              	/**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeShortIspDGain;                           	/**< AE ISP 数字增益值，单位倍数 x 1024*/

	uint32_t Wdr_mode;					/**< 当前是否WDR模式*/
	IMPISPSENSORAttr sensor_attr;				/**< Sensor基本属性*/
} IMPISPAeInfo;

/**
 * 客户自定义自动曝光库的AE属性
 */
typedef struct {
	uint32_t change;                                    /**< 是否更新AE参数 */
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  /**< AE曝光时间单位 */
	uint32_t AeIntegrationTime;                         /**< AE的曝光值 */
	uint32_t AeAGain;                                   /**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeDGain;                                   /**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeIspDGain;                                /**< AE ISP 数字增益值，单位倍数 x 1024*/

	uint32_t AeShortIntegrationTime;                    /**< AE手动模式下的曝光值 */
	uint32_t AeShortAGain;                              /**< AE Sensor模拟增益值，单位是倍数 x 1024 */
	uint32_t AeShortDGain;                              /**< AE Sensor数字增益值，单位是倍数 x 1024 */
	uint32_t AeShortIspDGain;                           /**< AE ISP 数字增益值，单位倍数 x 1024*/

	uint32_t ev;						/**< AE曝光值 */
	uint32_t bv;						/**< AE亮度值 */
	uint32_t luma;			       			/**< AE亮度值 */
	uint32_t luma_scence;		       			/**< AE场景亮度值 */
} IMPISPAeAttr;

/**
 * 客户自定义自动曝光库的AE通知属性
 */
typedef enum {
	IMPISP_AE_NOTIFY_FPS_CHANGE,				/**< 帧率变更 */
} IMPISPAeNotify;

/**
 * 客户自定义自动曝光库的AE回调函数
 */
typedef struct {
		void *priv_data;								/**< 私有数据地址；SDK仅保存并在回调时原样传回，调用方负责其生命周期 */
		int (*open)(void *priv_data, IMPISPAeInitAttr *AeInitAttr);                     /**< 自定义AE库开始接口；EnableSensor流程中调用，AeInitAttr 仅回调期间有效 */
		void (*close)(void *priv_data);							/**< 自定义AE库关闭接口；DisableSensor流程中取消算法线程后调用 */
		void (*handle)(void *priv_data, IMPISPAeInfo *AeInfo, IMPISPAeAttr *AeAttr);  	/**< 自定义AE库的处理接口；由SDK内部AE算法线程循环调用，输入/输出指针仅本次回调期间有效 */
		int (*notify)(void *priv_data, IMPISPAeNotify notify, void *data);              /**< 自定义AE库的通知接口；当前FPS变化路径同步调用，data 当前为NULL */
} IMPISPAeAlgoFunc;

/**
 * @fn int32_t IMP_ISP_SetAeAlgoFunc(IMPVI_NUM num, IMPISPAeAlgoFunc *ae_func)
 *
 * 客户自定义自动曝光库的注册接口
 *
 * @param[in] num       对应的Sensor槽位编号
 * @param[in] ae_func   客户自定义AE库注册函数；传NULL表示取消已注册的自定义AE库.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_Open 之后、目标Sensor进入Run状态之前调用；典型顺序为 IMP_ISP_AddSensor 成功后、IMP_ISP_EnableSensor 之前。Sensor已经Run时调用会返回错误。
 * @attention num 必须为有效Sensor槽位。ae_func 非NULL时，open、handle、close 必须为有效函数指针，Enable/Disable流程会调用这些回调。
 * @attention SDK会拷贝整个 IMPISPAeAlgoFunc 结构体，调用返回后 ae_func 指针本身可释放；但 priv_data 指向的数据必须保持有效直到取消注册或Sensor Disable完成。
 * @attention handle 运行在SDK创建的AE算法线程中，不能长时间阻塞，不能在回调内执行会等待同一Sensor Enable/Disable或销毁的SDK调用；如需保存输入数据请自行拷贝。
 */
int32_t IMP_ISP_SetAeAlgoFunc(IMPVI_NUM num, IMPISPAeAlgoFunc *ae_func);

/**
 * 客户自定义自动白平衡库的AWB初始属性
 */
typedef struct {
	IMPISPAWBStatisAttr AwbStatis;				/**< AWB的初始统计属性 */
} IMPISPAwbInitAttr;

/**
 * 客户自定义自动白平衡库的AWB信息
 */
typedef struct {
	uint32_t cur_r_gain;			/**< 白平衡R通道增益 */
	uint32_t cur_b_gain;			/**< 白平衡B通道增益 */
	uint32_t r_gain_statis;			/**< 白平衡全局统计值r_gain */
	uint32_t b_gain_statis;			/**< 白平衡全局统计值b_gain */
	uint32_t bright_min;			/**< 白平衡统计阈值最小值(1~255)，小于该阈值的分量不参与统计,
									下一帧生效, 0:表示使用效果文件中参数 */
	uint32_t bright_max;			/**< 白平衡统计阈值最大值(1~255)，大于该阈值的分量不参与统计,
									 下一帧生效, 0:表示使用效果文件中参数 */
	uint32_t bright_mid;			/**< 白平衡统计阈值中间值(不可修改)， min~mid 和 mid~max 统计权重参考效果文件 */
	IMPISPAWBStatisInfo awb_statis;		/**< 白平衡区域统计值 */
} IMPISPAwbInfo;

/**
 * 客户自定义自动白平衡库的AWB属性
 */
typedef struct {
	uint32_t change;			/**< 是否更新AWB参数 */
	uint32_t r_gain;			/**< AWB参数 r_gain */
	uint32_t b_gain;			/**< AWB参数 b_gain */
	uint32_t ct;				/**< 当前色温 */
} IMPISPAwbAttr;

/**
 * 客户自定义自动白平衡库的AWB通知属性
 */
typedef enum {
	IMPISP_AWB_NOTIFY_MODE_CHANGE,           /**< 当前AWB模式变化 */
} IMPISPAwbNotify;

/**
 * 客户自定义自动白平衡库的AWB回调函数
 */
typedef struct {
		void *priv_data;								/**< 私有数据地址；SDK仅保存并在回调时原样传回，调用方负责其生命周期 */
		int (*open)(void *priv_data, IMPISPAwbInitAttr *AwbInitAttr);                           /**< 自定义AWB库开始接口；EnableSensor流程中调用，AwbInitAttr 仅回调期间有效 */
		void (*close)(void *priv_data);                                                         /**< 自定义AWB库关闭接口；DisableSensor流程中取消算法线程后调用 */
		void (*handle)(void *priv_data, IMPISPAwbInfo *AwbInfo, IMPISPAwbAttr *AwbAttr);  	/**< 自定义AWB库的处理接口；由SDK内部AWB算法线程循环调用，输入/输出指针仅本次回调期间有效 */
		int (*notify)(void *priv_data, IMPISPAwbNotify notify, void *data);                     /**< 自定义AWB库的通知接口；当前公开实现未触发该回调 */
} IMPISPAwbAlgoFunc;

/**
 * @fn int32_t IMP_ISP_SetAwbAlgoFunc(IMPVI_NUM num, IMPISPAwbAlgoFunc *awb_func)
 *
 * 客户自定义自动白平衡库的注册接口.
 *
 * @param[in] num       对应的Sensor槽位编号
 * @param[in] awb_func  客户自定义AWB库注册函数；传NULL表示取消已注册的自定义AWB库.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_Open 之后、目标Sensor进入Run状态之前调用；典型顺序为 IMP_ISP_AddSensor 成功后、IMP_ISP_EnableSensor 之前。Sensor已经Run时调用会返回错误。
 * @attention num 必须为有效Sensor槽位。awb_func 非NULL时，open、handle、close 必须为有效函数指针，Enable/Disable流程会调用这些回调。
 * @attention SDK会拷贝整个 IMPISPAwbAlgoFunc 结构体，调用返回后 awb_func 指针本身可释放；但 priv_data 指向的数据必须保持有效直到取消注册或Sensor Disable完成。
 * @attention handle 运行在SDK创建的AWB算法线程中，不能长时间阻塞，不能在回调内执行会等待同一Sensor Enable/Disable或销毁的SDK调用；如需保存输入数据请自行拷贝。
 */
int32_t IMP_ISP_SetAwbAlgoFunc(IMPVI_NUM num, IMPISPAwbAlgoFunc *awb_func);

/**
 * LDC工作模式。
 */
typedef enum {
	IMPISP_ONLINE_MODE = 0,  /**<选择LDC模块为在线模式*/
	IMPISP_OFFLINE_MODE,     /**<选择LDC模块为选择离线模式 */
	IMPISP_LDC_MODE_BUTT,    /**<用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPLDCMode;

/**
 * @fn int32_t IMP_ISP_LDC_SetMode(IMPISPLDCMode mode)
 *
 * 设置LDC模式接口
 *
 * @param[in] mode  设置LDC模式.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_Open 之后、IMP_ISP_AddSensor 之前调用。
 * @attention mode 必须小于 IMPISP_LDC_MODE_BUTT。当前实现只允许设置一次，已设置为在线或离线模式后再次调用会返回状态错误。
 */
int32_t IMP_ISP_LDC_SetMode(IMPISPLDCMode mode);

/**
 * @fn int32_t IMP_ISP_LDC_GetMode(IMPISPLDCMode *mode)
 *
 * 获取LDC模式接口
 *
 * @param[out] mode  获取LDC模式.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_Open 之后调用，mode 不能为NULL。
 * @attention 只有 IMP_ISP_LDC_SetMode 已成功设置过模式后才能获取，否则当前实现返回错误。
 */
int32_t IMP_ISP_LDC_GetMode(IMPISPLDCMode *mode);

/**
 * 在线LDC功能类型。
 */
typedef enum {
	IMPISP_I2D_MODE  = 1,  /**< I2D模式；PRJ008/PRJ009/PRJ010支持，PRJ007不支持 */
	IMPISP_HLDC_MODE = 2,  /**< HLDC模式；PRJ008/PRJ009/PRJ010支持，PRJ007不支持 */
	IMPISP_LDC_MODE  = 4,  /**< LDC模式；PRJ007、PRJ008、PRJ009/PRJ010支持 */
	IMPISP_LDC_FUNC_BUTT,  /**< 用于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPLDCFunc;

/**
 * 在线LDC/HLDC LUT分块大小。
 */
typedef enum {
	IMPISP_LUT_BLOCKSIZE_8x8   =  8,  /**< 用于计算LUT表的分块分块大小8*8  */
	IMPISP_LUT_BLOCKSIZE_16x16 = 16,  /**< 用于计算LUT表的分块分块大小16*16*/
	IMPISP_LUT_BLOCKSIZE_32x32 = 32,  /**< 用于计算LUT表的分块分块大小32*32*/
	IMPISP_LUT_BLOCKSIZE_64x64 = 64,  /**< 用于计算LUT表的分块分块大小64*64*/
	IMPISP_LUT_BLOCKSIZE_BUTT,	/**< 用于判断参数的有效性，不能作为实际分块大小 */
} IMPISPLDCLutBlockSize;

/**
 * I2D旋转、镜像和翻转角度。
 */
typedef enum {
	IMPISP_LDC_I2D_0 = 0,   /**<用于I2D旋转的角度，角度大小为0  */
	IMPISP_LDC_I2D_90,      /**<用于I2D旋转的角度，角度大小为90 */
	IMPISP_LDC_I2D_180,     /**<用于I2D旋转的角度，角度大小为180 */
	IMPISP_LDC_I2D_270,     /**<用于I2D旋转的角度，角度大小为270 */
	IMPISP_LDC_I2D_MIRROR,  /**<用于I2D模块的镜像变换*/
	IMPISP_LDC_I2D_FLIP,    /**<用于I2D模块的翻转变换*/
	IMPISP_LDC_I2D_BUTT,    /**<于判断参数的有效性，参数大小必须小于这个值 */
} IMPISPLDCI2dAngle;

/**
 * 在线LDC初始化属性。
 */
typedef struct {
		IMPISPLDCFunc          func;    /**< 在线模式功能；PRJ007仅支持 IMPISP_LDC_MODE，PRJ008/PRJ009/PRJ010支持 IMPISP_I2D_MODE、IMPISP_HLDC_MODE 和 IMPISP_LDC_MODE */
		IMPISPLDCLutBlockSize  size;    /**< HLDC/LDC 分块大小；PRJ008/PRJ009/PRJ010在HLDC/LDC模式下必须为8/16/32/64之一，PRJ007 LDC模式忽略 */
		IMPISPLDCI2dAngle      angle;   /**< I2D旋转/镜像/翻转角度；PRJ008/PRJ009/PRJ010在 IMPISP_I2D_MODE 下必须小于 IMPISP_LDC_I2D_BUTT */
} IMPISPLDCInitOnlineAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OnlineInit(IMPVI_NUM num, IMPISPLDCInitOnlineAttr *attr);
 *
 * LDC在线模式初始化接口
 *
 * @param[in] num       对应的Sensor槽位编号
 * @param[in] attr      在线LDC初始化属性.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_LDC_SetMode(IMPISP_ONLINE_MODE) 成功后、IMP_ISP_AddSensor 之前调用，attr 不能为NULL。
 * @attention PRJ007当前只接受 attr->func == IMPISP_LDC_MODE；PRJ008/PRJ009/PRJ010只接受 IMPISP_I2D_MODE/IMPISP_HLDC_MODE/IMPISP_LDC_MODE。
 * @attention PRJ008/PRJ009/PRJ010使用HLDC/LDC模式时 attr->size 必须为 IMPISP_LUT_BLOCKSIZE_8x8/16x16/32x32/64x64；使用I2D模式时 attr->angle 必须小于 IMPISP_LDC_I2D_BUTT。
 * @attention PRJ008/PRJ009/PRJ010多Sensor在线LDC初始化不支持HLDC和LDC同时使用，也不支持HLDC和I2D同时使用。
 */
int32_t IMP_ISP_LDC_OnlineInit(IMPVI_NUM num, IMPISPLDCInitOnlineAttr *attr);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, char lut_name[128])
 *
 * 设置LDC在线模式lut表路径
 *
 * @param[in] num       对应的Sensor槽位编号
 * @param[in] lut_name  lut表的绝对路径，必须指向128字节可读缓冲区.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 之后、IMP_ISP_AddSensor 之前调用，且LDC模式必须已设置为在线模式。
 * @attention lut_name 必须指向至少128字节可读缓冲区，路径字符串建议NUL结尾。
 * @attention PRJ008/PRJ009/PRJ010中通过LUT路径配置与参数方式互斥；一旦当前已处于参数模式，再设置LUT路径会返回错误。PRJ007会记录API LUT路径供AddSensor阶段初始化使用。
 */
int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, char lut_name[128]);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetLut(IMPVI_NUM num, char lut_name[128])
 *
 * 获取LDC在线模式lut表路径
 *
 * @param[in] num        对应的Sensor槽位编号
 * @param[out] lut_name  lut表的绝对路径.
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention lut_name 不能为NULL且必须指向至少128字节可写缓冲区；当前实现仅在已处于LUT路径模式时拷贝路径，否则可能保持调用方缓冲区原内容不变。
 * @attention 此接口要求LDC模式已经设置为在线模式；PRJ007仅在已启用LDC且通过API设置过LUT路径时返回路径。
 */
int32_t IMP_ISP_LDC_OnlineGetLut(IMPVI_NUM num, char lut_name[128]);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetFunc(IMPVI_NUM num, IMPISPLDCFunc *func);
 *
 * 获取在线LDC模块功能
 *
 * @param[in] num     对应的Sensor槽位编号
 * @param[out] func  功能状态
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention PRJ008/PRJ009/PRJ010支持；PRJ007平台返回 -EVERMISMATH。
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 和 IMP_ISP_AddSensor 之后调用，func 不能为NULL。
 */
int32_t IMP_ISP_LDC_OnlineGetFunc(IMPVI_NUM num, IMPISPLDCFunc *func);

/**
 * 在线LDC/HLDC状态开关。
 */
typedef enum {
	IMPISP_LDC_CLOSE = 0,   /**< 关闭在线LDC/HLDC功能 */
	IMPISP_LDC_OPEN,        /**< 开启在线LDC/HLDC功能 */
}IMPISPLDCOnlineState;      /**< 在线LDC/HLDC状态开关，PRJ008/PRJ009/PRJ010支持 */

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetState(IMPVI_NUM num, IMPISPLDCOnlineState *state);
 *
 * 获取在线LDC/HLDC状态
 *
 * @param[in] num     对应的Sensor槽位编号
 * @param[out] state  LDC/HLDC功能状态
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention PRJ008/PRJ009/PRJ010支持；PRJ007平台返回 -EVERMISMATH。
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 和 IMP_ISP_AddSensor 之后调用，state 不能为NULL。
 * @attention 仅当在线功能为HLDC或LDC时有效；I2D模式下状态查询会返回状态错误。
 */
int32_t IMP_ISP_LDC_OnlineGetState(IMPVI_NUM num, IMPISPLDCOnlineState *state);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetState(IMPVI_NUM num, IMPISPLDCOnlineState state);
 *
 * 设置在线LDC/HLDC状态
 *
 * @param[in] num    对应的Sensor槽位编号
 * @param[in] state  LDC/HLDC功能状态
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention PRJ008/PRJ009/PRJ010支持；PRJ007平台返回 -EVERMISMATH。
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 和 IMP_ISP_AddSensor 之后调用；state 只能为 IMPISP_LDC_CLOSE 或 IMPISP_LDC_OPEN。
 * @attention 仅当在线功能为HLDC或LDC时有效；I2D模式下设置状态会返回状态错误。
 * @attention LDC模式下关闭会生成无效果LUT；重新打开会按LUT路径或bin中的LDC参数重新生成/加载LUT。
 */
int32_t IMP_ISP_LDC_OnlineSetState(IMPVI_NUM num, IMPISPLDCOnlineState state);

/**
 * 在线LDC/HLDC LUT缓冲模式。
 */
typedef enum {
	IMPISP_LDC_BUF_DOUBLE = 0,  /**< 分配两个LUT缓冲区 */
	IMPISP_LDC_BUF_SINGLE = 1,  /**< 分配一个LUT缓冲区 */
	IMPISP_LDC_BUF_BUTT,        /**<于判断参数的有效性，参数大小必须小于这个值 */
}IMPISPLDCLutBufMode;           /**< 在线LDC/HLDC LUT缓冲模式，PRJ008/PRJ009/PRJ010支持 */
/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode mode)
 *
 * 设置在线LDC/HLDC的LUT缓冲模式
 *
 * @param[in] num    对应的Sensor槽位编号
 * @param[in] mode   LDC/HLDC的LUT缓冲区模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention PRJ008/PRJ009/PRJ010支持；PRJ007平台返回 -EVERMISMATH。
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 之后、IMP_ISP_AddSensor 之前调用；AddSensor后调用会返回状态错误。
 * @attention mode 只能传 IMPISP_LDC_BUF_SINGLE 或 IMPISP_LDC_BUF_DOUBLE；其他值按无效参数处理。
 */
int32_t IMP_ISP_LDC_OnlineSetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode mode);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode *mode)
 *
 * 获取在线LDC/HLDC的LUT缓冲模式
 *
 * @param[in] num    对应的Sensor槽位编号
 * @param[out] mode  LDC/HLDC的LUT缓冲区模式
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention PRJ008/PRJ009/PRJ010支持；PRJ007平台返回 -EVERMISMATH。
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 和 IMP_ISP_AddSensor 之后调用，mode 不能为NULL。
 */
int32_t IMP_ISP_LDC_OnlineGetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode *mode);

/**
 * @fn int32_t IMP_ISP_SetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * 单次丢帧接口。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[in] attr	丢帧属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 接收(lsize+1)帧会丢(fmark无效位数)帧。
 * @remark 例如：lsize=3,fmark=0x5(每4帧丢第2和第4帧)。
 * @remark 本接口调用一次只会执行一轮丢帧操作，执行完成之后自动恢复非丢帧状态。
 * @remark lsize上限为15，fmark有效位不超过15个。
 *
 * @code
 * int i;
 * int ret = 0;
 * IMPISPFrameDropAttr attr;
 *
 * for (i=0; i<3; i++) {
 *	   if (en[i]) {
 *		   attr.fdrop[i].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 *		   attr.fdrop[i].lsize = 3;
 *		   attr.fdrop[i].fmark = 0x5;
 *	   } else {
 *		   attr.fdrop[i].enable = IMPISP_TUNING_OPS_MODE_DISABLE;
 *	   }
 *
 * }
 * ret = IMP_ISP_SetFrameDropOnce(IMPVI_MAIN, &attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_SetFrameDropOnce error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_Open 已被调用。
 * @attention attr 不能为NULL；当前实现会检查三个通道的 lsize <= 15，超过15直接返回错误。
 * @attention 每个通道的 enable 建议使用 IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE；fmark 仅低 lsize + 1 位参与本轮单次丢帧。
 */
int32_t IMP_ISP_SetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * 获取丢帧属性。
 *
 * @param[in] num	对应的Sensor槽位编号
 * @param[out] attr	丢帧属性
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 接收(lsize+1)帧会丢(fmark无效位数)帧。
 * @remark 例如：lsize=3,fmark=0x5(每4帧丢第2和第4帧)。
 * @remark 本接口调用一次只会执行一轮丢帧操作，执行完成之后自动恢复非丢帧状态。
 * @remark lsize上限为15，fmark有效位不超过15个。
 *
 * @code
 * int i;
 * int ret = 0;
 * IMPISPFrameDropAttr attr;
 *
 * ret = IMP_ISP_GetFrameDropOnce(IMPVI_MAIN, &attr);
 * if(ret){
 *	   IMP_LOG_ERR(TAG, "IMP_ISP_GetFrameDropOnce error !\n");
 *	   return -1;
 * }
 * for (i=0; i<3; i++) {
 *	   printf("ch:%d, enable:%d\n", i, attr.fdrop[i].enable);
 *	   if (attr.fdrop[i].enable) {
 *		   printf("lsize:%d, fmark:0x%x\n", ...);
 *	   }
 * }
 * @endcode
 *
 * @attention 在使用这个函数之前，IMP_ISP_Open 已被调用。
 * @attention attr 不能为NULL；当前实现从驱动读出后三个通道若 lsize > 15 会被截断为15。
 */
int32_t IMP_ISP_GetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __IMP_ISP_H__ */
