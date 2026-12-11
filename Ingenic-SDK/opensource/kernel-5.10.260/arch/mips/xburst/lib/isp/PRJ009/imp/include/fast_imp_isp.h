#ifndef __FAST_IMP_ISP_H__
#define __FAST_IMP_ISP_H__

#include "fast_imp_core.h"

#define ACCESS_MEMBER_DIRECT(struct_var, member) (struct_var->member)
#define XNAME1(n) (&sensor##n)
#define SENSOR_DRIVER_CHECK(SN)					\
	do{							\
		if(ACCESS_MEMBER_DIRECT(XNAME1(SN),init_sensor) == NULL){				\
			printk(KERN_ERR "sensor%d not init\n",SN);	\
			return -1;				\
		}						\
	}							\
	while(0)

#define SENSOR_DRIVER_ATTR_INIT(SN) XNAME1(SN)

#define GPIO_PA(n) (0 * 32 + (n))
#define GPIO_PB(n) (1 * 32 + (n))
#define GPIO_PC(n) (2 * 32 + (n))
#define GPIO_PD(n) (3 * 32 + (n))

struct tx_isp_initarg{
	int enable;
	int vinum;
};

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

int32_t IMP_ISP_SetRiscvIsRun(int state);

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
 * @fn int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, int addr)
 *
 * 设置LDC在线模式lut表路径
 *
 * @param[in] num       对应的Sensor槽位编号
 * @param[in] addr  	lut表地址
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @attention 需要在 IMP_ISP_LDC_OnlineInit 之后、IMP_ISP_AddSensor 之前调用，且LDC模式必须已设置为在线模式。
 * @attention PRJ008/PRJ009/PRJ010中通过LUT路径配置与参数方式互斥；一旦当前已处于参数模式，再设置LUT表会返回错误。
 */
int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, int addr);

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

int32_t IMP_ISP_SetRiscvInfo(IMPVI_NUM num, void *addr);

typedef enum {
	IMPISP_FAST_LINEAR_MODE = 0,
	IMPISP_FAST_WDR_MODE,
} IMPISPFastWDRMode;

typedef enum {
	IMPISP_FAST_DN_DAY = 0, /* 白天 */
	IMPISP_FAST_DN_NIGHT, /* 黑夜 */
} IMPISPFastRunningMode;

typedef struct {
        unsigned int paddr;
        unsigned int size;
        IMPISPFastWDRMode wdr_mode;
        IMPISPFastRunningMode dn_mode;
        unsigned char updateCsccr;
        unsigned char vinum;
} IMPISPFastTizianoPar;

int32_t IMP_ISP_SetFastTizianoParam(IMPVI_NUM num, IMPISPFastTizianoPar *attr);

typedef enum {
	IMPISP_FAST_BIN_MODE_DEFAULT = 0,
	IMPISP_FAST_BIN_MODE_SELPATH,
	IMPISP_FAST_BIN_MODE_ADDR,
} IMPISPFastBinMode;

#define IMPISP_MAX_CACHE_BIN 6
typedef struct {
	IMPISPFastBinMode binMode;
	uint32_t vaddr[IMPISP_MAX_CACHE_BIN];
	uint32_t paddr[IMPISP_MAX_CACHE_BIN];
	uint32_t binSize[IMPISP_MAX_CACHE_BIN];
	uint8_t binNum;
	uint8_t binId;
	uint8_t binStatic[IMPISP_MAX_CACHE_BIN];
	uint8_t binPath[IMPISP_MAX_CACHE_BIN][128];
} IMPISPFastBinAttr;

typedef struct {
        IMPISPFastBinAttr binAttr;
        IMPISPFastWDRMode wdr_mode;
        IMPISPFastRunningMode dn_mode;
        uint8_t zeratulOpen;
        uint8_t optMode;
        uint8_t vinum;
        char version[8];
        char soc[8];
} IMPISPFastBinInfo;

int32_t IMP_ISP_SetFastDefaultBin(IMPISPFastBinInfo *attr);

int32_t IMP_ISP_GetISPBufLen(IMPVI_NUM num, int *len);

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
 * 白平衡增益属性
 */
typedef struct {
	uint32_t rgain;		/**< 白平衡R通道增益 */
	uint32_t bgain;		/**< 白平衡B通道增益 */
} IMPISPAWBGain;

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

#endif /* __FAST_IMP_ISP_H__ */
