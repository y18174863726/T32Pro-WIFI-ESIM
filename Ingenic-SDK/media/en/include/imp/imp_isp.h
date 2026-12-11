/*
 * IMP ISP header file.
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
 * The header file of ISP
 */

/**
 * @defgroup IMP_ISP
 * @ingroup imp
 * @brief Image signal processing unit for image-effect configuration, night-scene control, and sensor operations.
 *
 * The ISP module is independent of IMP data-flow binding and is used for effect-parameter configuration and sensor control.
 *
 * ISP startup sequence:
 * @code
 * int32_t ret = 0;
 * ret = IMP_ISP_Open(); // step.1	create ISP module
 * if(ret < 0){
 *	   printf("Failed to ISPInit\n");
 *	   return -1;
 * }
 * IMPSensorInfo sensor;
 * memset(&sensor, 0, sizeof(sensor));
 * strncpy(sensor.name, "xxx", sizeof(sensor.name) - 1);
 * sensor.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C; // OR TX_SENSOR_CONTROL_INTERFACE_SPI
 * strncpy(sensor.i2c.type, "xxx", sizeof(sensor.i2c.type) - 1); // I2C sensor driver name; it must match the name in struct i2c_device_id.
 * sensor.i2c.addr = xx; // the I2C address
 * sensor.i2c.i2c_adapter_id = xx; // The value is the I2C adapter ID.
 * // For SPI, use:
 * // strncpy(sensor.spi.modalias, "xx", sizeof(sensor.spi.modalias) - 1); // SPI sensor driver name; it must match the name in struct spi_device_id.
 * // sensor.spi.bus_num = xx; // It is the address of SPI bus.
 * sensor.video_interface = IMPISP_SENSOR_VI_MIPI_CSI0;
 * sensor.mclk = IMPISP_SENSOR_MCLK0;
 * ret = IMP_ISP_AddSensor(IMPVI_MAIN, &sensor); // step.2, add a sensor after its driver has been registered in the kernel.
 * if (ret < 0) {
 *	   printf("Failed to Register sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_EnableSensor(IMPVI_MAIN, &sensor); //step.3, Enable sensor and sensor starts to output image.
 * if (ret < 0) {
 *	   printf("Failed to EnableSensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_EnableTuning(); // step.4, enable ISP tuning before using ISP debug interfaces.
 * if (ret < 0) {
 *	   printf("Failed to EnableTuning\n");
 *	   return -1;
 * }
 *
 * Debug interface. See the ISP debug interface documentation. //step.5
 *
 * @endcode
 * ISP shutdown sequence:
 * @code
 * int32_t ret = 0;
 * IMPSensorInfo sensor;
 * memset(&sensor, 0, sizeof(sensor));
 * strncpy(sensor.name, "xxx", sizeof(sensor.name) - 1);
 * ret = IMP_ISP_DisableTuning(); //step.1 Turn off ISP tuning
 * if (ret < 0) {
 *	   printf("Failed to disable tuning\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_DisableSensor(IMPVI_MAIN); //step.2, Turn off sensor; sensor output stops, so all FrameSource channels should be closed.
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_DelSensor(IMPVI_MAIN, &sensor); // step.3, delete the sensor after it has been stopped.
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 *
 * ret = IMP_ISP_Close(); // step.4, close the ISP module after all sensors have been deleted.
 * if (ret < 0) {
 *	   printf("Failed to disable sensor\n");
 *	   return -1;
 * }
 * @endcode
 * See the sample programs for usage examples.
 * @{
 */

#define GPIO_PA(n) (0 * 32 + (n))
#define GPIO_PB(n) (1 * 32 + (n))
#define GPIO_PC(n) (2 * 32 + (n))
#define GPIO_PD(n) (3 * 32 + (n))

/**
 * ISP Module Toggle
 */
typedef enum {
	IMPISP_OPS_MODE_DISABLE,		/**< DISABLE mode of the current module */
	IMPISP_OPS_MODE_ENABLE,		/**< ENABLE mode of the current module */
	IMPISP_OPS_MODE_BUTT,			/**< Boundary value; valid parameters must be less than this value */
} IMPISPOpsMode;

/**
 * ISP Function Toggle
 */
typedef enum {
	IMPISP_TUNING_OPS_MODE_DISABLE,		/**< DISABLE mode of the current module */
	IMPISP_TUNING_OPS_MODE_ENABLE,			/**< ENABLE mode of the current module */
	IMPISP_TUNING_OPS_MODE_BUTT,			/**< Boundary value; valid parameters must be less than this value*/
} IMPISPTuningOpsMode;

/**
 * ISP Function Mode
 */
typedef enum {
	IMPISP_TUNING_OPS_TYPE_AUTO,			/**< AUTO mode of the current module*/
	IMPISP_TUNING_OPS_TYPE_MANUAL,			/**< MANUAL mode of the current module*/
	IMPISP_TUNING_OPS_TYPE_BUTT,			/**< Boundary value; valid parameters must be less than this value*/
} IMPISPTuningOpsType;

/**
* Sensor Number Label
*/
typedef enum {
	IMPVI_MAIN = 0,		  /**< Main Sensor */
	IMPVI_SEC = 1,		  /**< Second Sensor */
	IMPVI_THR = 2,		  /**< Third Sensor */
	IMPVI_FOUR = 3,		  /**< Fourth Sensor */
	IMPVI_BUTT,			  /**< Boundary value; valid parameters must be less than this value */
} IMPVI_NUM;

/**
 * @fn int32_t IMP_ISP_RawCaptureRequestBuffer(IMPVI_NUM num, uint32_t required_size, IMPFixedBufPool *fixed_pool)
 *
 * Preparatory operation before capturing raw data: Allocate a block of memory from rmem for IMP_FrameSource_CreateChn_Ext to create a raw channel.
 *
 * Capture raw data. This function is not mandatory, and users can utilize their own memory.
 *
 * @param[in] num Sensor slot whose raw data is to be captured, in the range [IMPVI_MAIN, IMPVI_BUTT - 1]
 * @param[in] required_size Size of the fixed buffer to allocate, in bytes.
 * @param[out] fixed_pool Returned fixed buffer description; pass it unchanged to IMP_FrameSource_CreateChn_Ext, and do not free or modify it
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned (EINVAL, ESNUMOVERFLOW, EOPEN, etc.)
 *
 * @remark Idle memory (IDLE) is preferred internally; only when idle memory is insufficient is the memory used with caution (CAUTION) reused.
 *         It is restored by IMP_ISP_RawCaptureFreeBuffer when the raw capture finishes.
 * @remark Call this function after the sensor has been enabled and FrameSource is streaming; only one raw capture is allowed at a time, concurrent captures are not supported.
 *
 * @attention This function must be paired with IMP_ISP_RawCaptureFreeBuffer; if any intermediate step fails, it rolls back internally,
 *             so IMP_ISP_RawCaptureFreeBuffer does not need to be called after a failure (calling it again is also harmless).
 * @attention The address pointed to by fixed_pool belongs to the SDK and stays valid until IMP_ISP_RawCaptureFreeBuffer;
 *             it must not be occupied by other channels or modules during that period.
 */
int32_t IMP_ISP_RawCaptureRequestBuffer(IMPVI_NUM num, uint32_t required_size, IMPFixedBufPool *fixed_pool);

/**
 * @fn int32_t IMP_ISP_RawCaptureFreeBuffer(IMPVI_NUM num)
 *
 * The end operation of capturing raw data involves freeing the memory allocated by IMP_ISP_RawCaptureRequestBuffer.
 *
 * This function must be used in conjunction with IMP_ISP_RawCaptureRequestBuffer.
 *
 * @param[in] num Sensor slot whose raw data is to be captured, in the range [IMPVI_MAIN, IMPVI_BUTT - 1]
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned
 *
 * @attention Call this function only after the raw channel has been destroyed/disabled (DestroyChn/DisableChn), otherwise the fixed buffer is still occupied by the raw channel.
 * @attention If IMP_ISP_RawCaptureRequestBuffer failed, this function has already been called internally; no extra handling is required from the caller.
 */
int32_t IMP_ISP_RawCaptureFreeBuffer(IMPVI_NUM num);

/**
* The enum is types of sensor control bus.
*/
typedef enum {
	TX_SENSOR_CONTROL_INTERFACE_I2C = 1,	/**< I2C control bus */
	TX_SENSOR_CONTROL_INTERFACE_SPI,	/**< SPI control bus */
} IMPSensorControlBusType;

/**
* Defines I2C bus information
*/
typedef struct {
	char type[20];		/**< Set the name, the value must be match with sensor name in 'struct i2c_device_id' */
	int32_t addr;		/**< the I2C address */
	int32_t i2c_adapter_id;	/**< I2C adapter ID */
} IMPI2CInfo;

/**
* Defines SPI bus information
*/
typedef struct {
	char modalias[32];				/**< Set the name, the value must be match with sensor name in 'struct i2c_device_id' */
	int32_t bus_num;		/**< Address of SPI bus */
} IMPSPIInfo;

/**
* Defines Sensor data input interface
*/
typedef enum {
	IMPISP_SENSOR_VI_MIPI_CSI0 = 0,    /**< The MIPI CSI0 interface */
	IMPISP_SENSOR_VI_MIPI_CSI1 = 1,/**< The MIPI CSI1 interface */
	IMPISP_SENSOR_VI_DVP = 2,		   /**< The DVP interface */
	IMPISP_SENSOR_VI_BUTT = 3,		   /**< Boundary value; valid parameters must be less than this value */
} IMPSensorVinType;

/**
* Defines Sensor mclk clock source
*/
typedef enum {
	IMPISP_SENSOR_MCLK0 = 0,	   /**< MCLK0 */
	IMPISP_SENSOR_MCLK1 = 1,	   /**< MCLK1 */
	IMPISP_SENSOR_MCLK2 = 2,	   /**< MCLK2 */
	IMPISP_SENSOR_MCLK_BUTT = 3,   /**< Boundary value; valid parameters must be less than this value*/
} IMPSensorMclk;

/**
 * Sensor frame rate
 */
typedef struct {
	uint32_t num;  /**< Frame-rate numerator in fps; the current implementation packs it as 16 bits, so callers should keep it <= 0xffff */
	uint32_t den;  /**< Frame-rate denominator, must be non-zero; the current implementation packs it as 16 bits, so callers should keep it <= 0xffff */
} IMPISPSensorFps;

/**
* Defines the information of sensor
*/
typedef struct {
	char name[32];						/**< Sensor name, NUL-terminated, and must match the kernel sensor driver registration name */
	IMPSensorControlBusType cbus_type;	/**< Sensor control bus type; only TX_SENSOR_CONTROL_INTERFACE_I2C or TX_SENSOR_CONTROL_INTERFACE_SPI is supported */
	union {
		IMPI2CInfo i2c;					/**< I2C bus information */
		IMPSPIInfo spi;					/**< SPI bus information */
	};
	int rst_gpio;						/**< GPIO connected to the sensor reset pin; use the board-driver convention when unused */
	int pwdn_gpio;						/**< GPIO connected to the sensor power-down pin; use the board-driver convention when unused */
	int power_gpio;						/**< The power pin of sensor, but it is invalid now. */
	int switch_gpio;					/**< GPIO of mipi_switch in multi-camera case */
	int switch_gpio_state;				/**< GPIO state of the current sensor mipi_switch in multi-camera mode; the actual level depends on the board design */
	unsigned short sensor_id;			/**< Sensor ID; IMP_ISP_AddSensor currently writes the passed num back to this field */
	IMPSensorVinType video_interface;	/**< Sensor data input interface, must be less than IMPISP_SENSOR_VI_BUTT */
	IMPSensorMclk mclk;					/**< Sensor input MCLK source, must be less than IMPISP_SENSOR_MCLK_BUTT */
	int default_boot;					/**< Default sensor boot setting reserved for driver/firmware; valid values depend on the sensor */
	IMPISPSensorFps fps;				/**< Initial sensor frame rate; whether it takes effect depends on the driver/firmware support */
} IMPSensorInfo;

/**
  * Data specifications sent to a virtual sensor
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
 * One exposure or gain range of a virtual sensor
*/
typedef struct {
	uint32_t value;			/**< Initial value; `integration_time` is in lines, gains are x1024 */
	uint32_t min;			/**< Minimum value accepted by the ISP */
	uint32_t max;			/**< Maximum value accepted by the ISP */
	uint32_t apply_delay;	/**< Frames between writing a new value and its taking effect; must be at least 1 */
} IMPISPVirtualSensorItem;

/**
 * Decompression curve for raw data of virtual sensor
*/
struct tx_isp_sensor_dag_attr {
	int enable;
	unsigned short curve_break[12]; /* decmp curve */
};

/**
 * Sensor information required for registering a virtual sensor
*/
typedef struct {
	uint32_t width;						/**< Active frame width in pixels; must match the injected RAW width */
	uint32_t height;					/**< Active frame height in pixels; must match the injected RAW height */
	IMPPixelFormat mbus_code;			/**< Bayer phase and sample bit depth of the injected RAW; one of PIX_FMT_BAYER_* */
	IMPISPVirtualSensorItem fps;		/**< Frame rate; `value` is (numerator << 16) | denominator */
	uint32_t hvflip_mode;				/**< Sensor-side mirror/flip, using an IMPISPHVFLIP value; IMPISP_FLIP_NORMAL_MODE if the RAW is already oriented */
	IMPISPVirtualSensorItem integration_time;		/**< Long-exposure range, in lines */
	IMPISPVirtualSensorItem integration_time_short;	/**< Short-exposure range for WDR, in lines */
	IMPISPVirtualSensorItem again;					/**< Analog gain range, x1024 */
	IMPISPVirtualSensorItem again_short;			/**< Short-frame analog gain range, x1024 */
	IMPISPVirtualSensorItem dgain;					/**< Digital gain range, x1024 */
	IMPISPVirtualSensorItem dgain_short;			/**< Short-frame digital gain range, x1024 */
	uint32_t total_width;				/**< HTS in lines; required for the exposure line-to-microsecond conversion */
	uint32_t total_height;				/**< VTS in lines; also the upper bound of the integration time */
	uint32_t hcg_base_gain;				/**< HCG conversion ratio, x1024; use 0 when the input has no HCG mode */
	uint32_t hcg_apply_delay;			/**< Frames between writing the HCG ratio and its taking effect */
	uint32_t hcg_short_base_gain;		/**< Short-frame HCG conversion ratio, x1024; 0 when unused */
	uint32_t hcg_short_apply_delay;		/**< Short-frame HCG apply delay */
	unsigned int wdr_cache;
	struct tx_isp_sensor_dag_attr dag_attr; /**< decompress curve */
	uint32_t wdr_mode;                      /**< sensor wdr mode */
	char name[32];						/**< Sensor name, NUL-terminated; not used to look up a driver */
} IMPISPVirtualSensorAttr;

/**
 * @fn int32_t IMP_ISP_Open(void)
 *
 * Open the ISP module
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark After calling the function,it first creates the ISP module, then prepares to add sensor to ISP, and starts the ISP effect debugging function.
 *
 * @attention Call this function before IMP_System_Init and IMP_ISP_AddSensor; the typical order is IMP_ISP_Open -> IMP_ISP_AddSensor -> IMP_ISP_EnableSensor -> IMP_System_Init.
 * @attention Repeated calls currently return success directly; failures usually mean the device node cannot be opened, the SoC type is unsupported, or the SDK and ISP driver versions do not match.
 */
int32_t IMP_ISP_Open(void);

/**
 * @fn int32_t IMP_ISP_Close(void)
 *
 * Close the ISP module
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark After calling the function, ISP will stop working.
 *
 * @attention Call this function only after all ISP-dependent FrameSource, Encoder, OSD, and related modules have been stopped and unbound.
 * @attention Recommended shutdown order: stop service channels -> IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor -> IMP_ISP_DelSensor -> IMP_ISP_Close.
 * @attention The current implementation requires every sensor state to be no higher than OPEN; calling only IMP_ISP_DisableSensor is not enough, and added sensors must be deleted with IMP_ISP_DelSensor first.
 */
int32_t IMP_ISP_Close(void);

/**
 * @fn int32_t IMP_ISP_AddSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * Add a sensor into ISP module.
 *
 * @param[in] num Sensor slot to populate in the ISP device
 * @param[in,out] info Public sensor description.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Register the sensor with the ISP driver, resolve its default ISP binary resources, and allocate the per-sensor ISP working memory required before streaming starts.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; this platform supports up to 4 sensors.
 * @attention info must not be NULL; fields such as name, bus type, I2C/SPI address, video interface, MCLK, and GPIO settings must match the board connection and kernel sensor driver.
 * @attention The current implementation writes info->sensor_id and takes gISPdev->bin[num] before the normal argument checks, so do not rely on this API to fail safely for info == NULL or an invalid num; the caller must validate both first.
 * @attention The current implementation writes info->sensor_id = num, so the caller must not treat the passed object as read-only constant data.
 * @attention Before calling this function, ensure that IMP_ISP_Open has returned successfully.
 * @attention Before calling this function, ensure that the camera driver has been registered in the kernel.
 * @attention In multi-sensor systems, call IMP_ISP_SetCameraInputMode before this function if input cache or joint mode needs to be configured.
 * @attention In multi-sensor systems, add sensors sequentially in IMPVI order (0-1-2-3) before continuing with the rest of the ISP/FrameSource setup.
 */
int32_t IMP_ISP_AddSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_DelSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * Delete a sensor from ISP module.
 *
 * @param[in] num Sensor slot to remove from the ISP device
 * @param[in] info Sensor description used when the sensor was registered
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Detach the sensor from the ISP device and release the per-sensor resources prepared during IMP_ISP_AddSensor.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; info must not be NULL and should match the description used when the sensor was added.
 * @attention Before calling this function, ensure that IMP_ISP_DisableSensor has stopped the sensor and that no FrameSource channel is still consuming frames from it.
 * @attention Delete added sensors before IMP_ISP_Close; otherwise IMP_ISP_Close fails because a sensor is still in INIT or RUN state.
 */
int32_t IMP_ISP_DelSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_EnableSensor(IMPVI_NUM num, IMPSensorInfo *info)
 *
 * Enable a sensor from ISP module.
 *
 * @param[in] num Sensor slot to start streaming from
 * @param[in] info Sensor description associated with that slot
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Select the registered sensor input, turn on the sensor stream together with its sub-device links, and prepare the ISP pipeline for live image capture.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; info must not be NULL and should match the description used when the sensor was added.
 * @attention Before calling this function, ensure that the sensor has already been added by IMP_ISP_AddSensor.
 * @attention Typical order: IMP_ISP_AddSensor -> IMP_ISP_EnableSensor -> create/configure/enable FrameSource; do not start a live FrameSource before the sensor is enabled.
 * @attention Re-enabling the same sensor returns a state error.
 */
int32_t IMP_ISP_EnableSensor(IMPVI_NUM num, IMPSensorInfo *info);

/**
 * @fn int32_t IMP_ISP_DisableSensor(IMPVI_NUM num)
 *
 * Disable the running sensor.
 *
 * @param[in] num Sensor slot to stop streaming from
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Stop the sensor stream and tear down the ISP sub-device links associated with that sensor slot. After that, FrameSource stops receiving images from this sensor and live tuning operations dependent on incoming frames no longer progress.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention Before calling this function, ensure that all FrameSources depending on this sensor have stopped output and that effect tuning is not enabled.
 * @attention Recommended shutdown order: stop service channels -> IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor.
 * @attention Calling this function when the sensor is not in RUN state returns a state error.
 */
int32_t IMP_ISP_DisableSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_AddVirtualSensor(IMPVI_NUM num, IMPISPVirtualSensorAttr *attr)
 *
 * Add a virtual RAW input context
 *
 * @param[in] num	Virtual input slot, in [IMPVI_MAIN, IMPVI_BUTT-1].
 * @param[in] attr	Sensor metadata for this route; must not be NULL.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark A virtual sensor has no physical sensor, so the geometry and the
 * exposure/gain limits the ISP needs cannot be read from a sensor driver and
 * are provided by the application through attr instead. Unlike
 * IMP_ISP_AddSensor this does not register a sensor driver: the ISP input
 * pipeline is initialized directly from attr, and the ISP scratch memory and
 * the tuning bin are set up the same way as for a real sensor.
 * @remark The tuning bin is looked up as /etc/sensor/<attr.name>-PRJ009-<mode>.bin
 * and /tmp/sensor equivalent, matching the real-sensor convention. Call
 * IMP_ISP_SetDefaultBinPath first to use an explicit path instead.
 * @remark After this returns, use IMP_ISP_VirtualSensor_AllocBuf /
 * IMP_ISP_EnableVirtualSensor to start the input, and
 * IMP_ISP_DeleteVirtualSensor for the final teardown.
 *
 * @attention Call IMP_ISP_Open first. attr is copied during the call.
 * @attention width/height must match the RAW frames the application injects,
 * and total_width/total_height plus fps are mandatory: without them the ISP
 * cannot convert exposure from lines to microseconds.
 * @attention Changing the geometry of a running virtual input is not supported;
 * disable, delete and re-add the input instead.
 * @attention The injected RAW must already be laid out in the Bayer pattern the
 * ISP expects; the pattern is not configurable per route.
 */
int32_t IMP_ISP_AddVirtualSensor(IMPVI_NUM num, IMPISPVirtualSensorAttr *attr);

/**
 * @fn int32_t IMP_ISP_DeleteVirtualSensor(IMPVI_NUM num)
 *
 * Delete a virtual sensor from ISP module.
 *
 * @param[in] num Sensor slot to remove from the ISP device
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Detach the sensor from the ISP device and release the per-sensor resources prepared during IMP_ISP_AddVirtualSensor.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention Before calling this function, ensure that IMP_ISP_DisableVirtualSensor has stopped the sensor and that no FrameSource channel is still consuming frames from it.
 * @attention Delete added sensors before IMP_ISP_Close; otherwise IMP_ISP_Close fails because a sensor is still in INIT or RUN state.
 */
int32_t IMP_ISP_DeleteVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_EnableVirtualSensor(IMPVI_NUM num)
 *
 * Enable a sensor from ISP module.
 *
 * @param[in] num Sensor slot to start streaming from
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Select the registered sensor input, turn on the sensor stream together with its sub-device links, and prepare the ISP pipeline for live image capture.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention Before calling this function, ensure that the sensor has already been added by IMP_ISP_AddVirtualSensor.
 * @attention Typical order: IMP_ISP_AddVirtualSensor -> IMP_ISP_EnableVirtualSensor -> create/configure/enable FrameSource; do not start a live FrameSource before the sensor is enabled.
 * @attention Re-enabling the same sensor returns a state error.
 */
int32_t IMP_ISP_EnableVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_DisableVirtualSensor(IMPVI_NUM num)
 *
 * Disable the running sensor.
 *
 * @param[in] num Sensor slot to stop streaming from
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Stop the sensor stream and tear down the ISP sub-device links associated with that sensor slot. After that, FrameSource stops receiving images from this sensor and live tuning operations dependent on incoming frames no longer progress.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention Before calling this function, ensure that all FrameSources depending on this sensor have stopped output and that effect tuning is not enabled.
 * @attention Recommended shutdown order: stop service channels -> IMP_ISP_DisableTuning -> IMP_ISP_DisableVirtualSensor.
 * @attention Calling this function when the sensor is not in RUN state returns a state error.
 */
int32_t IMP_ISP_DisableVirtualSensor(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_AllocBufs(IMPVI_NUM num, uint32_t buf_count, IMPISPVirtualRawBuffer *bufs)
 *
 * Alloc bufs for the sensor.
 *
 * @param[in] num Sensor slot to alloc bufs
 * @param[in] buf_count The num of bufs alloced, maximum is 5
 * @param[out] bufs returned virtual sensor RAW pool
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark For the buffers allocated in rmem, please ensure that rmem has sufficient memory to allocate.
 * @remark The buf_count cannot be greater than 5.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 */
int32_t IMP_ISP_VirtualSensor_AllocBufs(IMPVI_NUM num, uint32_t buf_count, IMPISPVirtualRawBuffer *bufs);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_FreeBufs(IMPVI_NUM num)
 *
 * Free bufs for the sensor.
 *
 * @param[in] num Sensor slot to alloc bufs
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Release the virtual sensor RAW pool after all slots are returned.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention Before calling this function, ensure that all virtual sensor buffers have been returned to the SDK.
 * @attention Typical order: IMP_ISP_DeleteVirtualSensor -> IMP_ISP_VirtualSensor_FreeBufs.
 */
int32_t IMP_ISP_VirtualSensor_FreeBufs(IMPVI_NUM num);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_SendFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf)
 *
 * Send a frame of data to the virtual sensor
 *
 * @param[in] num Sensor slot that needs to send data
 * @param[in] buf The address/index/length of the data to be sent
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Select the enabled Sensor input and send a frame of data.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention This interface should only be called after calling IMP_ISP_EnableVirtualSensor and IMP_ISP_VirtualSensor_AllocBufs
 */
int32_t IMP_ISP_VirtualSensor_SendFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_GetFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf)
 *
 * get a free and available buf
 *
 * @param[in] num Sensor slot that needs to get buf
 * @param[out] buf Free and available buffer
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Select an enabled Sensor input to obtain an available buf.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention This interface should only be called after calling IMP_ISP_EnableVirtualSensor and IMP_ISP_VirtualSensor_AllocBufs
 */
int32_t IMP_ISP_VirtualSensor_GetFrameBuf(IMPVI_NUM num, IMPISPVirtualRawBuffer *buf);

/**
 * @fn int32_t IMP_ISP_VirtualSensor_FlushFrameBufs(IMPVI_NUM num)
 *
 * Complete the processing of the buf that is currently being processed or not being processed by the virtual Sensor.
 *
 * @param[in] num Sensor slot that needs to process
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Select the enabled Sensor and process all the underlying buffers.
 * @remark After processing is completed, flush all underlying buffers to the application layer.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention This interface should only be called after calling IMP_ISP_EnableVirtualSensor and IMP_ISP_VirtualSensor_AllocBufs
 * @attention This interface is blocking.
 */
int32_t IMP_ISP_VirtualSensor_FlushFrameBufs(IMPVI_NUM num);

/**
* Sensor count options supported by the ISP
*/
typedef enum {
	IMPISP_TOTAL_ONE = 1,						/**< add up to 1 sensor on isp */
	IMPISP_TOTAL_TWO,							/**< add up to 2 sensor on isp */
	IMPISP_TOTAL_THR,							/**< add up to 3 sensor on isp */
	IMPISP_TOTAL_FOU,							/**< add up to 4 sensor on isp */
	IMPISP_TOTAL_BUTT,							/**< Boundary value; valid parameters must be less than this value */
} IMPISPSensorNum;

/**
* Multi Camera Cache mode struct
*/
typedef enum {
	IMPISP_INPUT_DIRECT_MODE,		/**< multi sensor mode without cached */
	IMPISP_INPUT_CACHED_MODE,	/**< multi sensor mode with sensor cached */
	IMPISP_INPUT_BUTT,				/**< Boundary value; valid parameters must be less than this value*/
} IMPISPMultiInputMode;

/**
 * Multi camera cache configuration
 */
typedef struct {
	IMPISPMultiInputMode mode;			/**< cache mode */
	uint32_t cache_line;				/**< Number of cache lines (the size of each line is the maximum width in the multicamera) */
} IMPISPMultiInput;

/**
* Multi camera joint mode
*/
typedef enum {
	IMPISP_NOT_JOINT = 0,           /**< disable joint mode when enable dual sensor mode */

	IMPISP_DOUBLE_ABOVE_UNDER,	/**< Horizontal splicing only */
	IMPISP_DOUBLE_LEFT_RIGHT,		/**< Vertical splicing only */

	IMPISP_MAIN_JOINT_BUTT,         /**< Boundary value; valid parameters must be less than this value */
} IMPISPMultiSplitJointMode;

/**
* Multi camera struct
*/
typedef struct {
	IMPISPMultiSplitJointMode joint_mode;	/**< Joint mode */
	uint8_t joint_position[12];	/**< Channel mapping for the joint image */
} IMPISPMultiSplitJoint;

/**
* Multi Camera system parameters struct
*/
typedef struct	{
	IMPISPSensorNum sensor_num;				/**< number of sensors to add to the ISP */
	IMPISPMultiInput input;				/**< the cache mode when enable dual sensor mode */
	IMPISPMultiSplitJoint joint[6];			/**<  Multi-camera splicing mode (reserved)*/
} IMPISPCameraInputMode;

/**
 * @fn int32_t IMP_ISP_SetCameraInputMode(IMPISPCameraInputMode *mode)
 *
 * Set the parameters of multi camera system.
 *
 * @param[in] mode	The mode of camera input.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Set the parameters of the multi-camera system. The current implementation stores the successfully applied configuration in the ISP internal state.
 *
 * @attention mode must not be NULL; mode->sensor_num must be less than IMPISP_TOTAL_BUTT, and mode->input.mode must be less than IMPISP_INPUT_BUTT.
 * @attention The caller must fill the joint array according to the driver multi-camera joint configuration. Keep joint_mode less than IMPISP_MAIN_JOINT_BUTT; the meaning and valid range of joint_position depend on the driver multi-camera joint configuration.
 * @attention Call this function before adding sensors, then call IMP_ISP_AddSensor for each sensor.
 * @attention The valid cache_line value depends on the driver and multi-camera resolution. Its unit is cache lines, and each line is sized by the maximum width among the cameras. Use IMPISP_INPUT_DIRECT_MODE when cache is not needed.
 */
int32_t IMP_ISP_SetCameraInputMode(IMPISPCameraInputMode *mode);

/**
 * @fn int32_t IMP_ISP_GetCameraInputMode(IMPISPCameraInputMode *mode)
 *
 * Get the parameters of multi camera system.
 *
 * @param[out] mode	The mode of camera input.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Get the parameters of multi camera system.
 *
 * @attention mode must not be NULL.
 * @attention The current implementation only clears the structure pointed to by mode and returns success; it does not return the runtime configuration previously set by IMP_ISP_SetCameraInputMode. Do not use this API as a reliable query of the current multi-camera configuration.
 */
int32_t IMP_ISP_GetCameraInputMode(IMPISPCameraInputMode *mode);

/**
 * @fn int32_t IMP_ISP_EnableTuning(void)
 *
 * Enable effect debugging of ISP
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before calling this function, ensure that IMP_ISP_Open has returned successfully and that the sensor to tune has been started by IMP_ISP_EnableSensor.
 * @attention Repeated calls currently return success directly.
 * @attention Most IMP_ISP_Tuning_* APIs and ISP-side OSD debug APIs depend on the tuning device opened by this function; enable tuning before calling them.
 */
int32_t IMP_ISP_EnableTuning(void);

/**
 * @fn int32_t IMP_ISP_DisableTuning(void)
 *
 * Disable effect debugging of ISP
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this function to disable ISP effect tuning before disabling sensors or closing the ISP module.
 * @attention The current implementation releases the tuning device context; if ISP is not open or tuning is not enabled, it generally returns success directly.
 */
int32_t IMP_ISP_DisableTuning(void);

/**
 * Effect bin file mode
 */
typedef enum {
	IMPISP_BIN_MODE_DAY,	/**< Day bin mode */
	IMPISP_BIN_MODE_NIGHT,	/**< Night bin mode */
	IMPISP_BIN_MODE_DAY_WDR,	/**< Day WDR bin mode */
	IMPISP_BIN_MODE_NIGHT_WDR,	/**< Night WDR bin mode */
	IMPISP_BIN_MODE_BUTT,	/**< Boundary value; valid parameters must be less than this value */
} IMPISPBinMode;

/**
 * WDR initialization mode.
 */
typedef enum{
	TISP_WDR_DISABLE = 0,	/**< Disable WDR */
	TISP_WDR_FS_MODE,	/**< FS WDR initialization mode */
	TISP_WDR_DOL_MODE,	/**< DOL WDR initialization mode */
	TISP_WDR_NATIVE_MODE,	/**< Native WDR initialization mode */
} IMPISPWdrInitMode;

/**
 * WDR running mode.
 */
typedef enum {
	IMPISP_TYPE_RUN_LINEAR = 0,	/**< Linear running mode */
	IMPISP_TYPE_RUN_WDR,	/**< WDR running mode */
} IMPISPWdrRunMode;

/**
 * Day/night mode.
 */
typedef enum{
	IMPISP_DN_DAY = 0,		/**< Day mode */
	IMPISP_DN_NIGHT,		/**< Night mode */
} IMPISPDnMode;

/**
 * WDR open configuration.
 */
typedef struct {
	IMPISPWdrRunMode rmode;		/**< WDR running mode */
	IMPISPWdrInitMode imode;		/**< WDR initialization mode */
} IMPISPWdrOpenAttr;

/**
 * WDR control payload.
 */
typedef struct {
	IMPISPWdrInitMode imode;	/**< WDR initialization mode */
	uint8_t vinum;				/**< Sensor slot number */
} IMPISPWdrOpen;

/**
 * bin switching payload attributes.
 */
typedef struct IMPISPSwitchBinAttr {
	uint32_t paddr;				/**< Physical address of bin data */
	uint32_t size;				/**< bin data size in bytes */
	IMPISPWdrRunMode wdr_mode;	/**< Target WDR running mode */
	IMPISPDnMode dn_mode;		/**< Target day/night mode */
	uint8_t updateCsccr;		/**< Whether to update CSCCR parameters, 0: no, non-zero: yes */
	uint8_t vinum;				/**< Sensor slot number */
} IMPISPSwitchBinAttr;

/**
 * bin-file loading mode.
 */
typedef enum {
	TISP_BIN_MODE_DEFAULT = 0,	/**< Default bin loading mode */
	TISP_BIN_MODE_SELPATH,	/**< Select bin file by path */
	TISP_BIN_MODE_ADDR,	/**< Load bin data by address */
} tisp_bin_mode;

/**
 * bin cache and loading attributes.
 */
typedef struct {
	tisp_bin_mode binMode;		/**< bin loading mode */
	uint32_t vaddr[6];			/**< Virtual address array for bin cache */
	uint32_t paddr[6];			/**< Physical address array for bin cache */
	uint32_t binSize[6];		/**< bin data-size array in bytes */
	uint8_t binNum;				/**< Number of valid bins */
	uint8_t binId;				/**< Current bin index */
	uint8_t binStatic[6];		/**< Static-bin flag array */
	uint8_t binPath[6][128];		/**< bin file-path array */
} tisp_bin_attr_t;

/**
 * ISP bin runtime information.
 */
typedef struct IMPISPBinInfo {
	tisp_bin_attr_t binAttr;		/**< bin cache and loading attributes */
	IMPISPWdrRunMode wdr_mode;	/**< Current WDR running mode */
	IMPISPDnMode dn_mode;		/**< Current day/night mode */
	uint8_t zeratulOpen;			/**< Low-power bin-flow enable flag */
	uint8_t optMode;				/**< Operation-mode flag */
	uint8_t vinum;				/**< Sensor slot number */
	char version[8];				/**< bin version information */
	char soc[8];					/**< SoC identification string */
} IMPISPBinInfo;

/**
 * Effect bin file path
 */
typedef struct {
	IMPISPBinMode mode;				/**< Switch bin mode select; must be less than IMPISP_BIN_MODE_BUTT when calling IMP_ISP_SetDefaultBinPath/GetDefaultBinPath */
	char bname[128];				/**< The absolute path to the bin file */
} IMPISPDefaultBinAttr;

/**
 * bin-mode selector union.
 */
typedef union{
	int mode_i;	/**< Access the bin mode as an integer value */
	IMPISPBinMode mode;	/**< Access the bin mode as an enum value */
	/**
	 * bin mode bit fields.
	 */
	struct{
		unsigned int dn:1;	/**< Day/night mode bit */
		unsigned int wdr:1;	/**< WDR mode bit */
		unsigned int reserved:30;	/**< Reserved bits */
	};
}IMPISPBinModeSel;

/**
 * @fn int32_t IMP_ISP_SetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr)
 *
 * Sets the default path to the ISP bin file.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] attr  Default bin-path attributes; mode must be less than IMPISP_BIN_MODE_BUTT, and bname must be a valid absolute path to a bin file.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Sets the absolute path to the Bin file when the user-defined ISP is started.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention The caller must keep attr->mode < IMPISP_BIN_MODE_BUTT.
 * @attention Call this function before adding the sensor; calling it after the sensor has been added returns a state error.
 * @attention The current implementation checks whether the bin file pointed to by attr->bname is usable. A missing file or a file that does not match attr->mode causes failure.
 */
int32_t IMP_ISP_SetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr)
 *
 * Gets the default path to the ISP bin file.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in,out] attr Default bin-path attributes; fill mode before calling, then read the path from bname after success.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Get the absolute path to the Bin file when the user-defined ISP is started.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention Set attr->mode before calling. The function only fills attr->bname and does not rewrite mode.
 * @attention The caller must keep attr->mode < IMPISP_BIN_MODE_BUTT; the current implementation passes attr->mode directly to the driver query.
 */
int32_t IMP_ISP_GetDefaultBinPath(IMPVI_NUM num, IMPISPDefaultBinAttr *attr);

/**
 * @fn int32_t IMP_ISP_SetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable)
 *
 * Control ISP modules.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] enable	bypass output mode (yes / no)
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; enable must not be NULL and must be IMPISP_OPS_MODE_DISABLE or IMPISP_OPS_MODE_ENABLE.
 * @attention Call this only after IMP_ISP_Open has returned successfully; do
 * not call it before IMP_ISP_Open.
 * @attention If this sensor needs bypass output, call this API before IMP_ISP_AddSensor.
 * @attention Configure ISP bypass through this API and follow the Open/AddSensor
 * ordering constraints above.
 */
int32_t IMP_ISP_SetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable);

/**
 * @fn int32_t IMP_ISP_GetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable)
 *
 * Get ISP modules state.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] enable	bypass output mode (yes / no)
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; enable must not be NULL.
 * @attention The current implementation requires IMP_ISP_EnableTuning to have been called and tuning to be in RUN state.
 */
int32_t IMP_ISP_GetISPBypass(IMPVI_NUM num, IMPISPOpsMode *enable);

/**
 * @fn int32_t IMP_ISP_WDR_OPEN(IMPVI_NUM num, IMPISPWdrOpenAttr *attr)
 *
 * Open ISP WDR Mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] attr		ISP WDR attr
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention The current implementation accesses ispdev->soc before checking the open state, so IMP_ISP_Open must have returned successfully first.
 * @attention attr->rmode must be IMPISP_TYPE_RUN_LINEAR or IMPISP_TYPE_RUN_WDR; attr->imode must be TISP_WDR_DISABLE or TISP_WDR_DOL_MODE.
 * @attention This API is not supported on PRJ008. On PRJ007 and
 * PRJ009/PRJ010, use it according to the target sensor, bin, and driver
 * capability.
 * @attention attr->imode does not support TISP_WDR_FS_MODE or
 * TISP_WDR_NATIVE_MODE.
 * @attention Call this function before IMP_ISP_AddSensor for the first time.
 */
int32_t IMP_ISP_WDR_OPEN(IMPVI_NUM num, IMPISPWdrOpenAttr *attr);

/**
 * @fn int32_t IMP_ISP_WDR_ENABLE(IMPVI_NUM num, IMPISPTuningOpsMode *mode)
 *
 * Toggle ISP WDR Mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] mode		ISP WDR mode
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Call this function before IMP_ISP_AddSensor for the first time.
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; mode must not be NULL and must be less than IMPISP_TUNING_OPS_MODE_BUTT.
 * @attention The current implementation accesses ispdev->soc and ispdev->bin[num] before the argument checks, so IMP_ISP_Open must have returned successfully and num must already be valid.
 * @attention This API is not supported on PRJ008. On PRJ007 and
 * PRJ009/PRJ010, use it according to the target sensor, bin, and driver
 * capability.
 * @attention When the sensor has not been added yet, this API only records the
 * target bin mode. After the sensor has been added, it attempts to update the
 * bin immediately.
 */
int32_t IMP_ISP_WDR_ENABLE(IMPVI_NUM num, IMPISPTuningOpsMode *mode);

/**
 * @fn int32_t IMP_ISP_WDR_ENABLE_GET(IMPVI_NUM num, IMPISPTuningOpsMode *mode)
 *
 * Get ISP WDR Mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] mode		ISP WDR mode
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention mode must not be NULL, and its output value is trustworthy only
 * after this API returns success.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; mode must not be NULL.
 * @attention This API reads WDR mode from the default-bin information; it does
 * not switch the sensor or bin. Use @ref IMP_ISP_WDR_ENABLE to change WDR state.
 * @attention PRJ008 does not support this API; do not treat the return value on
 * PRJ008 as a valid WDR state read.
 * @attention On PRJ007 and PRJ009/PRJ010, interpret the returned state according
 * to the default-bin information and driver capability.
 */
int32_t IMP_ISP_WDR_ENABLE_GET(IMPVI_NUM num, IMPISPTuningOpsMode *mode);

/**
 * Sensor register
 */
typedef struct {
		uint32_t addr;	 /**< The address of the register */
		uint32_t value;  /**< The value of the register */
} IMPISPSensorRegister;

/**
 * @fn int32_t IMP_ISP_SetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg)
 *
 * Set the value of a register of a sensor.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] reg	Register attributes; addr is the register address and value is the value to write.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Value of a register can be directly set.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; reg must not be NULL.
 * @attention Before calling this function, ensure that the sensor is running.
 * @attention The current implementation supports only sensors on the I2C control bus; SPI sensors return unsupported.
 */
int32_t IMP_ISP_SetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg);

/**
 * @fn int32_t IMP_ISP_GetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg)
 *
 * Obtain a value of the register of sensor.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in,out] reg	Register attributes; fill addr before calling and read the register value from value after success.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark This API returns the value of the sensor register.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; reg must not be NULL.
 * @attention Before calling this function, ensure that the sensor is running.
 * @attention The current implementation supports only sensors on the I2C control bus; SPI sensors return unsupported.
 */
int32_t IMP_ISP_GetSensorRegister(IMPVI_NUM num, IMPISPSensorRegister *reg);

/**
 * Sensor attr
 */
typedef struct {
	uint32_t hts;			/**< Sensor horizontal timing, in the unit returned by the sensor driver */
	uint32_t vts;			/**< Sensor vertical timing, in the unit returned by the sensor driver */
	uint32_t fps;			/**< Sensor frame rate: high 16 bits are numerator, low 16 bits are denominator */
	uint32_t width;			/**< Sensor output width in pixels */
	uint32_t height;		/**< Sensor output height in pixels */
} IMPISPSENSORAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_GetSensorAttr(IMPVI_NUM num, IMPISPSENSORAttr *attr)
 *
 * Get Sensor Attr.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] attr		Sensor attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention Before calling this function, IMP_ISP_EnableSensor and IMP_ISP_EnableTuning must both have succeeded.
 */
int32_t IMP_ISP_Tuning_GetSensorAttr(IMPVI_NUM num, IMPISPSENSORAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
 *
 * Set the FPS of enabled sensor.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] fps	The sensor frame rate; num and den are passed as 16-bit fields, and den must be non-zero.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; fps must not be NULL and fps->den must not be 0.
 * @attention Before using this function, ensure that IMP_ISP_EnableSensor and IMP_ISP_EnableTuning are working properly.
 * @attention Multi-sensor FPS configuration is currently supported on T33/T32Pro. Configuring FPS for multiple sensors on T32 is not recommended.
 * @attention After a successful set, the current implementation updates the FrameSource FPS cache and notifies the registered AE algorithm with IMPISP_AE_NOTIFY_FPS_CHANGE; a Get-before-Set sequence is not required.
 */
int32_t IMP_ISP_Tuning_SetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
 *
 * Get the FPS of enabled sensor.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] fps	The sensor frame rate.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; fps must not be NULL.
 * @attention Before using this function, ensure that IMP_ISP_EnableSensor and IMP_ISP_EnableTuning are working properly.
 * @attention Call this function before starting channel data transmission to obtain the default sensor FPS.
 */
int32_t IMP_ISP_Tuning_GetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps);

/**
 * @fn int32_t IMP_ISP_Tuning_SetVideoDrop(void (*cb)(void))
 *
 * Register the video-loss callback. The callback is invoked when a sensor-board
 * link fault is detected.
 *
 * @param[in] cb	The pointer for callback function.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention This API only registers or clears the callback. Video-drop
 * detection availability depends on the target SDK and board support; do not
 * rely on this callback as the only link-loss handling mechanism.
 * @attention cb may be NULL to clear the registered callback. The callback
 * may run in an SDK internal detection-thread context and should not perform
 * long blocking work.
 */
int32_t IMP_ISP_Tuning_SetVideoDrop(void (*cb)(void));

/**
 * ONEBYONE mode enumeration
 */
typedef enum {
	IMPISP_ONEBYONE_MODE_MASTER = 0,	/**< Master camera mode */
	IMPISP_ONEBYONE_MODE_SLAVE,			/**< Slave camera mode */
	IMPISP_ONEBYONE_MODE_BUTT,			/**< Used to judge the effectiveness of the parameter, the parameter size must be less than this value */
} IMPISPOneByOneMode;

/**
 * @fn int32_t IMP_ISP_PM_SetOneByOneCallback(void (*cb)(IMPVI_NUM num, IMPISPOneByOneMode mode, void *data))
 *
 * Set the ONEBYONE mode callback function. when IMP_ISP_PM_SetMode is called, the callback function will be executed.
 *
 * @param[in] cb	The pointer for callback function.
 *                  num - Camera number, the reserved parameters have no practical effect
 *                  mode - MASTER or SLAVE mode
 *                  data - User data, the reserved parameters have no practical effect
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention The current implementation only stores the function pointer; cb may be NULL to clear the callback.
 * @attention The callback is invoked synchronously by IMP_ISP_PM_SetMode and runs in the thread that calls IMP_ISP_PM_SetMode; do not recursively call PM-switch APIs that would trigger the same callback again.
 */
int32_t IMP_ISP_PM_SetOneByOneCallback(void (*cb)(IMPVI_NUM num, IMPISPOneByOneMode mode, void *data));

/**
 * ISP Wait Frame irq parameters
 */

typedef enum {
	IMPISP_IRQ_FD = 0,	/**< frame end */
	IMPISP_IRQ_FS = 1,	/**< frame start */
} IMPISPIrqType;

/**
 * ISP Wait Frame Parameters
 */
typedef struct {
	uint32_t timeout;		/**< Input timeout in ms; the exact meaning of 0 is defined by the driver implementation of IMAGE_TUNING_CID_ISP_WAIT_FRAME_ATTR */
	uint64_t cnt;			/**< Output frame count; input value is ignored */
	IMPISPIrqType irqtype;			/**< Output frame IRQ type; input value is ignored, usually IMPISP_IRQ_FD or IMPISP_IRQ_FS on success */
} IMPISPWaitFrameAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_WaitFrameDone(IMPVI_NUM num, IMPISPWaitFrameAttr *attr)
 *
 * Wait frame done
 *
 * @param[in]  num		Sensor slot to operate on.
 * @param[in,out]  attr		frame done parameters; set timeout before calling and read cnt and irqtype after success.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * (unsigned long long)attr.cnt, attr.irqtype ? "frame start" : "frame done");
 * @endcode
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention Before calling this function, IMP_ISP_EnableSensor and IMP_ISP_EnableTuning must both have succeeded.
 * @attention This is a blocking wait API. The maximum wait is passed to the driver through attr->timeout; timeout and driver errors are both reported as non-zero return values, and this header cannot distinguish the exact error code.
 */
int32_t IMP_ISP_Tuning_WaitFrameDone(IMPVI_NUM num, IMPISPWaitFrameAttr *attr);

/**
 * ISP Anti-flicker mode structure.
 */
typedef enum {
	IMPISP_ANTIFLICKER_DISABLE_MODE,		/**< Disable ISP antiflicker */
	IMPISP_ANTIFLICKER_NORMAL_MODE,			/**< Enable ISP antiflicker normal mode, and the min integration can not reach the sensor min integration time */
	IMPISP_ANTIFLICKER_AUTO_MODE,			/**< Enable ISP antiflicker auto mode, and the min integration can reach the sensor min integration time */
	IMPISP_ANTIFLICKER_BUTT,				/**< Boundary value; valid parameters must be less than this value */
} IMPISPAntiflickerMode;

/**
 * ISP anti-flash frequency function frequency structure.
 */
typedef enum {
	IMPISP_ANTIFLICKER_FREQ_50HZ = 50,			/**< Antiflicker for 50Hz */
	IMPISP_ANTIFLICKER_FREQ_60HZ = 60,			/**< Antiflicker for 60Hz */
	IMPISP_ANTIFLICKER_FREQ_BUTT,			/**< Boundary value; valid parameters must be less than this value */
} IMPISPAntiflickerFreq;

/**
 * ISP Anti-flicker attrbution structure.
 */
typedef struct {
	IMPISPAntiflickerMode mode;			/**< ISP antiflicker mode, must be less than IMPISP_ANTIFLICKER_BUTT */
	IMPISPAntiflickerFreq freq;			/**< Antiflicker mains frequency; the current implementation passes it as an 8-bit value, usually 50 or 60 when enabled */
} IMPISPAntiflickerAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
 *
 * Set the antiflicker parameter.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] pattr	The value for antiflicker attr
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; pattr must not be NULL.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 * @attention pattr->mode must be less than IMPISP_ANTIFLICKER_BUTT; when mode is not DISABLE, freq is passed as an 8-bit value, and callers should normally use IMPISP_ANTIFLICKER_FREQ_50HZ or IMPISP_ANTIFLICKER_FREQ_60HZ.
 * @attention This API is applied to the tuning driver immediately. Configure it
 * after AE has stabilized when possible; frequent antiflicker changes can alter
 * exposure steps and cause short brightness transitions.
 */
int32_t IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
 *
 * Get the mode of antiflicker
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] pattr	The pointer for antiflicker mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; pattr must not be NULL.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 * @attention The output is read from the current tuning-driver state. The caller
 * does not need to preinitialize *pattr, but the fields are trustworthy only
 * after a successful return.
 */
int32_t IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr);

/**
 * HV Flip mode struct
 */
typedef enum {
	IMPISP_FLIP_NORMAL_MODE = 0,	/**< normal mode */
	IMPISP_FLIP_H_MODE,				/**< ISP mirror mode */
	IMPISP_FLIP_V_MODE,				/**< ISP flip mode */
	IMPISP_FLIP_HV_MODE,			/**< ISP mirror and flip mode */
	IMPISP_FLIP_MODE_BUTT,			/**< Boundary value; valid parameters must be less than this value */
} IMPISPHVFLIP;

/**
 * HV Flip attr
 */
typedef struct {
	IMPISPHVFLIP sensor_mode;	/**< Flip mode corresponding to sensor, must be less than IMPISP_FLIP_MODE_BUTT */
	IMPISPHVFLIP isp_mode[3];	/**< Flip mode for each ISP channel; every element must be less than IMPISP_FLIP_MODE_BUTT */
} IMPISPHVFLIPAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr)
 *
 * Set HV Flip mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] attr	flip attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @remark When the IVDC pass through module is used, channel 0 does not have the ISP Vflip function,Use the sensor Vflip function.
 * @remark Sensor HVFLip and ISP HVFLip are in a front-to-back relationship, and Sensor and ISP
 *			cannot mirror or flip at the same time.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 * @attention The current implementation validates sensor_mode and isp_mode[0..2] in [IMPISP_FLIP_NORMAL_MODE, IMPISP_FLIP_MODE_BUTT). Get-before-Set is not required, but is recommended to avoid overwriting existing flip settings for other channels.
 */
int32_t IMP_ISP_Tuning_SetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr)
 *
 * Get HV Flip mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] attr	flip attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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

 * @remark When the IVDC pass through module is used, channel 0 does not have the ISP Vflip function,Use the sensor Vflip function.
 *
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; attr must not be NULL.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_GetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr);

/**
 * ISP working mode configuration, normal mode or night vision mode.
 */
typedef enum {
	IMPISP_RUNNING_MODE_DAY = 0,		/**< ISP day mode */
	IMPISP_RUNNING_MODE_NIGHT = 1,		/**< ISP night mode */
	IMPISP_RUNNING_MODE_BUTT,			/**< Boundary value; valid parameters must be less than this value */
} IMPISPRunningMode;

/**
 * @fn int32_t IMP_ISP_Tuning_SetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *mode)
 *
 * Set ISP running mode, normal mode or night vision mode; default mode: normal mode.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] mode		running mode parameter, must be less than IMPISP_RUNNING_MODE_BUTT
 *
 * @remark ISP running mode. If enable custom mode, must add extra custom bin file.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; mode must not be NULL.
 * @attention The current implementation accesses ispdev->bin[num] before the argument checks, so IMP_ISP_Open must have returned successfully and num must already be valid.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention The current implementation updates day/night mode by switching bins; after a successful set it also updates the LDC online bin. A Get-before-Set sequence is not required.
 */
int32_t IMP_ISP_Tuning_SetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *mode);

/**
 * @fn int32_t IMP_ISP_Tuning_GetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *pmode)
 *
 * Get ISP running mode, normal mode or night vision mode;
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] pmode	The pointer of the running mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1]; pmode must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention The current implementation reads day/night mode from the default-bin
 * information. The result is the current ISP/bin running mode, not the state of an
 * external light sensor.
 * @attention pmode is trustworthy only after this API returns success; the call
 * fails when tuning is not in RUN state.
 */
int32_t IMP_ISP_Tuning_GetISPRunningMode(IMPVI_NUM num, IMPISPRunningMode *pmode);

/**
 * @fn int32_t IMP_ISP_Tuning_SetBrightness(IMPVI_NUM num, unsigned char *bright)
 *
 * Set the brightness of image effect.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] bright	The value for brightness.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The default value is 128, more than 128 that means increase brightness, and less than 128 that means decrease brightness.\n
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
 * @attention bright must not be NULL; valid range is [0, 255], default 128.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetBrightness(IMPVI_NUM num, unsigned char *bright);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBrightness(IMPVI_NUM num, unsigned char *pbright)
 *
 * Get the brightness of image effect.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] pbright	The pointer for brightness value.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The default value is 128, more than 128 (increase brightness), and less than 128 (decrease brightness).\n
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
 * @attention pbright must not be NULL; the current implementation returns the SDK internal cached value, initialized to 128 by default.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetBrightness(IMPVI_NUM num, unsigned char *pbright);

/**
 * @fn int32_t IMP_ISP_Tuning_SetContrast(IMPVI_NUM num, unsigned char *contrast)
 *
 * Set the contrast of image effect.
 *
 * @param[in] num			Sensor slot to operate on.
 * @param[in] contrast		The value for contrast.
 *
 * @retval 0 Success.
 * @retval Other value means failure, its value is an error code.
 *
 * @remark The default value is 128, more than 128 (increase contrast), and less than 128 (decrease contrast).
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
 * @attention contrast must not be NULL; valid range is [0, 255], default 128.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetContrast(IMPVI_NUM num, unsigned char *contrast);

/**
 * @fn int32_t IMP_ISP_Tuning_GetContrast(IMPVI_NUM num, unsigned char *contrast)
 *
 * Get the contrast of image effect.
 *
 * @param[in] num				Sensor slot to operate on.
 * @param[out] contrast		The pointer for contrast.
 *
 * @retval 0 Success.
 * @retval Other value means failure, its value is an error code.
 *
 * @remark The default value is 128, more than 128 (increase contrast), and less than 128 (decrease contrast).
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
 * @attention contrast must not be NULL; the current implementation returns the SDK internal cached value, initialized to 128 by default.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetContrast(IMPVI_NUM num, unsigned char *contrast);

 /**
  * @fn int32_t IMP_ISP_Tuning_SetSharpness(IMPVI_NUM num, unsigned char *sharpness)
  *
  * Set the sharpness of image effect.
  *
  * @param[in] num				Sensor slot to operate on.
  * @param[in] sharpness		The value for sharpening strength.
  *
  * @retval 0 Success.
  * @retval Non-zero Failure, error code returned.
  *
  * @remark The default value is 128, more than 128 (increase sharpening), and less than 128 (decrease sharpening).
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
  * @attention sharpness must not be NULL; valid range is [0, 255], default 128.
  * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
  */
int32_t IMP_ISP_Tuning_SetSharpness(IMPVI_NUM num, unsigned char *sharpness);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSharpness(IMPVI_NUM num, unsigned char *sharpness)
 *
 * Get the sharpness of image effect.
 *
 * @param[in] num				Sensor slot to operate on.
 * @param[out] sharpness	The pointer for sharpness strength.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The default value is 128, more than 128 (increase sharpening), and less than 128 (decrease sharpening).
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
 * @attention sharpness must not be NULL; the current implementation returns the SDK internal cached value, initialized to 128 by default.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetSharpness(IMPVI_NUM num, unsigned char *sharpness);

/**
 * @fn int32_t IMP_ISP_Tuning_SetSaturation(IMPVI_NUM num, unsigned char *saturation)
 *
 * Set the saturation of image effect.
 *
 * @param[in] num			Sensor slot to operate on.
 * @param[in] saturation	The value for saturation strength.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark	The default value is 128, more than 128 (increase saturation), and less than 128 (decrease saturation).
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
 * @attention saturation must not be NULL; valid range is [0, 255], default 128.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetSaturation(IMPVI_NUM num, unsigned char *saturation);

/**
 * @fn int32_t IMP_ISP_Tuning_GetSaturation(IMPVI_NUM num, unsigned char *saturation)
 *
 * Get the saturation of image effect.
 *
 * @param[in] num					Sensor slot to operate on.
 * @param[out] saturation			The pointer for saturation strength.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark	The default value is 128, more than 128 (increase saturation), and less than 128 (decrease saturation).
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
 * @attention saturation must not be NULL; the current implementation returns the SDK internal cached value, initialized to 128 by default.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetSaturation(IMPVI_NUM num, unsigned char *saturation);

/**
 * @fn int32_t IMP_ISP_Tuning_SetBcshHue(IMPVI_NUM num, unsigned char *hue)
 *
 * Set the hue of image color.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] hue		The value of hue, range from 0 to 255, default 128.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The default value is 128, more than 128 that means increase hue, and less than 128 that means decrease hue.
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
 * @attention hue must not be NULL; valid range is [0, 255], default 128.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetBcshHue(IMPVI_NUM num, unsigned char *hue);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBcshHue(IMPVI_NUM num, unsigned char *hue)
 *
 * Get the hue of image color.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] hue		The pointer for hue value.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The default value is 128, more than 128 (increase hue), and less than 128 (decrease hue).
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
 * @attention hue must not be NULL; the current implementation returns the SDK internal cached value, initialized to 128 by default.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetBcshHue(IMPVI_NUM num, unsigned char *hue);

/**
 * BCSH RGB offset attributes, corresponding to the Tiziano coefft_wb API.
 */
typedef struct {
	unsigned short offset_r;	/**< R channel offset */
	unsigned short offset_g;	/**< G channel offset */
	unsigned short offset_b;	/**< B channel offset */
} IMPISPBCSHRGBOffsetAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset)
 *
 * Set BCSH RGB offset attributes.
 *
 * @param[in] num		The sensor num label.
 * @param[in] offset	The pointer to BCSH RGB offset attributes.
 *
 * @retval 0 means success.
 * @retval Other values mean failure, its value is an error code.
 *
 * @attention Before using it, make sure that 'IMP_ISP_EnableTuning' is working properly.
 */
int32_t IMP_ISP_Tuning_SetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset);

/**
 * @fn int32_t IMP_ISP_Tuning_GetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset)
 *
 * Get BCSH RGB offset attributes.
 *
 * @param[in] num		The sensor num label.
 * @param[out] offset	The pointer to BCSH RGB offset attributes.
 *
 * @retval 0 means success.
 * @retval Other values mean failure, its value is an error code.
 *
 * @attention Before using it, make sure that 'IMP_ISP_EnableTuning' is working properly.
 */
int32_t IMP_ISP_Tuning_GetBcshRGBOffsetAttr(IMPVI_NUM num, IMPISPBCSHRGBOffsetAttr *offset);

/**
 * ISP Module Control
 */
typedef union {
	uint32_t key;							/**< module ctrl key */
	struct {
		unsigned int bitBypassDPC	: 1;	/**< [0] DPC module bypass switch */
		unsigned int bitBypassGIB	: 1;	/**< [1] GIB module bypass switch */
		unsigned int bitBypassLSC	: 1;	/**< [2] LSC module bypass switch */
		unsigned int bitBypassAWBG	: 1;	/**< [3] AWBG module bypass switch */
		unsigned int bitBypassTMO	: 1;	/**< [4] TMO module bypass switch */
		unsigned int bitBypassDMSC	: 1;	/**< [5] DMSC module bypass switch */
		unsigned int bitBypassCCM	: 1;	/**< [6] CCM module bypass switch */
		unsigned int bitBypassGAMMA : 1;	/**< [7] GAMMA module bypass switch */
		unsigned int bitBypassDEFOG : 1;	/**< [8] DEFOG module bypass switch */
		unsigned int bitBypassCSC	: 1;	/**< [9] CSC module bypass switch */
		unsigned int bitBypassLCE	: 1;	/**< [10] LCE module bypass switch */
		unsigned int bitBypassMDNS	: 1;	/**< [11] MDNS module bypass switch */
		unsigned int bitBypassYDNS	: 1;	/**< [12] YDNS module bypass switch */
		unsigned int bitBypassBCSH	: 1;	/**< [13] BCSH module bypass switch */
		unsigned int bitBypassCLM	: 1;	/**< [14] CLM module bypass switch */
		unsigned int bitBypassYSP	: 1;	/**< [15] YSP module bypass switch */
		unsigned int bitBypassSDNS	: 1;	/**< [16] SDNS module bypass switch */
		unsigned int bitBypassCDNS	: 1;	/**< [17] CDNS module bypass switch */
		unsigned int bitBypassCSCCR : 1;	/**< [18] CSCCR module bypass switch */
		unsigned int bitBypassRDNS	: 1;	/**< [19] RDNS module bypass switch */
		unsigned int bitBypassDECMP : 1;	/**< [20] DECMP module bypass switch */
		unsigned int bitRsv0 : 1;	/**< [21] Reserved bit */
		unsigned int bitBypassWDR	: 1;	/**< [22] WDR module bypass switch */
		unsigned int bitRsv1 : 9;	/**< [23~31] Reserved bits */
	};
} IMPISPModuleCtl;

/**
 * @fn int32_t IMP_ISP_Tuning_SetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule)
 *
 * Set the bypass function for each module of the ISP
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] ispmodule ISP Module control.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ispmodule must not be NULL. Prefer IMP_ISP_Tuning_GetModuleControl
 * -> modify selected named bit fields -> Set, so unrelated module states are not overwritten.
 * @attention Cross-platform code must not depend on a fixed binary layout of key;
 * whether a module bit is valid depends on the target platform driver capability.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_SetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule);

/**
 * @fn int32_t IMP_ISP_Tuning_GetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule)
 *
 * Obtain the bypass function of each module of the ISP.
 *
 * @param[in] num			Sensor slot to operate on.
 * @param[out] ispmodule	ISP Module control
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ispmodule must not be NULL. The returned value can be used as a
 * template for a later Set call. Cross-platform code must not depend on a fixed
 * binary layout of key, and reserved bits should not be used as application
 * state.
 * @attention Read or modify only the named bit fields your application needs;
 * field validity depends on the target platform driver capability.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_GetModuleControl(IMPVI_NUM num, IMPISPModuleCtl *ispmodule);

/**
 * ISP module ratio set array list label
 */
typedef enum {
	IMP_ISP_MODULE_SINTER = 0,	/**< sinter denoise array list label */
	IMP_ISP_MODULE_TEMPER,		/**< temper denoise array list label */
	IMP_ISP_MODULE_DRC,			/**< DRC denoise array list label */
	IMP_ISP_MODULE_DPC,			/**< DPC denoise array list label */
	IMP_ISP_MODULE_DEFOG,	   /**< DEFOG denoise array list label */
	IMP_ISP_MODULE_BUTT,		/**< Boundary value; valid parameters must be less than this value */
} IMPISPModuleRatioArrayList;

/**
 * ISP module ratio array unit
 */
typedef struct {
	IMPISPTuningOpsMode en;   /**< module ratio enable, must be less than IMPISP_TUNING_OPS_MODE_BUTT */
	uint8_t ratio;			  /**< module ratio value. The default value is 128, more than 128 (increase strength), and less than 128 (decrease strength) */
} IMPISPRatioUnit;

/**
 * ISP module ratio Attrbution
 */
typedef struct {
	IMPISPRatioUnit ratio_attr[16]; /**< module ratio attr; public enum indexes are defined only up to IMP_ISP_MODULE_BUTT - 1, and the remaining entries are driver-reserved */
} IMPISPModuleRatioAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio)
 *
 * set isp modules ratio.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] ratio module ratio set attrbution.
 *
 * @retval 0 Success.
 * @retval Other value means failure, its value is an error code.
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
 * @attention ratio must not be NULL. For every used ratio_attr[] item, keep the index less than IMP_ISP_MODULE_BUTT and en less than IMPISP_TUNING_OPS_MODE_BUTT.
 * @attention Prefer IMP_ISP_Tuning_GetModule_Ratio -> modify selected modules -> Set, so unrelated module ratios are not overwritten.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_SetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio);

/**
 * @fn int32_t IMP_ISP_Tuning_GetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio)
 *
 * set isp modules ratio.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] ratio	 module ratio set attrbution.
 *
 * @retval 0 Success.
 * @retval Other value means failure, its value is an error code.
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
 * @attention ratio must not be NULL.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_GetModule_Ratio(IMPVI_NUM num, IMPISPModuleRatioAttr *ratio);

/**
 * ISP CSC Matrix Standard
 */
typedef enum {
	IMP_ISP_CG_BT601_FULL,	   /**< BT601 full range */
	IMP_ISP_CG_BT601_LIMITED,  /**< BT601 not full range */
	IMP_ISP_CG_BT709_FULL,	   /**< BT709 full range */
	IMP_ISP_CG_BT709_LIMITED,  /**< BT709 not full range */
	IMP_ISP_CG_BT2020_FULL,	   /**< BT2020 full range */
	IMP_ISP_CG_BT2020_LIMITED, /**< BT2020 not full range */
	IMP_ISP_CG_USER,		   /**< CUSTOM mode. Only in this mode does the current implementation apply Matrix and MatrixIn. */
	IMP_ISP_CG_BUTT,		   /**< Boundary value; valid parameters must be less than this value */
} IMPISPCSCColorGamut;

/**
 * ISP CSC Matrix struct
 */
typedef struct {
	float CscCoef[9];				/**< 3x3 matrix; the current implementation converts it to fixed point by multiplying by 65536 on Set and dividing by 65535 on Get */
	unsigned char CscOffset[2];		/**< [0]:Y offset [1]:UV offset */
	unsigned char CscClip[4];		/**< Y min, Y max, UV min, UV max */
} IMPISPCscMatrix;

/**
 * ISP CSC Attribution
 */
typedef struct {
	IMPISPCSCColorGamut ColorGamut;		/**< RGB to YUV matrix standard, must be less than IMP_ISP_CG_BUTT */
	IMPISPCscMatrix Matrix;				/**< Custom RGB2YUV Matrix */
        IMPISPCscMatrix MatrixIn;           /**< Custom YUV2RGB MatrixIn */
} IMPISPCSCAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc)
 *
 * set csc attr
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] csc	csc attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention csc must not be NULL, and csc->ColorGamut must be less than IMP_ISP_CG_BUTT.
 * @attention When ColorGamut != IMP_ISP_CG_USER, the current implementation only sends the standard matrix selection and ignores Matrix and MatrixIn.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_SetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc);

/**
 * @fn int32_t IMP_ISP_Tuning_GetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc)
 *
 * Get CCM Attr.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[out] csc	csc attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention csc must not be NULL. In the current implementation, if the returned ColorGamut is not IMP_ISP_CG_USER, the whole structure is cleared before ColorGamut is written back, so matrix fields do not contain a valid matrix.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_GetISPCSCAttr(IMPVI_NUM num, IMPISPCSCAttr *csc);

/**
 * ISP CCM Attr
 */
typedef struct {
	IMPISPTuningOpsMode ManualEn;		/**< CCM manual enable; the current implementation passes it as an 8-bit value, so use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISPTuningOpsMode SatEn;			/**< CCM saturation enable in manual mode; the current implementation passes it as an 8-bit value, so use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	float ColorMatrix[9];				/**< Color matrix on manual mode; the current implementation sends it in 1/1024 fixed-point format */
} IMPISPCCMAttr;
/**
 * @fn int32_t IMP_ISP_Tuning_SetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm)
 *
 * set ccm attr
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] ccm	ccm attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ccm must not be NULL. Use only IMPISP_TUNING_OPS_MODE_DISABLE or IMPISP_TUNING_OPS_MODE_ENABLE for ManualEn and SatEn.
 * @attention When processing negative coefficients, the current implementation modifies the caller's ccm->ColorMatrix[i] in place to its absolute value. Keep a private copy before calling if the original signed matrix is still needed.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_SetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm);

/**
 * @fn int32_t IMP_ISP_Tuning_GetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm)
 *
 * Get CCM Attr.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[out] ccm	ccm attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ccm must not be NULL. On success, ColorMatrix is restored from 1/1024 fixed-point values; do not use output fields when the function returns non-zero.
 * @attention Before using this function, IMP_ISP_EnableTuning has been called.
 */
int32_t IMP_ISP_Tuning_GetCCMAttr(IMPVI_NUM num, IMPISPCCMAttr *ccm);

/**
 * ISP Gamma mode enumeration
 */
typedef enum {
	IMP_ISP_GAMMA_CURVE_DEFAULT,	/**< default gamma mode */
	IMP_ISP_GAMMA_CURVE_SRGB,		/**< sRGB gamma mode */
	IMP_ISP_GAMMA_CURVE_REC709,		/**< REC709 gamma mode */
	IMP_ISP_GAMMA_CURVE_HDR,		/**< HDR gamma mode */
	IMP_ISP_GAMMA_CURVE_USER,		/**< user-defined gamma mode; only in this mode is gamma[129] used as a custom curve */
	IMP_ISP_GAMMA_CURVE_BUTT,		/**< Boundary value; valid parameters must be less than this value */
} IMPISPGammaCurveType;

/**
 * Defines the attribute of gamma.
 */
typedef struct {
	IMPISPGammaCurveType Curve_type;	/**< gamma mode, must be less than IMP_ISP_GAMMA_CURVE_BUTT */
	uint16_t gamma[129];				/**< Gamma curve with 129 points; valid when Curve_type is IMP_ISP_GAMMA_CURVE_USER */
} IMPISPGammaAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma)
 *
 * Sets the attributes of ISP gamma.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] gamma		The pointer of the attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention gamma must not be NULL, and gamma->Curve_type must be less than IMP_ISP_GAMMA_CURVE_BUTT.
 * @attention PRJ008 does not support IMP_ISP_GAMMA_CURVE_HDR; availability on
 * PRJ007 and PRJ009/PRJ010 depends on the target ISP driver capability.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma);

/**
 * @fn int32_t IMP_ISP_Tuning_GetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma)
 *
 * Obtains the attributes of gamma.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] gamma	The address of the attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention gamma must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetGammaAttr(IMPVI_NUM num, IMPISPGammaAttr *gamma);

/**
 * statistics color domain
 */
typedef enum {
	IMP_ISP_HIST_ON_RAW,   /**< Raw Domain */
	IMP_ISP_HIST_ON_YUV,   /**< YUV Domain */
} IMPISPHistDomain;

/**
 * statistics hist area struct
 */
typedef struct {
	unsigned int start_h;   /**< Horizontal starting point, in unit of pixel AF statistical value. Horizontal starting point: [1 ~ width], and take an odd number */
	unsigned int start_v;   /**< Vertical starting point, with the unit of pixel AF statistical value. Vertical starting point: [3 ~ height], and take an odd number */
	unsigned char node_h;   /**< the statistics node num in the horizontal [12 ~ 15] */
	unsigned char node_v;   /**< the statistics node num in the vertical [12 ~ 15]*/
} IMPISP3AStatisLocation;

/**
 * AE statistics attributes
 */
typedef struct {
	IMPISPTuningOpsMode ae_sta_en;  /**< AE enable; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;   /**< AE statistics location (Reserved) */
	IMPISPHistDomain hist_domain;   /**< AE Hist statistics color domain (Reserved) */
	unsigned char histThresh[4];    /**< AE Hist Thresh */
} IMPISPAEStatisAttr;

/**
 * AWB statistics value attributes
 */
typedef enum {
	IMP_ISP_AWB_ORIGIN,    /**< Original value */
	IMP_ISP_AWB_LIMITED,   /**< Limited statistics value */
} IMPISPAWBStatisMode;

/**
 * AWB statistics attributes
 */
typedef struct {
	IMPISPTuningOpsMode awb_sta_en;	/**< AWB enable; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;	/**< AWB Statistic area */
	IMPISPAWBStatisMode mode;	/**< AWB Statistic mode (Reserved) */
} IMPISPAWBStatisAttr;

/**
 * AF statistics attributes
 */
typedef struct {
	IMPISPTuningOpsMode af_sta_en;          /**< AF enable; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISP3AStatisLocation local;           /**< AF statistics area */
	unsigned char af_metrics_shift;         /**< The default parameter for reducing the AF statistical value is 0, and 1 represents a reduction of 2 times */
	unsigned short af_delta;                /**< AF statistics low pass fliter weight [0 ~ 64]*/
	unsigned short af_theta;                /**< AF statistics high pass fliter weight [0 ~ 64]*/
	unsigned short af_hilight_th;           /**< AF high light threshold [0 ~ 255]*/
	unsigned short af_alpha_alt;            /**< AF statistics H and V direction weight [0 ~ 64]*/
	unsigned short af_belta_alt;            /**< AF statistics H and V direction weight [0 ~ 64]*/
} IMPISPAFStatisAttr;

/**
 * Statistics info attributes
 */
typedef struct {
	IMPISPAEStatisAttr ae;      /**< AE statistics info attr */
	IMPISPAWBStatisAttr awb;    /**< AWB statistics info attr */
	IMPISPAFStatisAttr af;      /**< AF statistics info attr */
} IMPISPStatisConfig;

/**
 * @fn int32_t IMP_ISP_Tuning_SetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config)
 *
 * set statistics attributes
 *
 * @param[in] num               Sensor slot to operate on.
 * @param[in] statis_config 	statistics configuration.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention statis_config must not be NULL. Fill statistics windows, node
 * counts, thresholds, and weights according to the field comments and driver
 * capability.
 * @attention This API overwrites the whole statistics configuration. Prefer Get -> modify selected fields -> Set.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention Configure AF statistics through the af field in this structure;
 * read regional or global AF statistics through the corresponding AF statistics
 * query APIs.
 */
int32_t IMP_ISP_Tuning_SetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config);

/**
 * @fn int32_t IMP_ISP_Tuning_GetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config)
 *
 * set statistics attributes
 *
 * @param[in] num               Sensor slot to operate on.
 * @param[out] statis_config 	statistics configuration.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention statis_config must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention The tuning driver fills the whole output structure. The caller does
 * not need to preinitialize it, but fields are trustworthy only after success.
 * @attention When modifying statistics configuration, use Get -> modify selected
 * fields -> Set so unrelated AE/AWB/AF windows are not overwritten.
 * @attention To read AF statistics only, use
 * IMP_ISP_Tuning_GetAfStatistics or IMP_ISP_Tuning_GetAFMetricesInfo.
 */
int32_t IMP_ISP_Tuning_GetStatisConfig(IMPVI_NUM num, IMPISPStatisConfig *statis_config);

/**
 * AE integration time unit
 */
typedef enum {
	ISP_CORE_EXPR_UNIT_LINE,			/**< The unit is integration line */
	ISP_CORE_EXPR_UNIT_US,				/**< The unit is millisecond */
} IMPISPAEIntegrationTimeUnit;

/**
 * AE exposure info
 */
typedef struct {
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;	   /**< AE integration time unit */
	IMPISPTuningOpsType AeMode;							   /**< AE freezen enable */
	IMPISPTuningOpsType AeIntegrationTimeMode;			   /**< AE integration time manual */
	IMPISPTuningOpsType AeAGainManualMode;				   /**< AE sensor analog gain manual */
	IMPISPTuningOpsType AeDGainManualMode;				   /**< AE sensor digital gain manuali (Reserve) */
	IMPISPTuningOpsType AeIspDGainManualMode;			   /**< AE ISP digital gain manual */
	uint32_t AeIntegrationTime;							   /**< AE integration time value */
	uint32_t AeAGain;									   /**< AE sensor analog gain value */
	uint32_t AeDGain;									   /**< AE sensor digital gain value (Reserve) */
	uint32_t AeIspDGain;								   /**< AE ISP digital gain value */

	IMPISPTuningOpsType AeMinIntegrationTimeMode;		   /**< Reserve */
	IMPISPTuningOpsType AeMinAGainMode;					   /**< AE min analog gain enable */
	IMPISPTuningOpsType AeMinDgainMode;					   /**< Reserve */
	IMPISPTuningOpsType AeMinIspDGainMode;				   /**< Reserve */
	IMPISPTuningOpsType AeMaxIntegrationTimeMode;		   /**< AE max integration time enable */
	IMPISPTuningOpsType AeMaxAGainMode;					   /**< AE max sensor analog gain enable */
	IMPISPTuningOpsType AeMaxDgainMode;					   /**< AE max sensor digital gain enable (Reserve) */
	IMPISPTuningOpsType AeMaxIspDGainMode;				   /**< AE max isp digital gain enable */
	uint32_t AeMinIntegrationTime;						   /**< AE min integration time */
	uint32_t AeMinAGain;								   /**< AE min sensor analog gain */
	uint32_t AeMinDgain;								   /**< AE min sensor digital gain (Reserve) */
	uint32_t AeMinIspDGain;								   /**< AE min isp digital gain */
	uint32_t AeMaxIntegrationTime;						   /**< AE max integration time */
	uint32_t AeMaxAGain;								   /**< AE max sensor analog gain */
	uint32_t AeMaxDgain;								   /**< AE max sensor digital gain (Reserve) */
	uint32_t AeMaxIspDGain;								   /**< AE max isp digital gain */

	/* AE Manual mode attr for short frame on WDR mode*/
	IMPISPTuningOpsType AeShortMode;						/**< AE freezen enable */
	IMPISPTuningOpsType AeShortIntegrationTimeMode;			/**< AE integration time manual */
	IMPISPTuningOpsType AeShortAGainManualMode;				/**< AE sensor analog gain manual */
	IMPISPTuningOpsType AeShortDGainManualMode;				/**< AE sensor digital gain manual */
	IMPISPTuningOpsType AeShortIspDGainManualMode;			/**< AE ISP digital gain manual */
	uint32_t AeShortIntegrationTime;						/**< AE integration time value */
	uint32_t AeShortAGain;									/**< AE sensor analog gain value */
	uint32_t AeShortDGain;									/**< AE sensor digital gain value */
	uint32_t AeShortIspDGain;								/**< AE ISP digital gain value */

	IMPISPTuningOpsType AeShortMinIntegrationTimeMode;		/**< Reserve */
	IMPISPTuningOpsType AeShortMinAGainMode;				/**< AE min analog gain enable */
	IMPISPTuningOpsType AeShortMinDgainMode;				/**< Reserve */
	IMPISPTuningOpsType AeShortMinIspDGainMode;				/**< Reserve */
	IMPISPTuningOpsType AeShortMaxIntegrationTimeMode;		/**< AE max integration time enable */
	IMPISPTuningOpsType AeShortMaxAGainMode;				/**< AE max sensor analog gain enable */
	IMPISPTuningOpsType AeShortMaxDgainMode;				/**< AE max sensor digital gain enable */
	IMPISPTuningOpsType AeShortMaxIspDGainMode;				/**< AE max isp digital gain enable */
	uint32_t AeShortMinIntegrationTime;						/**< AE min integration time */
	uint32_t AeShortMinAGain;								/**< AE min sensor analog gain */
	uint32_t AeShortMinDgain;								/**< AE min sensor digital gain */
	uint32_t AeShortMinIspDGain;							/**< AE min isp digital gain */
	uint32_t AeShortMaxIntegrationTime;						/**< AE max integration time */
	uint32_t AeShortMaxAGain;								/**< AE max sensor analog gain */
	uint32_t AeShortMaxDgain;								/**< AE max sensor digital gain */
	uint32_t AeShortMaxIspDGain;							/**< AE max isp digital gain */
} IMPISPAEExprInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
 *
 * get ae exposure info
 *
 * @param[in]   num				   Sensor slot to operate on.
 * @param[in]  exprinfo			   ae exposure info.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * //Main switch in manual mode.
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
 * //Main switch in short manual mode.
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
 * @attention exprinfo must not be NULL. Keep each IMPISPTuningOpsType field
 * and exposure/gain value within sensor, ISP, and driver capability.
 * @attention This API sends the whole AE exposure structure. Prefer IMP_ISP_Tuning_GetAeExprInfo -> modify selected fields -> Set, so WDR short-frame and unrelated fields are not overwritten.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
 *
 * get ae exposure info
 *
 * @param[in]   num				   Sensor slot to operate on.
 * @param[out]  exprinfo			   ae exposure info.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention exprinfo must not be NULL.
 * @attention Use IMP_ISP_Tuning_GetAeOnlyReadAttr for read-only runtime data such as total gain, exposure value, AE convergence state, and luma.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo);

/**
 * AE read-only attribute
 */
typedef struct {
	uint32_t TotalGainDb;			/**< Ae total gain, Unit is db */
	uint32_t TotalGainDbShort;		/**< Ae total gain of short frames, Unit is db */
	uint64_t ExposureValue;			/**< Ae exposure value, integration time x again x dgain */
	uint32_t EVLog2;				/**< Ae exposure value, This value is log-operated */
	uint32_t luma;					/**< Ae luma */
	uint32_t luma_scence;			/**< Ae scene */
	int stable;						/**< Ae State of convergence */
	uint32_t target;				/**< Current target brightness */
	uint32_t ae_mean;				/**< The current statistical average of AE after superimposing the weights */
    uint32_t bv;	/**< Ambient brightness value */
} IMPISPAeOnlyReadAttr;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_NUM num, IMPISPAeOnlyReadAttr *OnlyReadAttr)
 *
 * Get the AE read-only attribute
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] OnlyReadAttr		AE read-only attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention OnlyReadAttr must not be NULL. This structure is read-only and has no matching Set API.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_NUM num, IMPISPAeOnlyReadAttr *OnlyReadAttr);

/**
 * Target luminance meter
 */
typedef struct {
	IMPISPTuningOpsMode enable;		/**< Enables the target luminance meter; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint64_t at[15];				/**< Target brightness Indicates the target brightness of the table */
} IMPISPAeAtList;

/**
 * Exposure gain meter
 */
typedef struct {
	IMPISPTuningOpsMode enable;		/**< Enable the exposure gain meter; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint64_t list[15];				/**< Exposure gain meter table */
} IMPISPAeEvList;

/**
 * AE target attribute
 */
typedef struct {
	IMPISPTuningOpsMode atCompEn;		/**< AE target brightness compensation enable; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t atComp;					/**< AE Target brightness adjustment intensity (0 ~ 255, less than 128 becomes dark, greater than 128 becomes bright) */
	IMPISPAeAtList at;					/**< Target luminance meter */
	IMPISPAeEvList ev;					/**< Exposure gain meter */
} IMPISPAeTargetAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr)
 *
 * Set AE target attribute
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] attr		AE target attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. Use
 * IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE for enable and atCompEn.
 * @attention This API overwrites the whole AE target attribute. Prefer Get -> modify selected fields -> Set.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr)
 *
 * Get AE target attribute
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] attr		AE target attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeTargetAttr(IMPVI_NUM num, IMPISPAeTargetAttr *attr);

/**
 * AE start point attribute
 */
typedef struct {
	IMPISPTuningOpsMode enable;			/**< Enable the start point of AE; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t value;						/**< EV value of AE starting point */
} IMPISPAeStartAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr)
 *
 * Set the AE start point property.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] attr		AE start point attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this only after IMP_ISP_Open has returned successfully; it
 * does not depend on IMP_ISP_EnableTuning.
 * @attention num must be a valid sensor slot in [IMPVI_MAIN, IMPVI_BUTT - 1].
 * @attention attr must not be NULL. Use
 * IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE for enable.
 * @attention The enable parameter will automatically reset to disable after taking effect.
 */
int32_t IMP_ISP_Tuning_SetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr)
 *
 * Get the AE start point property.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] attr		AE start point attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention IMP_ISP_Open must have returned successfully before this call; this API does not depend on IMP_ISP_EnableTuning.
 * @attention num must be a valid sensor slot, and attr must not be NULL.
 * @attention Platform support depends on the target SDK and ISP driver version; production applications should confirm valid returned data on the target SDK before relying on it.
 */
int32_t IMP_ISP_Tuning_GetAeStartAttr(IMPVI_NUM num, IMPISPAeStartAttr *attr);

/**
 * Highlight Compensation or backlight compensation mode
 */
typedef enum {
    IMPISP_HBLC_DISABLE,	/**< Disable highlight and backlight compensation */
    IMPISP_HLC_ENABLE,	/**< Enable highlight compensation */
    IMPISP_BLC_ENABLE,	/**< Enable backlight compensation */
} IMPISPAeLightCompensationMode;

/**
 * Highlight Compensation or backlight compensation attributes
 */
typedef struct {
    IMPISPAeLightCompensationMode mode;	/**< Highlight or backlight compensation mode */
    uint8_t strength;	/**< Strength, range 1~128 */
}IMPISPAeLightCompensationAttr;
/**
 * @fn int32_t IMP_ISP_Tuning_SetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr)
 *
 * Set AE Highlight Compensation or backlight compensation attributes.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] attr		AE highlight Compensation or backlight compensation attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. Fill mode and strength according to
 * the field comments.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr);

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr)
 *
 * Get AE Highlight Compensation or backlight compensation attributes.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[out] attr		AE highlight Compensation or backlight compensation attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeLightCompensation(IMPVI_NUM num, IMPISPAeLightCompensationAttr *attr);

/**
 * awb gain
 */
typedef struct {
	uint32_t rgain;		/**< awb r-gain */
	uint32_t bgain;		/**< awb b-gain */
} IMPISPAWBGain;

/**
 * awb mode
 */
typedef enum {
	ISP_CORE_WB_MODE_AUTO = 0,			/**< auto mode */
	ISP_CORE_WB_MODE_MANUAL,			/**< manual mode */
	ISP_CORE_WB_MODE_DAY_LIGHT,			/**< day light mode */
	ISP_CORE_WB_MODE_CLOUDY,			/**< cloudy mode */
	ISP_CORE_WB_MODE_INCANDESCENT,		/**< incandescent mode */
	ISP_CORE_WB_MODE_FLOURESCENT,		/**< flourescent mode */
	ISP_CORE_WB_MODE_TWILIGHT,			/**< twilight mode */
	ISP_CORE_WB_MODE_SHADE,				/**< shade mode */
	ISP_CORE_WB_MODE_WARM_FLOURESCENT,	/**< warm flourescent mode */
	ISP_CORE_WB_MODE_COLORTEND,			/**< Color Trend Mode */
} IMPISPAWBMode;

/**
 * AWB custom mode attributes
 */
typedef struct {
	IMPISPTuningOpsMode customEn;  /**< awb custom enable */
	IMPISPAWBGain gainH;		   /**< awb gain on high ct */
	IMPISPAWBGain gainM;		   /**< awb gain on medium ct */
	IMPISPAWBGain gainL;		   /**< awb gain on low ct */
	uint32_t ct_node[4];		   /**< awb custom mode nodes */
} IMPISPAWBCustomModeAttr;

/**
 * AWB attributes
 */
typedef struct isp_core_wb_attr{
	IMPISPAWBMode mode;						/**< awb mode */
	IMPISPAWBGain gain_val;			/**< awb gain on manual mode */
	IMPISPTuningOpsMode awb_frz;			/**< awb frz enable */
	IMPISPAWBCustomModeAttr custom;			/**< AWB custom attributes */
} IMPISPWBAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr)
 *
 * set AWB attributes
 *
 * @param[in]  num					  Sensor slot to operate on.
 * @param[in]  attr					  AWB attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention attr must not be NULL. Use AWB modes defined in this header and
 * IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE for switch enums.
 * @attention This API overwrites the whole AWB attribute. Prefer Get -> modify selected fields -> Set; manual gains are meaningful only when mode = ISP_CORE_WB_MODE_MANUAL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr)
 *
 * get AWB attributes
 *
 * @param[in]   num					   Sensor slot to operate on.
 * @param[out]  attr					   AWB attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention attr must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAwbAttr(IMPVI_NUM num, IMPISPWBAttr *attr);

/**
 * AF statistics-zone weight table.
 */
typedef struct {
	unsigned char weight[15][15];	/**< 15x15 AF statistics-zone weights */
} IMPISPWeight;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight)
 *
 * set zone weighting for AF
 *
 * @param[in] num			Sensor slot to operate on.
 * @param[in] af_weight		af weight
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention af_weight must not be NULL. This API overwrites the whole 15x15 AF weight table; fill the whole structure before calling.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight)
 *
 * get zone weighting for AF
 *
 * @param[in] num			 Sensor slot to operate on.
 * @param[out] af_weight	 af weight
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention af_weight must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAfWeight(IMPVI_NUM num, IMPISPWeight *af_weight);

/**
 * AWB statistics-zone weight table.
 */
typedef struct {
	unsigned char weight[32][32];	/**< 32x32 AWB statistics-zone weights */
} IMPISPAwbWeight;
/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight)
 *
 * Set AWB weight
 *
 * @param[in] num					  Sensor slot to operate on.
 * @param[in] awb_weight			  awb weight.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention awb_weight must not be NULL. This API overwrites the whole 32x32 AWB weight table; fill the whole structure before calling.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight)
 *
 * Get AWB weight
 *
 * @param[in]	 num					 Sensor slot to operate on.
 * @param[out]	 awb_weight				 awb weight.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention awb_weight must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAwbWeight(IMPVI_NUM num, IMPISPAwbWeight *awb_weight);

/**
 * AWB per-channel statistics-zone values.
 */
typedef struct {
	unsigned int zone[32][32];	/**< 32x32 statistics-zone values */
}IMPISPAwbStatisZone;
/**
 * AWB statistics info
 */
typedef struct {
	IMPISPAwbStatisZone awb_r;	  /**< AWB R channel statistics value */
	IMPISPAwbStatisZone awb_g;	  /**< AWB G channel statistics value */
	IMPISPAwbStatisZone awb_b;	  /**< AWB B channel statistics value */
} IMPISPAWBStatisInfo;

/**
* @fn int32_t IMP_ISP_Tuning_GetAwbStatistics(IMPVI_NUM num, IMPISPAWBStatisInfo *awb_statis)
*
* Get AWB statistics
*
* @param[in]   num					   Sensor slot to operate on.
* @param[out]  awb_statis			   awb statistics.
*
* @retval 0 Success.
* @retval Non-zero Failure, error code returned.
*
* @attention awb_statis must not be NULL. This API only reads statistics.
* @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
*/
int32_t IMP_ISP_Tuning_GetAwbStatistics(IMPVI_NUM num, IMPISPAWBStatisInfo *awb_statis);

/**
 * AWB Global statistics
 */
typedef struct {
	IMPISPAWBGain statis_weight_gain;	/**< awb global weight gain */
	IMPISPAWBGain statis_gol_gain;		/**< awb global gain */
} IMPISPAWBGlobalStatisInfo;

/**
* @fn int32_t IMP_ISP_Tuning_GetAwbGlobalStatistics(IMPVI_NUM num, IMPISPAWBGlobalStatisInfo *awb_statis)
*
* Get AWB global statistics
*
* @param[in]   num					   Sensor slot to operate on.
* @param[out]  awb_statis			   awb statistics.
*
* @retval 0 Success.
* @retval Non-zero Failure, error code returned.
*
* @attention awb_statis must not be NULL. This API only reads statistics.
* @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
*/
int32_t IMP_ISP_Tuning_GetAwbGlobalStatistics(IMPVI_NUM num, IMPISPAWBGlobalStatisInfo *awb_statis);

/**
 * statistics info each area
 */
typedef struct {
	uint32_t statis[15][15];	/**< 15x15 zone statistics */
}  __attribute__((packed, aligned(1))) IMPISPStatisZone;

/**
 * AE statistics info
 */
typedef struct {
	unsigned short ae_hist_5bin[5];			/**< AE hist bin value [0 ~ 65535] */
	uint32_t ae_hist_256bin[256];			/**< AE hist bin value, is the true value of pixels num each bin */
	IMPISPStatisZone ae_statis;				/**< AE statistics info */
}  __attribute__((packed, aligned(1))) IMPISPAEStatisInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeStatistics(IMPVI_NUM num, IMPISPAEStatisInfo *ae_statis)
 *
 * Obtain AE statistical information.
 *
 * @param[in]   num				   Sensor slot to operate on.
 * @param[out]  ae_statis		   ae statistics.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ae_statis must not be NULL. This API only reads statistics.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeStatistics(IMPVI_NUM num, IMPISPAEStatisInfo *ae_statis);

/**
 * AF statistics info each area
 */
typedef struct {
	IMPISPStatisZone Af_Fir0;	/**< AF FIR0 statistics */
	IMPISPStatisZone Af_Fir1;	/**< AF FIR1 statistics */
	IMPISPStatisZone Af_Iir0;	/**< AF IIR0 statistics */
	IMPISPStatisZone Af_Iir1;	/**< AF IIR1 statistics */
	IMPISPStatisZone Af_YSum;	/**< AF luminance-sum statistics */
	IMPISPStatisZone Af_HighLumaCnt;	/**< AF high-luminance pixel-count statistics */
} IMPISPAFStatisInfo;
/**
 * @fn int32_t IMP_ISP_Tuning_GetAfStatistics(IMPVI_NUM num, IMPISPAFStatisInfo *af_statis)
 *
 * Obtain AF statistical information.
 *
 * @param[in]	 num					 Sensor slot to operate on.
 * @param[out]	 af_statis				 af statistics.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention af_statis must not be NULL. This API only reads statistics.
 * @attention On PRJ008, the current implementation first reads a linear array from the driver and then converts it to the public six 15x15 zones.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention This API reads only regional statistics. Configure AF windows,
 * shift, thresholds, and related parameters through
 * IMP_ISP_Tuning_GetStatisConfig -> modify IMPISPStatisConfig.af ->
 * IMP_ISP_Tuning_SetStatisConfig.
 * @attention Configure AF statistics and read statistics results through the
 * documented statistics configuration and AF statistics query APIs.
 */
int32_t IMP_ISP_Tuning_GetAfStatistics(IMPVI_NUM num, IMPISPAFStatisInfo *af_statis);

/**
 * AE statistics-zone weight table.
 */
typedef struct {
	unsigned char weight[15][15];	/**< 15x15 AE statistics-zone weights */
} IMPISPAeWeight;
/**
 * AE weight attribute
 */
typedef struct {
	IMPISPTuningOpsMode weight_enable; /**< global weight set enable; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	IMPISPAeWeight ae_weight;			 /**< global weight value (0 ~ 8)*/
} IMPISPAEWeightAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight)
 *
 * set ae weight
 *
 * @param[in] num			   Sensor slot to operate on.
 * @param[in] ae_weight	ae weight.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ae_weight must not be NULL. This API overwrites the whole 15x15 AE weight table; fill the whole structure before calling.
 * @attention weight_enable and weight values should follow the field comment;
 * weight values use 0~8.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight)
 *
 * get ae weight
 *
 * @param[in] num			   Sensor slot to operate on.
 * @param[out] ae_weight		ae weight.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ae_weight must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeWeight(IMPVI_NUM num, IMPISPAEWeightAttr *ae_weight);

/**
 * AF global statistical value information.
 */
 typedef struct {
	 uint32_t af_metrics;		/**< AF Main metrics */
	 uint32_t af_metrics_alt;	/**< AF second metrics */
	 uint8_t af_frame_num;		/**< AF frame num */
 } IMPISPAFMetricsInfo;

/**
 * @fn int32_t IMP_ISP_Tuning_GetAFMetricesInfo(IMPVI_NUM num, IMPISPAFMetricsInfo *metric)
 *
 * Obtain the global statistical information of AF.
 *
 * @param[in]	 num						Sensor slot to operate on.
 * @param[out]	 metric						af metrics.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention metric must not be NULL. This API only reads AF global metrics.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention This API reads global AF metrics. For regional statistics, use
 * IMP_ISP_Tuning_GetAfStatistics; to adjust AF statistics parameters, use
 * the af field of IMP_ISP_Tuning_SetStatisConfig.
 */
int32_t IMP_ISP_Tuning_GetAFMetricesInfo(IMPVI_NUM num, IMPISPAFMetricsInfo *metric);

/**
 * AE exposure list attr
 */
typedef struct {
	IMPISPTuningOpsMode mode;	/**< Exposure-list switch; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	uint32_t elist[5*16];	/**< Column order instruction: reserve | exposure time(us) | again | dgain | reserve */
} IMPISPAeExpListAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr)
 *
 * Set AE exposure list.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr Attribute structure for this API.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. Fill mode and elist according to the
 * field comments and sensor capability.
 * @attention This API overwrites the whole AE exposure list. Prefer Get -> modify selected fields -> Set.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr)
 *
 * Get AE exposure list.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[out] attr Attribute structure for this API.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAeExpList(IMPVI_NUM num, IMPISPAeExpListAttr *attr);

/**
 * AE flicker status flag.
 */
typedef struct {
		int flag;	/**< flicker status flag */
} IMPISPFlickerFlag;

/**
* @fn int32_t IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_NUM num, IMPISPFlickerFlag *attr);
*
* Get flicker state
*
* @param[in] num corresponds to the label of the sensor
* @param[out] attr Returned attribute structure.ibute
*
* @code
* int ret = 0;
* IMPISPFlickerFlag attr;
* ret = IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_MAIN,  &attr);
* if(ret){
*		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAEFlickerFlag error ! \n");
*		return -1;
*}
* @endcode
*
* @retval 0 Success
* @retval non-0 fails, returns an error code
*
* @attention attr must not be NULL. This API only reads the AE flicker state.
* @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
* @attention When using this function, it only returns the result when the environment is stable. If the environment keeps changing, the state may be delayed.
*/
int32_t IMP_ISP_Tuning_GetAEFlickerFlag(IMPVI_NUM num, IMPISPFlickerFlag *attr);

/**
 * AWB read-only attribute.
 */
typedef struct {
	unsigned int ct;			/**< AWB Current color temperature */
} IMPISPAwbOnlyReadAttr;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAwbOnlyReadAttr(IMPVI_NUM num, IMPISPAwbOnlyReadAttr *Attr)
 *
 * Get AWB read-only attribute.
 *
 * @param[in]	num						Sensor slot to operate on.
 * @param[out]	Attr				   AWB read-only attribute.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Attr must not be NULL. This structure is filled only by the Get API and has no matching Set API.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAwbOnlyReadAttr(IMPVI_NUM num, IMPISPAwbOnlyReadAttr *Attr);

/**
 * AWB stable state.
 */
typedef struct {
	unsigned int awb_state;		/**< AWB algorithm stable state 0:stable 1:unstable*/
} IMPISPAwbStableStatus;

 /**
 * @fn int32_t IMP_ISP_Tuning_GetAwbStable(IMPVI_NUM num, IMPISPAwbStableStatus *status)
 *
 * Get AWB stable state.
 *
 * @param[in]	num						Sensor slot to operate on.
 * @param[out]	status					AWB stable state.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention status must not be NULL. This structure is filled only by the Get API and has no matching Set API.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAwbStable(IMPVI_NUM num, IMPISPAwbStableStatus *status);

/**
 * ISP AutoZoom Attribution
 */
typedef struct {
	int32_t zoom_chx_en[3];		/**< auto zoom enable for each channel, 0: disable, non-zero: enable */
	int32_t zoom_left[3];		/**< the start pixel in horizen on zoom area */
	int32_t zoom_top[3];		/**< the start pixel in vertical on zoom are */
	int32_t zoom_width[3];		/**< zoom area width */
	int32_t zoom_height[3];		/**< zoom area height */
} IMPISPAutoZoom;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom)
 *
 * set auto-zoom attributes
 *
 * @param[in] num				Sensor slot to operate on.
 * @param[in] ispautozoom		auto-zoom attributes
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ispautozoom must not be NULL. Keep each enabled channel's
 * left/top/width/height inside the source image.
 * @attention This API overwrites all three AutoZoom channel configurations. Prefer Get -> modify selected fields -> Set.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom)
 *
 * get auto-zoom attributes
 *
 * @param[in]  num				 Sensor slot to operate on.
 * @param[out] ispautozoom		 auto-zoom attributes
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention ispautozoom must not be NULL.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetAutoZoom(IMPVI_NUM num, IMPISPAutoZoom *ispautozoom);

/**
 * fill data type of Mask parameters
 */
typedef enum {
	IMPISP_MASK_TYPE_RGB = 0, /**< RGB type; when SetMaskBlock/SetDrawBlock is enabled, the current implementation converts it to YUV with a BT.601 formula before sending it */
	IMPISP_MASK_TYPE_YUV = 1, /**< YUV type */
} IMPISP_MASK_TYPE;

/**
 * fill data value of Mask parameters
 */
typedef struct color_value {
	/**
	 * RGB fill values.
	 */
	struct {
		unsigned char r_value;	/**< R offset of RGB type */
		unsigned char g_value;	/**< G offset of RGB type */
		unsigned char b_value;	/**< B offset of RGB type */
	} argb;					/**< RGB type */
	/**
	 * YUV fill values.
	 */
	struct {
		unsigned char y_value;	/**< Y offset of YUV type */
		unsigned char u_value;	/**< U offset of YUV type */
		unsigned char v_value;	/**< V offset of YUV type */
	} ayuv;					/**< YUV type */
} IMP_ISP_COLOR_VALUE;

/**
 * Mask parameters of each channel
 */
typedef struct isp_mask_block_par {
	uint8_t chx;			  /**< Channel Number (range: 0 to 2) */
	uint8_t pinum;			  /**< Block NUMBER (range: 0 to 3) */
	uint8_t mask_en;		  /**< mask enable, 0: disable, non-zero: enable */
	uint16_t mask_pos_top;	  /**< y of mask position */
	uint16_t mask_pos_left;   /**< x of mask position  */
	uint16_t mask_width;	  /**< mask block width */
	uint16_t mask_height;	  /**< mask block height */
	IMPISP_MASK_TYPE mask_type;		/**< mask type */
	IMP_ISP_COLOR_VALUE mask_value;  /**< mask value */
} IMPISPMaskBlockAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask)
 *
 * Set Mask Attr.
 *
 * @param[in] num		Sensor slot to operate on.
 * @param[in] mask		Mask attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention mask must not be NULL; chx should be 0~2, pinum should be 0~3, and mask_type should be IMPISP_MASK_TYPE_RGB or IMPISP_MASK_TYPE_YUV.
 * @attention Keep enabled rectangles inside the target channel image.
 * @attention When mask_type == IMPISP_MASK_TYPE_RGB and the block is enabled, the current implementation modifies mask->mask_value by converting RGB to YUV before sending it.
 * @attention The current implementation uses chx * pinum as its cache index, not a unique linear index; Get-returned color type and value may be affected by that implementation.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask)
 *
 * Get Mask Attr.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[out]	mask		Mask attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Fill mask->chx and mask->pinum before calling; mask must not be NULL.
 * @attention After reading from the driver, the current implementation overwrites mask_type and RGB color fields from an SDK internal cache indexed by chx * pinum.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetMaskBlock(IMPVI_NUM num, IMPISPMaskBlockAttr *mask);

/**
 * OSD picture type
 */
typedef enum {
	IMP_ISP_PIC_ARGB_8888,	/**< ARGB8888 */
	IMP_ISP_PIC_ARGB_1555,	/**< ARBG1555 */
	IMP_ISP_PIC_ARGB_1100,	/**< AC 2bit */
} IMPISPPICTYPE;

/**
 * OSD type
 */
typedef enum {
	IMP_ISP_ARGB_TYPE_BGRA = 0,	/**< BGRA component order */
	IMP_ISP_ARGB_TYPE_GBRA,	/**< GBRA component order */
	IMP_ISP_ARGB_TYPE_BRGA,	/**< BRGA component order */
	IMP_ISP_ARGB_TYPE_RBGA,	/**< RBGA component order */
	IMP_ISP_ARGB_TYPE_GRBA,	/**< GRBA component order */
	IMP_ISP_ARGB_TYPE_RGBA,	/**< RGBA component order */

	IMP_ISP_ARGB_TYPE_ABGR = 8,	/**< ABGR component order */
	IMP_ISP_ARGB_TYPE_AGBR,	/**< AGBR component order */
	IMP_ISP_ARGB_TYPE_ABRG,	/**< ABRG component order */
	IMP_ISP_ARGB_TYPE_AGRB,	/**< AGRB component order */
	IMP_ISP_ARGB_TYPE_ARBG,	/**< ARBG component order */
	IMP_ISP_ARGB_TYPE_ARGB,	/**< ARGB component order */
} IMPISPARGBType;

/**
 * ISP OSD picture-block attributes.
 */
typedef struct {
	uint8_t pinum;				   /**< Picture-block index, currently valid in the range 0~7 */
	uint8_t  osd_enable;		   /**< Block enable flag; 0 clears/disables the block, non-zero enables it */
	uint16_t osd_left;			   /**< Top-left X coordinate; when enabled, osd_left + osd_width must stay inside the current crop width */
	uint16_t osd_top;			   /**< Top-left Y coordinate; when enabled, osd_top + osd_height must stay inside the current crop height */
	uint16_t osd_width;			   /**< Block width; when enabled, it must not exceed the current crop width */
	uint16_t osd_height;		   /**< Block height; when enabled, it must not exceed the current crop height */
	char *osd_image;			   /**< Start address of the picture buffer; it must remain valid during the call, and whether the driver copies it is platform-defined */
	uint16_t osd_stride;		   /**< Row stride in bytes; for example, a 320x240 RGBA8888 image uses 320 * 4 */
} IMPISPOSDBlockAttr;

/**
 * Four-entry palette values for 2-bit OSD pictures.
 */
typedef struct {
	uint8_t osd_value_r[4];		/**< Red component for pixel values 0~3 */
	uint8_t osd_value_g[4];		/**< Green component for pixel values 0~3 */
	uint8_t osd_value_b[4];		/**< Blue component for pixel values 0~3 */
	uint8_t osd_value_alpha[4];	/**< Alpha component for pixel values 0~3 */
} tisp_osd_2bit_value;

/**
 * ISP OSD group-level attributes.
 */
typedef struct {
	IMPISPPICTYPE osd_type;							/**< Picture format for the selected group */
	IMPISPARGBType osd_argb_type;					/**< Component ordering for ARGB pictures */
	IMPISPTuningOpsMode osd_pixel_alpha_disable;	/**< Whether per-pixel alpha from the image data is ignored */
	tisp_osd_2bit_value osd_rgb_value;				/**< Palette values used when osd_type is IMP_ISP_PIC_ARGB_1100 */
	uint8_t osd_overlap;							/**< Overlap-handling switch; the API applies it as a shared OSD-path setting */
	uint8_t osd_group;							    /**< Target group index, currently valid in the range 0~1 */
} IMPISPOSDAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr)
 *
 * Set ISP OSD group-level format attributes.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[in]	attr		group-level OSD attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetOSDAttr error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @remark attr->osd_group selects group 0 or group 1; the picture format, ARGB ordering, per-pixel alpha policy, and 2-bit palette are stored into that group.
 * @remark attr->osd_overlap is a shared overlap-handling switch for the current sensor's OSD path.
 *
 * @attention attr must not be NULL. Use values defined in this header for
 * osd_type, osd_argb_type, and osd_pixel_alpha_disable.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning has been called and tuning is running.
 * @attention attr->osd_group must stay in the 0~1 range.
 */
int32_t IMP_ISP_Tuning_SetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr)
 *
 * Get ISP OSD group-level format attributes.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[out]	attr		group-level OSD attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @remark Set attr->osd_group to the target group (0 or 1) before calling this API. The returned values belong to that group.
 *
 * @attention attr must not be NULL. Fill attr->osd_group before calling.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning has been called and tuning is running.
 * @attention attr->osd_group must stay in the 0~1 range.
 */
int32_t IMP_ISP_Tuning_GetOSDAttr(IMPVI_NUM num, IMPISPOSDAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr)
 *
 * Set ISP OSD picture-block attributes.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[in]	attr		picture-block attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @remark attr->pinum selects the target picture block, currently valid in the range 0~7.
 * @remark When attr->osd_enable is non-zero, the API checks the block width/height and left + width, top + height against the current crop window.
 * @remark When attr->osd_enable is 0, the API clears the saved configuration of that block.
 *
 * @attention attr must not be NULL. The buffer pointed to by osd_image must remain valid at least for the duration of this call; whether the driver copies the image data is platform-defined.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning has been called and tuning is running.
 */
int32_t IMP_ISP_Tuning_SetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr)
 *
 * Get ISP OSD picture-block attributes.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[out]	attr		picture-block attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @remark Set attr->pinum to the target picture-block index before calling this API.
 * @remark If the target block is currently disabled, the returned osd_enable is 0 and the position, size, address, and stride fields are cleared or set to NULL.
 *
 * @attention attr must not be NULL. Fill attr->pinum before calling.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning has been called and tuning is running.
 */
int32_t IMP_ISP_Tuning_GetOSDBlock(IMPVI_NUM num, IMPISPOSDBlockAttr *attr);

/**
 * Draw window attributes
 */
typedef struct {
	uint8_t  enable;		   /**< draw window enable, 0: disable, non-zero: enable */
	uint16_t left;			   /**< window start pixel in horizental */
	uint16_t top;			   /**< window start pixel in vertical */
	uint16_t width;			   /**< window width */
	uint16_t height;		   /**< window height */
	IMP_ISP_COLOR_VALUE color; /**< window color */
	uint8_t  line_width;		   /**< window line width */
	uint8_t  alpha;			   /**< window alpha (3bit) */
	uint8_t  msk_en;		   /**< mosaic enable */
}IMPISPDrawWindAttr;

/**
 * Draw range attributes
 */
typedef struct {
	uint8_t  enable;			  /**< draw range enable, 0: disable, non-zero: enable */
	uint16_t left;				  /**< range start pixel in horizental */
	uint16_t top;				  /**< range start pixel in vertical */
	uint16_t width;				  /**< range width */
	uint16_t height;			  /**< range height */
	IMP_ISP_COLOR_VALUE color;	  /**< range color */
	uint8_t  line_width;		  /**< range line width */
	uint8_t  alpha;				  /**< range alpha(3bit) */
	uint16_t extend;			  /**< range extend */
	uint8_t  msk_en;		   /**< mosaic enable */
} IMPISPDrawRangAttr;

/**
 * Draw line attributes
 */
typedef struct {
	uint8_t  enable;		   /**< draw line enable, 0: disable, non-zero: enable */
	uint16_t startx;		   /**< line start pixel in horizental */
	uint16_t starty;		   /**< line start pixel in vertical */
	uint16_t endx;			   /**< line width */
	uint16_t endy;			   /**< line height */
	IMP_ISP_COLOR_VALUE color; /**< line color */
	uint8_t  width;			   /**< line line width */
	uint8_t  alpha;			   /**< line alpha */
} IMPISPDrawLineAttr;

/**
 * Draw cover attributes
 */
typedef struct {
	uint8_t  enable;			/**< Draw cover enable, 0: disable, non-zero: enable */
	uint16_t x;				/**< Draw cover start pixel in horizental */
	uint16_t y;				/**< Draw cover start pixel in vertical */
	uint16_t width;			/**< Draw cover width */
	uint16_t height;			/**< Draw cover height */
	IMP_ISP_COLOR_VALUE color;	/**< Draw cover color */
	uint8_t  line_width;		/**< Draw cover line width */
	uint8_t  alpha;			/**< Draw cover alpha */
	uint8_t  msk_en;			/**< Mosaic enable */
} IMPISPDrawCoverAttr;

/**
 * Draw type
 */
typedef enum {
	IMP_ISP_DRAW_WIND,		/**< Draw window */
	IMP_ISP_DRAW_RANGE,		/**< Draw range */
	IMP_ISP_DRAW_LINE,		/**< Draw line */
	IMP_ISP_DRAW_COVER,		/**< Draw cover */
} IMPISPDrawType;

/**
 * Draw unit Attribution
 */
typedef struct {
	uint8_t pinum;					   /**< Block NUMBER (range: 0 to 19) */
	uint8_t msk_size;				   /**< Mask size, range: 8-64 */
	IMPISPDrawType type;			   /**< draw type */
	IMPISP_MASK_TYPE color_type;		/**< mask type */
	union {
		IMPISPDrawWindAttr wind;   /**< draw window attr */
		IMPISPDrawRangAttr rang;   /**< draw range attr */
		IMPISPDrawLineAttr line;   /**< draw line attr */
		IMPISPDrawCoverAttr cover;	   /**< draw cover attr */
	} cfg;						  /**< draw attr */
} IMPISPDrawBlockAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr)
 *
 * Set draw Attr.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[in]	attr		draw attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention attr must not be NULL, type should be IMP_ISP_DRAW_WIND/RANGE/LINE/COVER, and color_type should be IMPISP_MASK_TYPE_RGB or IMPISP_MASK_TYPE_YUV.
 * @attention PRJ007 does not support IMP_ISP_DRAW_COVER; on PRJ008 and
 * PRJ009/PRJ010, use this type according to the target driver capability.
 * @attention When color_type == IMPISP_MASK_TYPE_RGB and the selected primitive is enabled, the current implementation converts RGB to YUV with a BT.601 formula before sending it.
 * @attention Keep draw coordinates, dimensions, line width, alpha, and block
 * index inside the target image and driver capability.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_SetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr);

/**
 * @fn int32_t IMP_ISP_Tuning_GetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr)
 *
 * Get draw Attr.
 *
 * @param[in]	num			Sensor slot to operate on.
 * @param[out]	attr		draw attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention attr must not be NULL. Fill at least the target pinum before calling; after the driver returns, the current implementation also restores color type and RGB color fields from an SDK internal cache.
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 */
int32_t IMP_ISP_Tuning_GetDrawBlock(IMPVI_NUM num, IMPISPDrawBlockAttr *attr);

/**
 * Tuning bin file function properties.
 */
typedef struct {
	IMPISPTuningOpsMode enable;	 /**< Switch bin function switch; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
    IMPISPBinMode mode;          /**< Switch bin mode selection; must be less than IMPISP_BIN_MODE_BUTT */
	char bname[128];			 /**< Absolute path to the bin file; when enable is IMPISP_TUNING_OPS_MODE_ENABLE, it must contain a valid NUL-terminated string */
} IMPISPBinAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_SwitchBin(IMPVI_NUM num, IMPISPBinAttr *attr)
 *
 * Switch to bin file.
 *
 * @param[in] num	   Sensor slot to operate on.
 * @param[in] attr	   The bin file properties to switch.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * int ret = 0;
 * IMPISPBinAttr attr;
 * char name[] = "/etc/sensor/xxx-PRJ009-xxx.bin";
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
 * @attention Before using it, ensure that IMP_ISP_Open and IMP_ISP_EnableTuning are working properly.
 * @attention attr must not be NULL, and num must be a valid sensor slot. The current implementation accesses ispdev->bin[num] before parameter checks, so do not rely on this API to safely reject an invalid num or unopened ISP state.
 * @attention Callers must keep attr->mode < IMPISP_BIN_MODE_BUTT.
 * @attention Use only IMPISP_TUNING_OPS_MODE_DISABLE or IMPISP_TUNING_OPS_MODE_ENABLE for attr->enable. Enabling checks and records bname, then updates the bin and online LDC bin; disabling clears the active bin for that mode and returns success immediately if that mode is not the current active mode.
 */
int32_t IMP_ISP_Tuning_SwitchBin(IMPVI_NUM num, IMPISPBinAttr *attr);

/**
 * WDR output mode.
 */
typedef enum {
		IMPISP_WDR_OUTPUT_MODE_FUS_12BIT_FRAME,	/**< Mixture mode */
		IMPISP_WDR_OUTPUT_MODE_LONG_FRAME,	/**< Long frame mode */
		IMPISP_WDR_OUTPUT_MODE_SHORT_FRAME,	/**< Short frame mode */
		IMPISP_WDR_OUTPUT_MODE_FUS_16BIT_FRAME,	/**< 16-bit hybrid mode */
		IMPISP_WDR_OUTPUT_MODE_BUTT,		/**< Boundary value; valid parameters must be less than this value */
} IMPISPWdrOutputMode;

/**
 * @fn int32_t IMP_ISP_Tuning_SetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode)
 *
 * Set the WDR image output mode.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] mode	output mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention It is only effective when used in WDR mode.
 * @attention mode must not be NULL, and *mode must be less than IMPISP_WDR_OUTPUT_MODE_BUTT.
 * @attention PRJ008 does not support this API; do not rely on it to configure
 * WDR output mode on PRJ008.
 * @attention On PRJ007 and PRJ009/PRJ010, use this API according to the WDR
 * running mode and driver capability.
 */
int32_t IMP_ISP_Tuning_SetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode);

/**
 * @fn int32_t IMP_ISP_Tuning_GetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode)
 *
 * Get the WDR image output mode.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[out] mode	output mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention It is only effective when used in WDR mode.
 * @attention mode must not be NULL. PRJ008 does not support this API and does
 * not return a valid WDR output mode.
 * @attention On PRJ007 and PRJ009/PRJ010, interpret the returned value according
 * to the WDR running mode and driver capability.
 */
int32_t IMP_ISP_Tuning_GetWdrOutputMode(IMPVI_NUM num, IMPISPWdrOutputMode *mode);

/**
 * frame drop parameter.
 */
typedef struct {
	IMPISPTuningOpsMode enable;	/**< Enable flag; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
		uint8_t lsize;			/**< Maximum frame index in one cycle; range 0~31 for normal frame drop and 0~15 for one-shot frame drop */
		uint32_t fmark;			/**< Bit mask; the low lsize + 1 bits are valid, 1 outputs the frame and 0 drops it */
} IMPISPFrameDrop;

/**
 * frame drop attr.
 */
typedef struct {
	IMPISPFrameDrop fdrop[3];	/**< frame drop parameters for each channel */
} IMPISPFrameDropAttr;

/**
 * @fn int32_t IMP_ISP_SetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * Set frame drop attr.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] attr	Frame drop attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark For every lsize + 1 received frames, frames whose corresponding low lsize + 1 bits in fmark are 0 are dropped.
 * @remark Example:lsize=3,fmark=0x5(Frames 2 and 4 are lost every 4).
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
 * @attention Before using it, ensure that IMP_ISP_Open is working properly.
 * @attention attr must not be NULL. Use
 * IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE for enable, and keep lsize <= 31.
 * @attention This API estimates internal drop FPS from the sensor FPS; the
 * sensor FPS must be valid.
 */
int32_t IMP_ISP_SetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * Get frame drop attr.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[out] attr	Frame drop attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark For every lsize + 1 received frames, frames whose corresponding low lsize + 1 bits in fmark are 0 are dropped.
 * @remark Example:lsize=3,fmark=0x5(Frames 2 and 4 are lost every 4).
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
 * @attention Before using it, ensure that IMP_ISP_Open is working properly.
 * @attention attr must not be NULL. This API returns the three-channel frame-drop attributes directly from the driver.
 * @attention The output reflects only the current driver configuration; it does
 * not report how many frames have already been dropped. Use
 * @ref IMP_ISP_SetFrameDropOnce / @ref IMP_ISP_GetFrameDropOnce for one-shot
 * temporary frame dropping.
 */
int32_t IMP_ISP_GetFrameDrop(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * Scaler mode
 */
typedef enum {
			IMPISP_SCALER_FITTING_CRUVE,	/**< Curve-fitting scaler mode */
			IMPISP_SCALER_FIXED_WEIGHT,	/**< Fixed-weight scaler mode */
			IMPISP_SCALER_BUTT,     /**< Boundary value; valid parameters must be less than this value */
} IMPISPScalerMode;

/**
 * Scaler effect params
 */
typedef struct {
			uint8_t chx;	/**< Channel index, range 0~2 */
			IMPISPScalerMode mode;	/**< Scaler method; must be less than IMPISP_SCALER_BUTT */
			uint8_t level;	/**< Scaler sharpness level, range 0~128 */
} IMPISPScalerLvAttr;

/**
 * @fn IMP_ISP_Tuning_SetScalerLv(IMPVI_NUM num, IMPISPScalerLvAttr *attr)
 *
 * Set Scaler method and level.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr Scaler level attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention attr must not be NULL. Fill chx, mode, and level
 * according to the field ranges above.
 */
int32_t IMP_ISP_Tuning_SetScalerLv(IMPVI_NUM num, IMPISPScalerLvAttr *attr);

/**
 * @fn IMP_ISP_StartNightMode(IMPVI_NUM num)
 *
 * Start night mode.
 *
 * @param[in] num  Sensor slot to operate on.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Use after IMP_ISP_Open and before IMP_ISP_AddSensor; the current implementation requires the target sensor slot to still be in the Open state, and calling it after AddSensor returns a state error.
 * @attention The current implementation accesses ispdev->bin[num] before parameter checks, so callers must ensure num is a valid sensor slot and ISP has been opened.
 * @attention This API switches the current active bin mode to a night bin: day/night linear modes switch to IMPISP_BIN_MODE_NIGHT, day/night WDR modes switch to IMPISP_BIN_MODE_NIGHT_WDR, and other modes return an error.
 */
int32_t IMP_ISP_StartNightMode(IMPVI_NUM num);

/**
 * Selectable source types for ISP output remapping.
 */
typedef enum {
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA0,	/**< Fixed ISP DMA output 0; the API supports querying only, not forcing it through SetInternalChnAttr */
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA1,	/**< Fixed ISP DMA output 1; the API supports querying only, not forcing it through SetInternalChnAttr */
	TX_ISP_INTERNAL_CHANNEL_ISP_DMA2,	/**< Fixed ISP DMA output 2; the API supports querying only, not forcing it through SetInternalChnAttr */
	TX_ISP_INTERNAL_CHANNEL_ISP_IR,		/**< ISP IR output; use it only when the sensor provides IR output */
	TX_ISP_INTERNAL_CHANNEL_VIC_DMA0,	/**< MIPI bypass output 0; fill vc_index with the matching virtual channel */
	TX_ISP_INTERNAL_CHANNEL_VIC_DMA1,	/**< MIPI bypass output 1; fill vc_index with the matching virtual channel */
	TX_ISP_INTERNAL_CHANNEL_VIC_BUTT,	/**< Sentinel value for range checking only; do not use it as a real configuration */
} IMPISPInternalChnType;

/**
 * Source mapping for one ISP output.
 */
typedef struct {
	IMPISPInternalChnType type;	/**< Selected source type for this output */
	uint8_t vc_index;			/**< MIPI virtual-channel index when a bypass source is selected; ignored otherwise */
} IMPISPInternalChn;

/**
 * Source mapping of the three ISP external outputs.
 */
typedef struct {
	IMPISPInternalChn ch[3];	/**< ch[0..2] correspond to the three ISP external outputs */
} IMPISPInternalChnAttr;

/**
 * @fn int32_t IMP_ISP_SetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr)
 *
 * Configure which source is routed to each of the three ISP external outputs.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr	output-mapping attributes
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark Call IMP_ISP_GetInternalChnAttr first, then modify the returned structure as needed and write it back.
 * @remark TX_ISP_INTERNAL_CHANNEL_ISP_DMA0/1/2 are fixed outputs; the API reports them but does not apply manual changes to those selections.
 * @remark The same source cannot be bound to multiple external output channels at the same time.
 * @remark When TX_ISP_INTERNAL_CHANNEL_VIC_DMA0/1 is selected, set the matching vc_index.
 * @remark Check sensor capabilities before selecting TX_ISP_INTERNAL_CHANNEL_ISP_IR.
 *
 * @attention Complete this configuration after ISP/System initialization and before initializing or starting the FrameSource channels that consume these outputs.
 * @attention attr must not be NULL. type must be less than
 * TX_ISP_INTERNAL_CHANNEL_VIC_BUTT; vc_index and source uniqueness must
 * match the driver's multi-output mapping capability. Call Get first, then
 * modify the returned structure.
 */
int32_t IMP_ISP_SetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr)
 *
 * Get the current source mapping of the three ISP external outputs.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[out] attr	output-mapping attributes
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark The returned structure is suitable as a template for a later IMP_ISP_SetInternalChnAttr call.
 *
 * @attention The API requires the ISP device to be opened and initialized already; call it after IMP_System_Init.
 * @attention attr must not be NULL. This API returns the current driver mapping directly and can be used as the template for a later Set call.
 */
int32_t IMP_ISP_GetInternalChnAttr(IMPVI_NUM num, IMPISPInternalChnAttr *attr);

#define MAXSUPCHNMUN 4	/*ISPOSD supports up to four channel*/
#define MAXISPOSDPIC 8	/*ISPOSD supports the maximum number of pictures drawn on each channel. Currently, it only supports 8 pictures at most**/

/**
 * Regional status
 */
typedef enum {
	IMP_ISP_OSD_RGN_FREE,	/**< ISPOSD region is not created or has been released */
	IMP_ISP_OSD_RGN_BUSY,	/**< ISPOSD region has been created */
}IMPIspOsdRngStat;
/**
 *Mode selection
 */
typedef enum {
		ISP_OSD_REG_INV		  = 0, /**< undefined */
			ISP_OSD_REG_PIC		  = 1, /**< ISP draws pictures*/
}IMPISPOSDType;
typedef struct IMPISPOSDNode IMPISPOSDNode;

/**
 * Fill Function Channel Properties
 */
typedef struct {
		IMPISPOSDAttr chnOSDAttr; /**< Fill Function Channel Properties, There are two groups in total (PINUM 0-3 in PIC is one group, 4-7 is one group, distinguished by the group attribute of this parameter) */
		IMPISPOSDBlockAttr pic;  /**< Fill image attribute, each channel can fill up to 8 images */
} IMPISPOSDSingleAttr;

/**
 *ISPOSD attribute set
 */
typedef struct {
	IMPISPOSDType type;	/**< ISPOSD region type */
	union {
		IMPISPOSDSingleAttr stsinglepicAttr;	/**< PIC-type ISPOSD attributes */
	};
}IMPIspOsdAttrAsm;

/**
 * @fn int IMP_ISP_Tuning_SetOsdPoolSize(int size)
 *
 * The size of rmem memory used to create ISPOSD
 *
 * @param[in] size ISPOSD rmem pool size in bytes; must be greater than 0.
 *
 * @retval 0 Success.
 * @retval non-0 failure.
 *
 * @remarks Configure the pool size before initializing or using ISP OSD
 * regions.
 *
 * @attention The pool must be large enough for all ISP OSD image regions used
 * by the application.
 */
int IMP_ISP_Tuning_SetOsdPoolSize(int size);

/**
 * @fn int IMP_ISP_Tuning_CreateOsdRgn(int chn,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Create ISPOSD Region
 *
 * @param[in] chn Sensor ID for creating ISPOSD, range 0-3.
 * @param[in] pIspOsdAttr Reserved ISPOSD attributes pointer.
 *
 * @retval >=0 success, returns the region handle
 * @retval <0 failure
 *
 * @remarks This API allocates an ISP OSD region handle. Set region attributes
 * with @ref IMP_ISP_Tuning_SetOsdRgnAttr before showing the region.
 *
 * @attention pIspOsdAttr is reserved for this creation path and should be
 * NULL. Creation fails if no free region node is available. The lower-level
 * implementation lets chn == 4 pass part of its checks, but the internal
 * array is managed with MAXSUPCHNMUN entries; callers must keep chn inside
 * the valid sensor-index range.
 */
int IMP_ISP_Tuning_CreateOsdRgn(int chn,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_SetOsdRgnAttr(int chn,int handle,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Set the properties of the ISPOSD channel area
 *
 * @param[in] chn Sensor ID for which ISPOSD needs to be configured, range 0-3
 * @param[in] handle ISPOSD region handle
 * @param[in] pIspOsdAttr ISPOSD attribute structure.
 *
 * @retval 0 Success.
 * @retval non-0 failure.
 *
 * @remarks The input image data is copied into SDK-owned rmem, so the caller's
 * source buffer may be released after this API returns.
 * @remarks Changing the configured image size of an existing region is not
 * supported; destroy and recreate the region when the size changes.
 *
 * @attention pIspOsdAttr must be valid and currently only picture-type ISP
 * OSD regions are supported. Call @ref IMP_ISP_Tuning_ShowOsdRgn to apply the
 * configured region to ISP output.
 */
int IMP_ISP_Tuning_SetOsdRgnAttr(int chn,int handle,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_GetOsdRgnAttr(int chn,int handle,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * Get the properties of the ISPOSD channel area
 *
 * @param[in] chn Sensor ID for configuring ISPOSD, range 0-3
 * @param[in] handle ISPOSD region handle
 * @param[out] pIspOsdAttr ISPOSD attribute structure.
 *
 * @retval 0 Success.
 * @retval non-0 failure.
 *
 * @remarks On success, this API copies the stored ISP OSD region attributes to
 * pIspOsdAttr.
 *
 * @attention pIspOsdAttr must be a valid output pointer.
 */
int IMP_ISP_Tuning_GetOsdRgnAttr(int chn,int handle,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_ISP_Tuning_ShowOsdRgn( int chn,int handle, int showFlag)
 *
 * Set the display status of the handle in the ISPOSD channel number
 *
 * @param[in] chn Sensor ID for enable/disable ISPOSD, range 0-3
 * @param[in] handle ISPOSD region handle
 * @param[in] showFlag Flag to enable ISPOSD display; 0 hides the region and
 * non-zero shows it.
 *
 * @retval 0 Success.
 * @retval non-0 failure.
 *
 * @remarks This API updates the show state and applies current region
 * attributes to ISP output.
 * @remarks When same-class picture regions overlap, the SDK may temporarily
 * disable later regions to avoid invalid overlay output.
 *
 * @attention Create and configure the region before showing it.
 */
int IMP_ISP_Tuning_ShowOsdRgn(int chn,int handle, int showFlag);

/**
 * @fn int IMP_ISP_Tuning_DestroyOsdRgn(int chn,int handle)
 *
 * Destroy the corresponding handle node in the channel
 *
 * @param[in] chn Sensor ID for destroying the ISPOSD region, range 0-3
 * @param[in] handle ISPOSD region handle
 *
 * @retval 0 Success.
 * @retval non-0 failure.
 *
 * @remarks If the region is still visible, this API hides it first, then
 * releases the SDK-owned image buffer and returns the region node to the free
 * list.
 *
 * @attention Do not use the region handle again after successful destruction.
 * */
int IMP_ISP_Tuning_DestroyOsdRgn(int chn,int handle);

/**
 * CSCCR working mode.
 */
typedef enum {
	IMPISP_TUNING_CSCCR_DEFAULT_MODE,	 /**< Default mode */
	IMPISP_TUNING_CSCCR_STRETCH_MODE,	 /**< STRETCH mode */
	IMPISP_TUNING_CSCCR_COMPRESS_MODE,	 /**< COMPRESS mode */
	IMPISP_TUNING_CSCCR_CUSTOMER_MODE,	 /**< Custom mode */
} IMPISPCsccrMode;

/**
 * CSCCR custom luma/chroma mapping thresholds.
 */
typedef struct{
	uint8_t input_y_min;	/**< Input Y minimum */
	uint8_t input_y_max;	/**< Input Y maximum */
	uint8_t output_y_min;	/**< Output Y minimum */
	uint8_t output_y_max;	/**< Output Y maximum */
	uint8_t input_uv_min;	/**< Input UV minimum */
	uint8_t input_uv_max;	/**< Input UV maximum */
	uint8_t output_uv_min;	/**< Output UV minimum */
	uint8_t output_uv_max;	/**< Output UV maximum */
}IMPISPCsccrValue;

/**
 * CSCCR mode and custom parameters.
 */
typedef struct {
	IMPISPCsccrMode mode;			/**< CSCCR working mode; no public *_BUTT is defined, so callers should use only the four values listed above */
	IMPISPCsccrValue parameters;	/**< Mapping parameters used in custom mode; every field is a Y/UV code value and is limited by uint8_t to 0-255 */
}IMPISPCsccrModeAttr;

/**
 * @fn int32_t IMP_ISP_SetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);
 *
 * Set the working mode of CSCR (note: parameters only need to be configured in custom mode, other modes do not need to set parameters).
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr	csccr attr
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this only after IMP_ISP_EnableTuning; the target sensor's tuning state must be RUN.
 * @attention attr must not be NULL. mode must be one of the public enum
 * values, and custom threshold ordering must match driver capability.
 * @attention Set overwrites the full CSCCR configuration. If only selected fields need to change, call Get first, modify the returned object, then Set.
 */
int32_t IMP_ISP_SetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[out] attr	csccr attr
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this only after IMP_ISP_EnableTuning; the target sensor's tuning state must be RUN.
 * @attention attr must not be NULL. On success, the complete CSCCR configuration returned by the driver is written into it.
 */
int32_t IMP_ISP_GetCsccrMode(IMPVI_NUM num, IMPISPCsccrModeAttr *attr);

/**
 * AWB color temperature tendency adjustment.
 */
typedef struct {
	uint16_t thres_lm;	/**< Medium/low CT threshold for AWB tendency adjustment, in K; above it is medium CT and below it is low CT */
	uint16_t thres_hm;	/**< Medium/high CT threshold for AWB tendency adjustment, in K; above it is high CT and below it is medium CT */
	IMPISPAWBGain gain_h; /**< AWB gain offset for the high-CT segment */
	IMPISPAWBGain gain_m; /**< AWB gain offset for the medium-CT segment */
	IMPISPAWBGain gain_l; /**< AWB gain offset for the low-CT segment */
} IMPISPAwbCtTrendOffset;

/**
 * @fn int32_t IMP_ISP_Tuning_SetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset)
 *
 * Set AWB color temperature tendency adjustment.
 *
 * @param[in] num Indicates the label of the sensor
 * @param[in] offset offset parameter
 *
 * @retval 0 Success
 * @retval non-0 fails, returns an error code
 *
 * @attention Call this only after IMP_ISP_EnableTuning; the target sensor's tuning state must be RUN.
 * @attention offset must not be NULL. Threshold ordering and gain ranges
 * must match driver capability.
 * @attention Set overwrites the complete AWB CT tendency configuration. If only selected fields need to change, call Get first, modify the returned object, then Set.
 */
int32_t IMP_ISP_Tuning_SetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset);

/**
 * @fn int32_t IMP_ISP_Tuning_GetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset)
 *
 * Get AWB color temperature tendency adjustment.
 *
 * @param[in] num Indicates the label of the sensor
 * @param[out] offset offset parameter
 *
 * @retval 0 Success
 * @retval non-0 fails, returns an error code
 *
 * @attention Call this only after IMP_ISP_EnableTuning; the target sensor's tuning state must be RUN.
 * @attention offset must not be NULL. On success, the complete AWB CT tendency configuration returned by the driver is written into it.
 */
int32_t IMP_ISP_Tuning_GetAwbCtTrendOffset(IMPVI_NUM num, IMPISPAwbCtTrendOffset *offset);

/**
 * LDC param
 */
typedef struct {
	uint32_t width;	/**< LDC processing width */
	uint32_t height;	/**< LDC processing height */
	uint32_t y_str;	/**< Y-plane row stride */
	uint32_t uv_str;	/**< UV-plane row stride */
	uint32_t k1_x;	/**< X-direction k1 correction coefficient */
	uint32_t k2_x;	/**< X-direction k2 correction coefficient */
	uint32_t k1_y;	/**< Y-direction k1 correction coefficient */
	uint32_t k2_y;	/**< Y-direction k2 correction coefficient */
	uint32_t r2_rep;	/**< R2_REP parameter */
	uint32_t len_cofe;	/**< Length coefficient parameter */
	int16_t y_shift_lut[256];	/**< Y-plane shift LUT */
	int16_t uv_shift_lut[256];	/**< UV-plane shift LUT */
	uint32_t reserve[32];	/**< Reserved fields */
} IMPISPLDCParams;

/**
 * LDC priority
 */
typedef enum {
	IMPISP_LDC_PRIOY_FIRST,		/**< high priority */
	IMPISP_LDC_PRIOY_SECOND,	/**< moderate priority */
	IMPISP_LDC_PRIOY_THIRD,		/**< low priority */
	IMPISP_LDC_PRIOY_BUTT,		/**< Boundary value; valid parameters must be less than this value*/
} IMPISPLDCPriorityType;

/**
 * LDC init channel attr
 */
typedef struct {
	IMPISPOpsMode mode;				/**< function switch */
	IMPISPOpsMode enable;			/**< enable switch */
	IMPISPLDCPriorityType prioy;	/**< priority */
	IMPISPLDCParams params;			/**< params */
} IMPISPLDCInitChAttr;

/**
 * LDC init attr
 */
typedef struct {
	IMPISPLDCInitChAttr cattr[3];	/**< LDC initialization channel-attribute array */
} IMPISPLDCInitAttr;

/**
 * @fn int32_t IMP_ISP_LDC_INIT(IMPVI_NUM num, IMPISPLDCInitAttr *attr)
 *
 * LDC module init
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr Attribute structure for this API.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention This API is deprecated and must not be used in new code. The LDC
 * initialization parameters in attr are not a valid configuration entry.
 * @attention Use later LDC attribute APIs instead and confirm support in the
 * target SDK.
 */
int32_t IMP_ISP_LDC_INIT(IMPVI_NUM num, IMPISPLDCInitAttr *attr); //The interface has been deprecated. Do not use it.

/**
 * LDC channel attr
 */
typedef struct {
	IMPISPOpsMode enable;	/**< Enable switch */
	IMPISPLDCPriorityType prioy;	/**< Priority */
	IMPISPLDCParams params;	/**< LDC parameters */
} IMPISPLDCChannelAttr;

/**
 * LDC attr
 */
typedef struct {
	IMPISPLDCChannelAttr cattr[3];	/**< LDC channel-attribute array */
} IMPISPLDCAttr;

/**
 * @fn int32_t IMP_ISP_LDC_GetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr)
 *
 * Get LDC attr.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr Attribute structure for this API.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * IMPISPLDCAttr attr;
 * int32_t ret = 0;
 *
 * ret = IMP_ISP_LDC_GetAttr(IMPVI_MAIN, &attr);
 * @endcode
 *
 * @attention Called after IMP_ISP_Open.
 * @attention The interface has been deprecated. Do not use it.
 */
int32_t IMP_ISP_LDC_GetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr);

/**
 * @fn int32_t IMP_ISP_LDC_SetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr)
 *
 * Set LDC attr.
 *
 * @param[in] num  Sensor slot to operate on.
 * @param[in] attr Attribute structure for this API.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Called after IMP_ISP_Open.
 * @attention The interface has been deprecated. Do not use it.
 */
int32_t IMP_ISP_LDC_SetAttr(IMPVI_NUM num, IMPISPLDCAttr *attr);

/**
 * PM running mode.
 */
typedef enum {
	TISP_NORMAL_MODE = 0,	/**< Normal continuous streaming mode */
	TISP_AOV_MODE,		/**< Low-power / one-shot style AOV mode */
} IMPISPPMAttr;

/**
 * @fn int32_t IMP_ISP_PM_SetMode(IMPVI_NUM num, IMPISPPMAttr *attr);
 *
 * Set the PM mode.
 *
 * @param[in] num Sensor slot whose PM mode is controlled; for dual-sensor global mode, use slot 0
 * @param[in] attr Requested PM mode (TISP_NORMAL_MODE or TISP_AOV_MODE)
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark On non-PRJ007 V-series platforms, switching to TISP_AOV_MODE internally enables the ISP one-shot/AOV path and may trigger a one-shot tick; switching back to TISP_NORMAL_MODE restores the normal driver path.
 *
 * @attention Configure this once for single-camera systems. In dual-camera systems the PM mode is global, so configure it only through sensor slot 0 after the streaming path is ready.
 * @attention attr must not be NULL and must be TISP_NORMAL_MODE or TISP_AOV_MODE; num must be a valid sensor slot.
 * @attention PRJ007 V-series requires the target sensor to be running. Non-PRJ007 V-series requires ISP to be opened and queries the current driver mode through IMP_ISP_GET_DriverMode.
 * @attention On non-PRJ007 V-series platforms, callbacks registered by IMP_ISP_PM_SetOneByOneCallback are invoked synchronously in the calling thread before the one-shot enable/tick/disable flow continues.
 */
int32_t IMP_ISP_PM_SetMode(IMPVI_NUM num, IMPISPPMAttr *attr);

/**
 * @fn int32_t IMP_ISP_PM_GetMode(IMPVI_NUM num, IMPISPPMAttr *attr);
 *
 * Get the PM mode.
 *
 * @param[in] num Sensor slot whose PM mode is queried; for the shared dual-camera mode, use slot 0
 * @param[out] attr Returned PM mode
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark On PRJ007 V-series the mode is read from the sensor PM control path; on other supported platforms it is inferred from the current ISP driver mode.
 *
 * @attention In dual-camera systems, query slot 0 because the PM state is shared across the pair.
 * @attention attr must not be NULL. PRJ007 V-series requires the target sensor to be running; non-PRJ007 V-series requires ISP to be opened.
 */
int32_t IMP_ISP_PM_GetMode(IMPVI_NUM num, IMPISPPMAttr *attr);

/**
 * @fn int32_t IMP_ISP_PM_WaitAllDone(IMPISPOpsMode *mode);
 *
 * Waiting for the signal indicating that "all done" has been reached.
 *
 * @param[in] mode Compatibility placeholder. The API does not dereference this pointer; it is reserved for API compatibility.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark This API waits for the PM/all-done handshake on the primary running sensor path before returning.
 *
 * @attention Call this only after the primary sensor stream is already running; in dual-camera setups the wait is still issued through the primary path.
 * @attention Call this only after IMP_ISP_Open has returned successfully; mode is reserved.
 * @attention This API has no user-configurable timeout; blocking duration and return codes are determined by the underlying TISP_VIDIOC_SET_PM_ALL_DONE ioctl.
 */
int32_t IMP_ISP_PM_WaitAllDone(IMPISPOpsMode *mode);

/**
 * @fn int32_t IMP_ISP_HB_GetAttr(IMPVI_NUM num, uint16_t *time);
 *
 * Get the hb size between primary and secondary shots in the case of double shots
 *
 * @param[in] num Sensor slot whose dual-camera HB spacing is queried
 * @param[out] time Returned HB spacing value
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark This helper reads the current double-camera HB spacing from the ISP tuning path.
 *
 * @attention Use this only after ISP tuning has been enabled and the relevant dual-camera pipeline is active.
 */
int32_t IMP_ISP_HB_GetAttr(IMPVI_NUM num, uint16_t *time);

/**
 * @fn int32_t IMP_ISP_HB_SetAttr(IMPVI_NUM num, uint16_t *time);
 *
 * Set the hb size between primary and secondary shots in the case of double shots
 *
 * @param[in] num   Sensor slot to operate on.
 * @param[in] time Double-HB time parameter pointer.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * @endcode
 *
 * @attention time must not be NULL. Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention HB units, valid range, and platform support are defined by the
 * target SDK driver/debug path; fill the value according to target platform
 * capability.
 */
int32_t IMP_ISP_HB_SetAttr(IMPVI_NUM num, uint16_t *time);

/**
 * Face Attribution
 */
typedef struct {
	IMPISPTuningOpsMode enable; /**< Face enable switch; use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE */
	unsigned int left;   /**< Face ROI left coordinate, in pixels */
	unsigned int top;    /**< Face ROI top coordinate, in pixels */
	unsigned int right;  /**< Face ROI right coordinate, in pixels; should be greater than left */
	unsigned int bottom; /**< Face ROI bottom coordinate, in pixels; should be greater than top */
	unsigned int target; /**< Face ROI target luma; the AE note recommends 10-200 */
} IMPISPFaceAttr;

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *gaeattr)
 *
 * Get face ae Attr.
 *
 * @param[in]   num         Sensor slot to operate on.
 * @param[out]  gaeattr     Face Ae attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * IMPISPFaceAttr attr;
 * int ret=0;
 * attract.enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 * ret = IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM ,saeattr);
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention gaeattr must not be NULL. On success, the complete Face AE configuration returned by the driver is written into it.
 */
int32_t IMP_ISP_Tuning_GetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *gaeattr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *saeattr)
 *
 * Set face ae
 *
 * @param[in]   num         Sensor slot to operate on.
 * @param[in]   saeattr     Face AE attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * ret = IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM ,saeattr);
 * @endcode
 *
 * @remark The Face AE function needs to be called every frame when the application updates the ROI continuously.
 * @remark saeattr->target recommended range is 10-200.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention saeattr must not be NULL. enable, ROI bounds, and target
 * must follow the field comments and driver capability.
 * @attention If the ROI does not change, whether one Set remains effective is determined by the driver algorithm.
 */
 int32_t IMP_ISP_Tuning_SetFaceAe(IMPVI_NUM num, IMPISPFaceAttr *saeattr);

/**
* FaceAE Weight
*/
typedef struct {
        uint32_t global_weight;	/**< Global-area AE weight */
        uint32_t roi_weight;	/**< Face ROI AE weight */
        uint32_t smooth;	/**< Smoothing factor, range 1~15 */
} IMPISPFaceAeWeiget;

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget)
 *
 * Set face-related AE weights.
 *
 * @param[in] num Indicates the label of the sensor
 * @param[in] weiget weight.
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @code
 * int ret = 0;
 * IMPISPFaceAeWeiget attr;
 * ret = IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_NUM, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetFaceAeWeiget error ! \n");
 *		return -1;
 *}
 * @endcode
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @remark This does not need to be called every frame; one successful call remains effective.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention weiget must not be NULL. Weight values must follow the field
 * comments and driver capability.
 */
int32_t IMP_ISP_Tuning_SetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget);

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget)
 *
 * Get face correlation AE weights.
 *
 * @param[in] num Indicates the label of the sensor
 * @param[in] weiget weight.
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @code
 * int ret = 0;
 * IMPISPFaceAeWeiget attr;
 * ret = IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_NUM, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAeWeiget error ! \n");
 *		return -1;
 *}
 * @endcode
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention weiget must not be NULL. On success, the complete Face AE weight configuration returned by the driver is written into it.
 */
int32_t IMP_ISP_Tuning_GetFaceAeWeiget(IMPVI_NUM num, IMPISPFaceAeWeiget *weiget);

/**
* FaceAe related luma values.
*/
typedef struct {
        uint32_t global;	/**< Global-area luminance value */
        uint32_t roi;	/**< Face ROI luminance value */
} IMPISPFaceAeLuma;

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_NUM num, IMPISPFaceAeLuma *luma)
 *
 * Get face correlation luma.
 *
 * @param[in] num Indicates the label of the sensor
 * @param[in] luma     luma.
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @code
 * int ret = 0;
 * IMPISPFaceAeLuma attr;
 * ret = IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_NUM, &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAeLuma error ! \n");
 *		return -1;
 *}
 * @endcode
 *
 * @retval 0 successful
 * @retval Non-0 failure, error code returned
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention luma must not be NULL. This API only reads Face AE luma statistics and has no matching Set API.
 */
int32_t IMP_ISP_Tuning_GetFaceAeLuma(IMPVI_NUM num, IMPISPFaceAeLuma *luma);

/**
 * @fn int32_t IMP_ISP_Tuning_GetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *gawbattr)
 *
 * Get face awb Attr.
 *
 * @param[in]   num         Sensor slot to operate on.
 * @param[in]  gawbattr    Face Awb attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention gawbattr must not be NULL. On success, the complete Face AWB configuration returned by the driver is written into it.
 */
int32_t IMP_ISP_Tuning_GetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *gawbattr);

/**
 * @fn int32_t IMP_ISP_Tuning_SetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *sawbattr)
 *
 * Set face awb Attr.
 *
 * @param[in]   num         Sensor slot to operate on.
 * @param[in]   sawbattr    Face AWB attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before using it, ensure that IMP_ISP_EnableTuning is working properly.
 * @attention sawbattr must not be NULL. enable, ROI bounds, and target
 * must follow the field comments and driver capability.
 */
int32_t IMP_ISP_Tuning_SetFaceAwb(IMPVI_NUM num, IMPISPFaceAttr *sawbattr);

/**
 * TMO face-area brightening parameters.
 */
typedef struct{
uint8_t tmo_roinum;          /**< Number of brightening regions, range [0,6] */
uint16_t tmo_xcent[6];       /**< Region center X coordinate */
uint16_t tmo_ycent[6];       /**< Region center Y coordinate */
uint16_t tmo_distep[6];      /**< Region radius */
uint16_t tmo_uplumthr[6];    /**< Brightening threshold */
uint8_t tmo_upk[6];          /**< Brightening slope */
} IMPISPTmoFaceae;

/**
 * @fn int32_t IMP_ISP_Tuning_SetTmoFaceae(IMPVI_NUM num, IMPISPTmoFaceae *attr);
 *
 * Set multiple prismatic areas for brightening
 *
 * @param[in] num corresponds to the label of the sensor
 * @param[in] attr TMO face-area brightening parameters.
 *
 * @code
 *      IMPISPTmoFaceae attr;
 *      attr.tmo_roinum=6;
 *      for(int i= 0; i<6; i++)
 * {
 *
 *          attr.tmo_xcent[i]=i*100;
 *          attr.tmo_ycent[i]=i*100;
 *          attr.tmo_distep[i]=100;
 *          attr.tmo_uplumthr[i]=1023;
 *          attr.tmo_upk[i]=127;
 *}
 * ret = IMP_ISP_Tuning_SetTmoFaceae(IMPVI_MAIN,  &attr);
 * if(ret){
 *		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetTmoFaceae error ! \n");
 *		return -1;
 *}
 * @endcode
 *
 * @retval 0 Success
 * @retval non-0 fails, returns an error code
 *
 * @attention Before using it, ensure that 'IMP_ISP_EnableTuning' is working properly.
 * @attention attr must not be NULL; valid tmo_roinum range is [0, 6], and only the first tmo_roinum elements of each array should be filled.
 */
int32_t IMP_ISP_Tuning_SetTmoFaceae(IMPVI_NUM num, IMPISPTmoFaceae *attr);

/**
 * GPIO switching of target state
 */
typedef enum {
	IMP_ISP_GPIO_VALUE_OUT0 = 4,	/**< GPIO output-0 state; no public *_BUTT is defined */
	IMP_ISP_GPIO_VALUE_OUT1 = 5	/**< GPIO output-1 state; no public *_BUTT is defined */
} IMPISPGPIOState;

/**
 * GPIO Switching Attributes
 */
typedef struct {
	int gpio;	/**< GPIO number; it must be a valid platform GPIO number */
	IMPISPGPIOState state;	/**< Target GPIO state; use only IMP_ISP_GPIO_VALUE_OUT0/OUT1 */
} IMPISPGPIOSwitchAttr;

/**
 * @fn int32_t IMP_ISP_GPIOSwitchConfig(IMPVI_NUM num, IMPISPGPIOSwitchAttr *attr)
 *
 * GPIO state change
 *
 * @param[in]   num     Sensor slot to operate on.
 * @param[in]   attr    GPIO attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @remark The IMP_ISP_GPIOSwitchConfig interface can be called multiple times,
 * @remark with each configuration stored temporarily without immediate effect.
 * @remark When the IMP_ISP_GPIOSwitchTrigger interface is called, all pending configurations
 * @remark take effect uniformly at the next frame end, after which the stored data is cleared.
 * @remark For example: If GPIO0 and GPIO1 need to be configured simultaneously,
 * @remark call IMP_ISP_GPIOSwitchConfig twice (once for GPIO0 and once for GPIO1),
 * @remark followed by a single call to IMP_ISP_GPIOSwitchTrigger to apply the changes.
 * @remark Each configuration-trigger cycle (a pair of Config + Trigger) modifies the GPIO state only once.
 * @remark Additionally, regarding GPIO quantity limitations: Each VIC supports a maximum of 2 GPIOs,
 * @remark where IMPVI_MAIN and IMPVI_THR are mounted on VIC0, while IMPVI_SEC and IMPVI_FOUR are
 * @remark also mounted on VIC1 (note: consistency with VIC numbering may require verification).
 *
 * @attention Before using this API, IMP_ISP_EnableSensor must have returned successfully. The current implementation checks that Sensor0 is in RUN state.
 * @attention attr must not be NULL, and attr->state must use a public enum value.
 * @attention Settings do not take effect immediately; call IMP_ISP_GPIOSwitchTrigger to apply them.
 */
int32_t IMP_ISP_GPIOSwitchConfig(IMPVI_NUM num, IMPISPGPIOSwitchAttr *attr);

/**
 * @fn int32_t IMP_ISP_GPIOSwitchTrigger(IMPVI_NUM num)
 *
 * Trigger the state change of GPIO.
 *
 * @param[in]   num     Sensor slot to operate on.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Before using this API, IMP_ISP_EnableSensor must have returned successfully. The current implementation checks that Sensor0 is in RUN state.
 * @attention Calling this API independently has no effect; use it together with IMP_ISP_GPIOSwitchConfig.
 */
int32_t IMP_ISP_GPIOSwitchTrigger(IMPVI_NUM num);

/**
 * Multi-camera effect synchronization description structure.
 * @attention Global mode is temporarily unsupported.
 */
typedef struct {
	bool	sync_effect_enable;	/**< Effect synchronization enable; when disabled, each camera is adjusted independently, and when enabled, effects are linked by this structure */
	bool	master_mode;	/**< Master-slave synchronization enable; when enabled, follower cameras reference the master; global mode is documented as unsupported currently */
	IMPVI_NUM master_vinum;	/**< Master camera ID in master-slave mode; should be less than IMPVI_BUTT; invalid in global mode */
	IMPVI_NUM sensors_map[IMPVI_BUTT][IMPVI_BUTT];	/**< Relative camera-position map, filled from the top-left; valid sensor IDs should be less than IMPVI_BUTT, and invalid positions use 0xff */
} IMPISPSensorSyncEffect;

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorAeEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * Set AE effect properties for multi-camera jointing.
 *
 * @param[in] sync_effect	The pointer of IMPISPSensorSyncEffect.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 * Set the effect configuration after stitching camera images. Select master-slave mode,
 * The second camera is the master, and the first and third cameras are followers.
 * Stitch horizontally: the first camera is on the far left, the third camera is in the middle,
 * and the second camera is on the far right.
 * attr.sync_effect_enable = true;	// Enable the stitched effect adjustment function.
 * attr.master_mode = true;		// Select master-slave mode.
 * attr.master_vinum = IMPVI_SEC;	// Select the second camera as master.
 * attr.sensors_map = {
 *						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorAeEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMultiSensorAeEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This API is platform/version dependent. Confirm that the target
 * SDK supports multi-sensor AE effect synchronization before using it.
 * @attention sync_effect should be a valid pointer. In master-slave mode,
 * master_vinum and valid sensor IDs in sensors_map should be less than
 * IMPVI_BUTT; invalid positions use 0xff.
 */
int32_t IMP_ISP_Tuning_SetMultiSensorAeEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorAeEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * Get AE effect properties for multi-camera jointing.
 *
 * @param[in] vinum		Sensor ID in the FrameSource stitching case.
 * @param[in] sync_effect	The pointer to the camera AE effect properties in the FrameSource stitching case.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This API is platform/version dependent. Confirm that the target
 * SDK supports multi-sensor AE effect synchronization before using it.
 * @attention vinum should be less than IMPVI_BUTT, and sync_effect
 * must be a valid output pointer.
 */
int32_t IMP_ISP_Tuning_GetMultiSensorAeEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorAWBEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * Set AWB effect properties for multi-camera jointing.
 *
 * @param[in] sync_effect	The pointer of IMPISPSensorSyncEffect.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 *
 * attr.sync_effect_enable = true;	// Enable the stitched effect adjustment function.
 * attr.master_mode = true;		// Select master-slave mode.
 * attr.master_vinum = IMPVI_SEC;	// Select the second camera as master.
 * attr.sensors_map = {
 *						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorAWBEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMultiSensorAWBEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This API is platform/version dependent. Confirm that the target
 * SDK supports multi-sensor AWB effect synchronization before using it.
 * @attention sync_effect should be a valid pointer. In master-slave mode,
 * master_vinum and valid sensor IDs in sensors_map should be less than
 * IMPVI_BUTT; invalid positions use 0xff.
 */
int32_t IMP_ISP_Tuning_SetMultiSensorAWBEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorAWBEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * Get AWB effect properties for multi-camera jointing.
 *
 * @param[in] vinum		Sensor ID in the FrameSource stitching case.
 * @param[in] sync_effect	The pointer to the camera AWB effect properties in the FrameSource stitching case.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This API is platform/version dependent. Confirm that the target
 * SDK supports multi-sensor AWB effect synchronization before using it.
 * @attention vinum should be less than IMPVI_BUTT, and sync_effect
 * must be a valid output pointer.
 */
int32_t IMP_ISP_Tuning_GetMultiSensorAWBEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_SetMultiSensorEffect(IMPISPSensorSyncEffect *sync_effect)
 *
 * Set ISP all effects properties for multi-camera jointing.
 *
 * @param[in] sync_effect	The pointer of IMPISPSensorSyncEffect.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @code
 * int ret = 0;
 * IMPISPSensorSyncEffect attr;
 *
 * attr.sync_effect_enable = true;	// Enable the stitched effect adjustment function.
 * attr.master_mode = true;		// Select master-slave mode.
 * attr.master_vinum = IMPVI_SEC;	// Select the second camera as master.
 * attr.sensors_map = {
 *						{IMPVI_MAIN, IMPVI_THR, IMPVI_SEC, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *						{0xff,	0xff, 0xff, 0xff},
 *					};
 *
 * ret = IMP_ISP_Tuning_SetMultiSensorEffect(&attr);
 * if(ret){
 *	IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetMultiSensorEffect error !\n");
 *	return -1;
 * }
 * @endcode
 *
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This function is not yet supported.
 */
int32_t IMP_ISP_Tuning_SetMultiSensorEffect(IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_Tuning_GetMultiSensorEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect)
 *
 * Get ISP all effects properties for multi-camera jointing.
 *
 * @param[in] vinum		Sensor ID in the FrameSource stitching case.
 * @param[in] sync_effect	The pointer to all camera ISP effect properties in the FrameSource stitching case.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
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
 * @attention Before using this function, IMP_ISP_EnableTuning must have been called.
 * @attention The camera image stitching layout must already be determined.
 * @attention This function is not yet supported.
 */
int32_t IMP_ISP_Tuning_GetMultiSensorEffect(IMPVI_NUM vinum, IMPISPSensorSyncEffect *sync_effect);

/**
 * @fn int32_t IMP_ISP_OneShotEnable(void)
 *
 * ISP OneShot single-frame mode activation.
 * If before calling this function, sensors are normally outputting images and ISP is normally processing images,
 * after calling this function, all sensors will stop outputting images, and ISP will stop processing image.
 *
 * This function is blocking; its successful return indicates that all sensors and ISP have stopped.
 *
 * OneShot single-frame mode specifically refers to the single-frame streaming mode for all sensors.
 * An sensor will output one frame of data then shut down output, while ISP will process all frames from all sensors
 * before stopping output.
 *
 * This feature primarily requires coordinated use of three APIs:
 * IMP_ISP_OneShotEnable(); Enter OneShot mode.
 * IMP_ISP_OneShotTick();	Trigger every sensor to output one frame and ISP processes all frames.
 * IMP_ISP_OneShotDisable(); Exit OneShot mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * For example: single sensor case.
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
 *		ret = IMP_Encoder_PollingStream(chn, 100); // Waiting for encoding completion
 * 		if (ret < 0) {
 *    		printf("Polling stream timeout\n");
 *			continue;
 * 		}
 *
 * 		ret = IMP_Encoder_GetStream(chn, &stream, 0); //Get a stream with blocking mode.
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
 * @attention The function must be called after IMP_ISP_Open().
 * @attention If using multiple cameras, this function must be called after IMP_ISP_SetCameraInputMode().
 * @attention This API has no user-configurable timeout; blocking duration and return codes are determined by the underlying TISP_VIDIOC_ONESHOT_CONTROL ioctl.
 */
int32_t IMP_ISP_OneShotEnable(void);

/**
 * @fn int32_t IMP_ISP_OneShotDisable(void)
 *
 * ISP exit OneShot mode.
 * This function is blocking - its successful return indicates that
 * all sensors and ISP have resumed normal continuous streaming mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention The function must be called after IMP_ISP_Open() and IMP_ISP_OneShotEnable().
 * @attention This API has no user-configurable timeout; blocking duration and return codes are determined by the underlying TISP_VIDIOC_ONESHOT_CONTROL ioctl.
 */
int32_t IMP_ISP_OneShotDisable(void);

/**
 * @fn int32_t IMP_ISP_OneShotTick(void)
 *
 * Trigger every sensor to output one frame and ISP processes all frames.
 *
 * This function is blocking - its successful return indicates that
 * ISP have processed all frames and output them.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention The function must be called after IMP_ISP_OneShotEnable().
 * @attention This API has no user-configurable timeout; blocking duration and return codes are determined by the underlying TISP_VIDIOC_ONESHOT_CONTROL ioctl.
 */
int32_t IMP_ISP_OneShotTick(void);

/**
 * @fn int32_t IMP_ISP_OneShotDropCnt(int32_t cnt)
 *
 * @param[in] cnt Number of frames to drop
 * Drop Cnt frames when IMP_ISP_OneShotDisable or IMP_ISP_PM_SetMode TISP_NORMAL_MODE is called.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 * @attention This function must be called before IMP_ISP_OneShotDisable or IMP_ISP_PM_SetMode TISP_NORMAL_MODE.
 * @attention cnt must be greater than 0. The current implementation only checks for a positive value; the maximum is determined by the driver.
 */
int32_t IMP_ISP_OneShotDropCnt(int32_t cnt);

/**
 * The running mode of ISP's driver.
 */
typedef enum {
	IMPISP_DRIVER_NORMAL_MODE = 0,	/**< Normal continuous streaming mode */
	IMPISP_DRIVER_ONESHOT_MODE,	/**< OneShot single-frame mode */
	IMPISP_DRIVER_MODE_BUTT,   /**< Boundary value; valid parameters must be less than this value */
} IMPISPDriverMode;

/**
 * @fn int32_t IMP_ISP_GET_DriverMode(IMPISPDriverMode *mode)
 *
 * Get the running mode of isp's driver.
 *
 * @param[out] mode Returned ISP driver running mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention The function must be called after IMP_ISP_Open().
 * @attention mode must not be NULL. On success it returns IMPISP_DRIVER_NORMAL_MODE or IMPISP_DRIVER_ONESHOT_MODE.
 */
int32_t IMP_ISP_GET_DriverMode(IMPISPDriverMode *mode);

/**
 * Client AE library init Attribution
 */
typedef struct {
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  /**< AE integration time unit */
	uint32_t AeIntegrationTime;                         /**< AE integration time value */
	uint32_t AeAGain;				    /**< AE sensor analog gain value, uint:gain factor x 1024 */
	uint32_t AeDGain;				    /**< AE sensor digital gain value,unit:gain factor x 1024 */
	uint32_t AeIspDGain;				    /**< AE ISP digital gain value,unit:gain factor x 1024 */

	uint32_t AeMinIntegrationTime;                      /**< AE min integration time */
	uint32_t AeMinAGain;				    /**< AE min sensor analog gain */
	uint32_t AeMinDgain;				    /**< AE min sensor digital gain */
	uint32_t AeMinIspDGain;				    /**< AE min isp digital gain */
	uint32_t AeMaxIntegrationTime;			    /**< AE max integration time */
	uint32_t AeMaxAGain;				    /**< AE max sensor analog gain */
	uint32_t AeMaxDgain;				    /**< AE max sensor digital gain */
	uint32_t AeMaxIspDGain;				    /**< AE max isp digital gain */

	/* AE Manual mode attr for short frame on WDR mode*/
	uint32_t AeShortIntegrationTime;                    /**< AE integration time value */
	uint32_t AeShortAGain;				    /**< AE sensor analog gain value,unit:gain factor x 1024 */
	uint32_t AeShortDGain;				    /**< AE sensor digital gain value,unit:gain factor x 1024 */
	uint32_t AeShortIspDGain;			    /**< AE ISP digital gain value,unit:gain factor x 1024 */

	uint32_t AeShortMinIntegrationTime;                 /**< AE min integration time */
	uint32_t AeShortMinAGain;			    /**< AE min sensor analog gain */
	uint32_t AeShortMinDgain;			    /**< AE min sensor digital gain */
	uint32_t AeShortMinIspDGain;			    /**< AE min isp digital gain */
	uint32_t AeShortMaxIntegrationTime;		    /**< AE max integration time */
	uint32_t AeShortMaxAGain;			    /**< AE max sensor analog gain */
	uint32_t AeShortMaxDgain;			    /**< AE max sensor digital gain */
	uint32_t AeShortMaxIspDGain;			    /**< AE max isp digital gain */
	uint32_t fps;                                       /**< sensor fps 16/16 */
	IMPISPAEStatisAttr AeStatis;                        /**< Ae statis attrbution */
} IMPISPAeInitAttr;

/**
 * Client AE library AE information
 */
typedef struct {
	IMPISPAEStatisInfo ae_info;							/**< AEstatis information */
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  /**< AEintegration time unit */
	uint32_t AeIntegrationTime;                         /**< AEintegration time value */
	uint32_t AeAGain;                                   /**< AE Sensor Again, unit:gain factor x 1024 */
	uint32_t AeDGain;                                   /**< AE Sensor Dgain, unit:gain factor x 1024 */
	uint32_t AeIspDGain;                                /**< AE ISP Dgain, unit:gain factor x 1024*/
	uint32_t AeShortIntegrationTime;                    /**< AE short integration time value */
	uint32_t AeShortAGain;                              /**< Ae Sensor Again, unit:gain factor x 1024 */
	uint32_t AeShortDGain;                              /**< AE Sensor Dgain, unit:gain factor x 1024 */
	uint32_t AeShortIspDGain;                           /**< AE ISP Dgain, unit:gain factor x 1024*/

	uint32_t Wdr_mode;									/**< WDR mode or not*/
	IMPISPSENSORAttr sensor_attr;						/**<  sensor attributes*/
} IMPISPAeInfo;

/**
 * third-party client AE library AE attributes
 */
typedef struct {
	uint32_t change;                                    /**< change AE attr or not */
	IMPISPAEIntegrationTimeUnit AeIntegrationTimeUnit;  /**< AE integration time unit */
	uint32_t AeIntegrationTime;                         /**< AE integration time value */
	uint32_t AeAGain;                                   /**< unit:gain factor x 1024 */
	uint32_t AeDGain;                                   /**< unit:gain factor x 1024 */
	uint32_t AeIspDGain;                                /**< unit:gain factor x 1024*/

	/* these attrs for short frame on WDR mode*/
	uint32_t AeShortIntegrationTime;                    /**< AE integration time value */
	uint32_t AeShortAGain;                              /**< unit:gain factor x 1024 */
	uint32_t AeShortDGain;                              /**< unit:gain factor x 1024 */
	uint32_t AeShortIspDGain;                           /**< unit:gain factor x 1024 */

	uint32_t ev;										/**< */
	uint32_t bv;										/**< */
	uint32_t luma;			       						/**< AE Luma value */
	uint32_t luma_scence;		       					/**< AE scene Luma value */
} IMPISPAeAttr;

/**
 *  Client's notify types of AE library
 */
typedef enum {
	IMPISP_AE_NOTIFY_FPS_CHANGE,						/**< AE notify the fps change */
} IMPISPAeNotify;

/**
 * AE callback function of client auto exposure Library
 */
typedef struct {
	void *priv_data;																	/**< Private data pointer; the SDK stores it and passes it back unchanged, and the caller owns its lifetime */
	int (*open)(void *priv_data, IMPISPAeInitAttr *AeInitAttr);                         /**< AE open function for the client library; called from the EnableSensor flow, and AeInitAttr is valid only during the callback */
	void (*close)(void *priv_data);													    /**< AE close function for the client library; called from the DisableSensor flow after the algorithm thread is cancelled */
	void (*handle)(void *priv_data, IMPISPAeInfo *AeInfo, IMPISPAeAttr *AeAttr);  		/**< AE handle function for the client library; called repeatedly by an SDK internal AE algorithm thread, and input/output pointers are valid only during that callback */
	int (*notify)(void *priv_data, IMPISPAeNotify notify, void *data);                  /**< AE notify function for the client library; the current FPS-change path calls it synchronously with data == NULL */
} IMPISPAeAlgoFunc;

/**
 * @fn int32_t IMP_ISP_SetAeAlgoFunc(IMPVI_NUM num, IMPISPAeAlgoFunc *ae_func)
 *
 * User defined auto exposure library registration interface
 *
 * @param[in]  num         Sensor slot to operate on.
 * @param[in]  ae_func     Callback function table; pass NULL to unregister the custom AE library.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call it after IMP_ISP_Open and before the target sensor enters the Run state; the typical order is after successful IMP_ISP_AddSensor and before IMP_ISP_EnableSensor. Calling it after the sensor is already running returns an error.
 * @attention num must be a valid sensor slot. When ae_func is non-NULL,
 * open, handle, and close must be valid function pointers; Enable/Disable
 * flows call these callbacks.
 * @attention The SDK copies the whole IMPISPAeAlgoFunc structure, so the
 * ae_func pointer itself may be released after the call; data referenced by
 * priv_data must remain valid until unregistering or until Sensor Disable
 * finishes.
 * @attention handle runs in an SDK-created AE algorithm thread. Do not block for a long time, and do not call SDK APIs from the callback that would wait for Enable/Disable or destruction of the same sensor. Copy input data yourself if it must outlive the callback.
 */
int32_t IMP_ISP_SetAeAlgoFunc(IMPVI_NUM num, IMPISPAeAlgoFunc *ae_func);

/**
 * Client's AWB library AWB init information
 */
typedef struct {
	IMPISPAWBStatisAttr AwbStatis;							/**< awb statis attributes */
} IMPISPAwbInitAttr;

/**
 * Client's AWB library AWB information
 */
typedef struct {
	uint32_t cur_r_gain;								/**< current awb r-gain */
	uint32_t cur_b_gain;								/**< current awb b-gain */
	uint32_t r_gain_statis;								/**< current awb r-gain of global statis */
	uint32_t b_gain_statis;								/**< current awb b-gain of global statis */
	uint32_t bright_min;								/**< The minimum value of the AWB statistical threshold is set.
														  Components lower than this threshold are not included in the statistics.
														  This threshold takes effect in the next frame.
														  The effective range of this threshold is 1 to 255.
														  0 indicates the parameters in the usage effect file. */
	uint32_t bright_max;								/**< The maximum value of the AWB statistical threshold is set.
														  Components greater than this threshold are not included in the statistics.
														  This threshold takes effect in the next frame.
														  The effective range of this threshold is 1 to 255.
														  0 indicates the parameters in the usage effect file. */
	uint32_t bright_mid;								/**<Median value of AWB statistical threshold(read-only). min ~ mid & mid ~ max */
	IMPISPAWBStatisInfo awb_statis;						/**< current awb statis info for each zone */
} IMPISPAwbInfo;

/**
 * client's AWB library AWB attributes
 */
typedef struct {
	uint32_t change;	/**< Whether to update AWB attributes */
	uint32_t r_gain;	/**< AWB R-gain attribute */
	uint32_t b_gain;	/**< AWB B-gain attribute */
	uint32_t ct;	/**< AWB color temperature */
} IMPISPAwbAttr;

/**
 *  Client's notify types of AWB library
 */
typedef enum {
	IMPISP_AWB_NOTIFY_MODE_CHANGE,	/**< Current AWB mode changed */
} IMPISPAwbNotify;

/**
 * third-party client's AWB library callback functions
 */
typedef struct {
	void *priv_data;																		/**< Private data pointer; the SDK stores it and passes it back unchanged, and the caller owns its lifetime */
	int (*open)(void *priv_data, IMPISPAwbInitAttr *AwbInitAttr);                           /**< AWB open function for the client library; called from the EnableSensor flow, and AwbInitAttr is valid only during the callback */
	void (*close)(void *priv_data);                                                         /**< AWB close function for the client library; called from the DisableSensor flow after the algorithm thread is cancelled */
	void (*handle)(void *priv_data, IMPISPAwbInfo *AwbInfo, IMPISPAwbAttr *AwbAttr);  		/**< AWB handle function for the client library; called repeatedly by an SDK internal AWB algorithm thread, and input/output pointers are valid only during that callback */
	int (*notify)(void *priv_data, IMPISPAwbNotify notify, void *data);                     /**< AWB notify function for the client library; the current public implementation does not trigger this callback */
} IMPISPAwbAlgoFunc;

/**
 * @fn int32_t IMP_ISP_SetAwbAlgoFunc(IMPVI_NUM num, IMPISPAwbAlgoFunc *awb_func)
 *
 * the callback functions interface for third-party custom AWB library.
 *
 * @param[in]  num         Sensor slot to operate on.
 * @param[in]  awb_func    Callback function table; pass NULL to unregister the custom AWB library.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call it after IMP_ISP_Open and before the target sensor enters the Run state; the typical order is after successful IMP_ISP_AddSensor and before IMP_ISP_EnableSensor. Calling it after the sensor is already running returns an error.
 * @attention num must be a valid sensor slot. When awb_func is non-NULL,
 * open, handle, and close must be valid function pointers; Enable/Disable
 * flows call these callbacks.
 * @attention The SDK copies the whole IMPISPAwbAlgoFunc structure, so the
 * awb_func pointer itself may be released after the call; data referenced by
 * priv_data must remain valid until unregistering or until Sensor Disable
 * finishes.
 * @attention handle runs in an SDK-created AWB algorithm thread. Do not block for a long time, and do not call SDK APIs from the callback that would wait for Enable/Disable or destruction of the same sensor. Copy input data yourself if it must outlive the callback.
 */
int32_t IMP_ISP_SetAwbAlgoFunc(IMPVI_NUM num, IMPISPAwbAlgoFunc *awb_func);

/**
 * LDC working mode.
 */
typedef enum {
	IMPISP_ONLINE_MODE = 0,  /**<Select the LDC module to be in the online mode */
	IMPISP_OFFLINE_MODE,     /**<Select the LDC module to choose the offline mode */
	IMPISP_LDC_MODE_BUTT,    /**< Boundary value; valid parameters must be less than this value */
} IMPISPLDCMode;

/**
 * @fn int32_t IMP_ISP_LDC_SetMode(IMPISPLDCMode mode)
 *
 * Set the LDC mode interface.
 *
 * @param[in] mode  set LDC mode.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_Open and before IMP_ISP_AddSensor.
 * @attention mode must be less than IMPISP_LDC_MODE_BUTT. The current implementation allows this mode to be set only once; calling it again after online/offline mode has been recorded returns a state error.
 */
int32_t IMP_ISP_LDC_SetMode(IMPISPLDCMode mode);

/**
 * @fn int32_t IMP_ISP_LDC_GetMode(IMPISPLDCMode *mode)
 *
 * Get the LDC mode interface.
 *
 * @param[out] mode  get LDC mode.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_Open; mode must not be NULL.
 * @attention A mode can be read only after IMP_ISP_LDC_SetMode has succeeded; otherwise the current implementation returns an error.
 */
int32_t IMP_ISP_LDC_GetMode(IMPISPLDCMode *mode);

/**
 * Online LDC function type.
 */
typedef enum {
	IMPISP_I2D_MODE  = 1,  /**< I2D mode; supported on PRJ008/PRJ009/PRJ010, not supported on PRJ007 */
	IMPISP_HLDC_MODE = 2,  /**< HLDC mode; supported on PRJ008/PRJ009/PRJ010, not supported on PRJ007 */
	IMPISP_LDC_MODE  = 4,  /**< LDC mode; supported on PRJ007, PRJ008, and PRJ009/PRJ010 */
	IMPISP_LDC_FUNC_BUTT,  /**< Boundary value; valid parameters must be less than this value */
} IMPISPLDCFunc;

/**
 * Online LDC/HLDC LUT block size.
 */
typedef enum {
	IMPISP_LUT_BLOCKSIZE_8x8   =  8,  /**<The block size for calculating the LUT table is 8*8. */
	IMPISP_LUT_BLOCKSIZE_16x16 = 16,  /**<The block size for calculating the LUT table is 16*16. */
	IMPISP_LUT_BLOCKSIZE_32x32 = 32,  /**<The block size for calculating the LUT table is 32*32. */
	IMPISP_LUT_BLOCKSIZE_64x64 = 64,  /**<The block size for calculating the LUT table is 64*64. */
	IMPISP_LUT_BLOCKSIZE_BUTT,        /**< Boundary value for validation; do not use it as an actual block size */
} IMPISPLDCLutBlockSize;

/**
 * I2D rotation, mirror, and flip angle.
 */
typedef enum {
	IMPISP_LDC_I2D_0 = 0,   /**<The angle used for I2D rotation, with an angle size of 0 */
	IMPISP_LDC_I2D_90,      /**<The angle used for I2D rotation, with an angle size of 90 */
	IMPISP_LDC_I2D_180,     /**<The angle used for I2D rotation, with an angle size of 180 */
	IMPISP_LDC_I2D_270,     /**<The angle used for I2D rotation, with an angle size of 270 */
	IMPISP_LDC_I2D_MIRROR,  /**<Image transformation for the I2D module */
	IMPISP_LDC_I2D_FLIP,    /**<Rotation transformation for the I2D module */
	IMPISP_LDC_I2D_BUTT,    /**< Boundary value; valid parameters must be less than this value */
} IMPISPLDCI2dAngle;

/**
 * Online LDC initialization attributes.
 */
typedef struct {
		IMPISPLDCFunc          func;  /**< Online mode function. PRJ007 supports only IMPISP_LDC_MODE; PRJ008/PRJ009/PRJ010 support IMPISP_I2D_MODE, IMPISP_HLDC_MODE, and IMPISP_LDC_MODE */
		IMPISPLDCLutBlockSize  size;  /**< HLDC/LDC block size. In PRJ008/PRJ009/PRJ010 HLDC/LDC modes it must be 8/16/32/64; PRJ007 LDC mode ignores it */
		IMPISPLDCI2dAngle      angle; /**< I2D rotation, mirror, or flip angle. In PRJ008/PRJ009/PRJ010 IMPISP_I2D_MODE, it must be less than IMPISP_LDC_I2D_BUTT */
} IMPISPLDCInitOnlineAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OnlineInit(IMPVI_NUM num, IMPISPLDCInitOnlineAttr *attr);
 *
 * LDC online mode initialization interface.
 *
 * @param[in] num       Sensor slot to operate on.
 * @param[in] attr      Online LDC initialization attributes.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_LDC_SetMode(IMPISP_ONLINE_MODE) succeeds and before IMP_ISP_AddSensor; attr must not be NULL.
 * @attention PRJ007 currently accepts only attr->func == IMPISP_LDC_MODE; PRJ008/PRJ009/PRJ010 accept only IMPISP_I2D_MODE/IMPISP_HLDC_MODE/IMPISP_LDC_MODE.
 * @attention In PRJ008/PRJ009/PRJ010 HLDC/LDC modes, attr->size must be IMPISP_LUT_BLOCKSIZE_8x8/16x16/32x32/64x64; in I2D mode, attr->angle must be less than IMPISP_LDC_I2D_BUTT.
 * @attention During PRJ008/PRJ009/PRJ010 multi-sensor online LDC initialization, HLDC cannot be
 * used together with LDC or I2D.
 */
int32_t IMP_ISP_LDC_OnlineInit(IMPVI_NUM num, IMPISPLDCInitOnlineAttr *attr);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, char lut_name[128])
 *
 * Set the path of the LDC online mode lut table.
 *
 * @param[in] num       Sensor slot to operate on.
 * @param[in] lut_name  LUT-table absolute path; must point to a readable 128-byte buffer.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_LDC_OnlineInit and before IMP_ISP_AddSensor, with LDC mode already set to online.
 * @attention lut_name must point to at least 128 readable bytes, preferably with a NUL-terminated path string.
 * @attention On PRJ008/PRJ009/PRJ010, configuring a LUT path is mutually exclusive with parameter-mode LUT generation; if the current mode is already parameter mode, setting a LUT path returns an error. On PRJ007 this records the API LUT path for AddSensor-time initialization.
 */
int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, char lut_name[128]);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetLut(IMPVI_NUM num, char lut_name[128])
 *
 * Get the path of the LDC online mode lut table.
 *
 * @param[in] num        Sensor slot to operate on.
 * @param[out] lut_name  lut table absolute path.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention lut_name must not be NULL and must point to at least a 128-byte writable buffer. The current implementation copies a path only when already in LUT-path mode; otherwise the caller buffer may remain unchanged.
 * @attention This API requires LDC mode to have been set to online. On PRJ007 it returns a path only after LDC has been enabled and a LUT path has been set through the API.
 */
int32_t IMP_ISP_LDC_OnlineGetLut(IMPVI_NUM num, char lut_name[128]);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetFunc(IMPVI_NUM num, IMPISPLDCFunc *func);
 *
 * Get the online LDC module function.
 *
 * @param[in] num    Sensor slot to operate on.
 * @param[out] func  Functional status.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention PRJ008/PRJ009/PRJ010 are supported; PRJ007 returns -EVERMISMATH.
 * @attention Call this after IMP_ISP_LDC_OnlineInit and IMP_ISP_AddSensor; func must not be NULL.
 */
int32_t IMP_ISP_LDC_OnlineGetFunc(IMPVI_NUM num, IMPISPLDCFunc *func);

/**
 * Online LDC/HLDC state switch.
 */
typedef enum {
	IMPISP_LDC_CLOSE = 0,   /**< Disable the online LDC/HLDC function. */
	IMPISP_LDC_OPEN,        /**< Enable the online LDC/HLDC function. */
}IMPISPLDCOnlineState;      /**< Online LDC/HLDC state switch, supported on PRJ008/PRJ009/PRJ010. */

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetState(IMPVI_NUM num, IMPISPLDCOnlineState *state);
 *
 * Get the online LDC/HLDC state.
 *
 * @param[in] num     Sensor slot to operate on.
 * @param[out] state  LDC/HLDC function state.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention PRJ008/PRJ009/PRJ010 are supported; PRJ007 returns -EVERMISMATH.
 * @attention Call this after IMP_ISP_LDC_OnlineInit and IMP_ISP_AddSensor; state must not be NULL.
 * @attention Valid only when the online function is HLDC or LDC; querying state in I2D mode returns a state error.
 */
int32_t IMP_ISP_LDC_OnlineGetState(IMPVI_NUM num, IMPISPLDCOnlineState *state);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetState(IMPVI_NUM num, IMPISPLDCOnlineState state);
 *
 * Set the online LDC/HLDC state.
 *
 * @param[in] num    Sensor slot to operate on.
 * @param[in] state  LDC/HLDC function state.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention PRJ008/PRJ009/PRJ010 are supported; PRJ007 returns -EVERMISMATH.
 * @attention Call this after IMP_ISP_LDC_OnlineInit and IMP_ISP_AddSensor; state must be IMPISP_LDC_CLOSE or IMPISP_LDC_OPEN.
 * @attention Valid only when the online function is HLDC or LDC; setting state in I2D mode returns a state error.
 * @attention In LDC mode, closing generates a no-effect LUT; reopening reloads/regenerates the LUT from the LUT path or bin LDC parameters.
 */
int32_t IMP_ISP_LDC_OnlineSetState(IMPVI_NUM num, IMPISPLDCOnlineState state);

/**
 * Online LDC/HLDC LUT buffer mode.
 */
typedef enum {
	IMPISP_LDC_BUF_DOUBLE = 0,  /**< Allocate two LUT buffers. */
	IMPISP_LDC_BUF_SINGLE = 1,  /**< Allocate one LUT buffer. */
	IMPISP_LDC_BUF_BUTT,        /**< Boundary value; valid parameters must be less than this value */
}IMPISPLDCLutBufMode;           /**< Online LDC/HLDC LUT buffer mode, supported on PRJ008/PRJ009/PRJ010. */
/**
 * @fn int32_t IMP_ISP_LDC_OnlineSetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode mode)
 *
 * Set the LUT buffer mode for online LDC/HLDC.
 *
 * @param[in] num    Sensor slot to operate on.
 * @param[in] mode   LUT buffer mode for LDC/HLDC.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention PRJ008/PRJ009/PRJ010 are supported; PRJ007 returns -EVERMISMATH.
 * @attention Call this after IMP_ISP_LDC_OnlineInit and before IMP_ISP_AddSensor; calling it after AddSensor returns a state error.
 * @attention mode must be IMPISP_LDC_BUF_SINGLE or
 * IMPISP_LDC_BUF_DOUBLE; other values are invalid.
 */
int32_t IMP_ISP_LDC_OnlineSetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode mode);

/**
 * @fn int32_t IMP_ISP_LDC_OnlineGetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode *mode)
 *
 * Get the LUT buffer mode for online LDC/HLDC.
 *
 * @param[in] num    Sensor slot to operate on.
 * @param[out] mode  LUT buffer mode for LDC/HLDC.
 *
 * @retval 0 Success
 * @retval Non-zero Failure, error code returned.
 *
 * @attention PRJ008/PRJ009/PRJ010 are supported; PRJ007 returns -EVERMISMATH.
 * @attention Call this after IMP_ISP_LDC_OnlineInit and IMP_ISP_AddSensor; mode must not be NULL.
 */
int32_t IMP_ISP_LDC_OnlineGetLutBufMode(IMPVI_NUM num, IMPISPLDCLutBufMode *mode);

/**
 * @fn int32_t IMP_ISP_SetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * Single Frame Drop Interface.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[in] attr	Frame drop attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark If (lsize + 1) frames are received, the number of dropped frames will be equal to the number of invalid bits of fmark.
 * @remark Example: When lsize=3 and fmark=0x5, the 2nd and 4th frames are dropped every 4 frames.
 * @remark A single call to this interface will trigger only one round of frame-dropping operation,
 * and the interface will automatically revert to the non-frame-dropping state upon completion of the operation.
 * @remark lsize has a maximum value of 15, with the number of valid bits for fmark not exceeding 15.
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
 * @attention Before using it, ensure that IMP_ISP_Open is working properly.
 * @attention attr must not be NULL. The current implementation checks all three channels and returns an error if any lsize > 15.
 * @attention For each channel, use IMPISP_TUNING_OPS_MODE_DISABLE/ENABLE for enable; only the low lsize + 1 bits of fmark participate in this one-shot drop round.
 */
int32_t IMP_ISP_SetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr);

/**
 * @fn int32_t IMP_ISP_GetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
 *
 * Get frame drop attr.
 *
 * @param[in] num	Sensor slot to operate on.
 * @param[out] attr	Frame drop attr.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @remark If (lsize + 1) frames are received, the number of dropped frames will be equal to the number of invalid bits of fmark.
 * @remark Example: When lsize=3 and fmark=0x5, the 2nd and 4th frames are dropped every 4 frames.
 * @remark A single call to this interface will trigger only one round of frame-dropping operation,
 * and the interface will automatically revert to the non-frame-dropping state upon completion of the operation.
 * @remark lsize has a maximum value of 15, with the number of valid bits for fmark not exceeding 15.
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
 * @attention Before using it, ensure that IMP_ISP_Open is working properly.
 * @attention attr must not be NULL. After reading from the driver, the current implementation clamps each channel's lsize to 15 when the returned value is larger.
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
