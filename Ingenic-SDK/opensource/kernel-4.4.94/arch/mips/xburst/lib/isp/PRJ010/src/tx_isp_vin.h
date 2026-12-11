#ifndef __TX_ISP_VIN_H__
#define __TX_ISP_VIN_H__

#include "lib_tx_isp.h"
#include "tx-isp-common.h"

struct tx_isp_vin_device {
	struct tx_isp_subdev sd;
	struct list_head sensors;
	struct tx_isp_sensor *active[SENSORNUM]; /* the sensor instance */

	struct mutex mlock;
	struct mutex sen_mlock[SENSORNUM];
	int state[SENSORNUM];
	unsigned int refcnt;
	multisensor_mode_t multi_mode; //0:disable, 1: enable
	/*struct tx_isp_subdev_platform_data *pdata;*/
	tisp_oneshot_state_t oneshot_state;
};

#define sd_to_vin_device(sd) (container_of(sd, struct tx_isp_vin_device, sd))

/* Weak default implementation, can be overridden by another TU. */
struct tx_isp_subdev *subdev_sensor_register_i2c_device(struct tx_isp_sensor_register_info *info);

#endif
