## PRJ009 头文件说明

### 公共头文件
lib_base.h			: driver 与 firmware 共用的基础定义，包括基础类型、模块状态、ioctl ID、命令参数、tuning 控制和 firmware device 抽象.
lib_base_sensor.h	: sensor 接口定义，包括 sensor 注册信息、sensor 属性、控制/数据总线、增益/曝光回调、video input 状态、WDR/HVFLIP/PM 参数，以及 sensor clock/GPIO/MCLK 声明.
lib_tisp_api.h		: Tiziano ISP API 定义，包括 ISP 算法控制、统计结构、Bayer 格式、模块控制和 tuning 相关接口.
tx-isp-device.h		: TX-ISP driver 设备层定义，包括 subdev 名称、模块数量、descriptor、寄存器访问宏、clock、resource、link、irq/proc/misc-device 状态和 driver 私有设备结构.
tx-isp-videodev.h	:video buffer 和 format 定义，包括 buffer flag、memory type、colorspace、field、plane、buffer、rect、pixel format 和 frame image format.
txx-funcs.h			:辅助接口声明，包括 log、clock、GPIO、I2C、IRQ、proc、memory、cache、thread、user-copy 和 register access wrapper.

### 私有头文件
tx_isp_fs.h			:Frame source 和 frame channel 私有定义.
tx_isp_tuning.h		:ISP tuning 私有设备定义.
tx_isp_vin.h		:VIN 私有定义，包括 sensor 链表、active sensor 状态、锁、multisensor 状态和 sensor 注册入口.

## Include 规则
PRJ009 sensor 驱动只包含 `lib_base_sensor.h`。
driver 设备层和 platform 代码按需包含具体头文件，不使用聚合兼容头。

