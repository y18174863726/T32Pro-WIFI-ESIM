#ifndef __SENSOR_DRV_H__
#define __SENSOR_DRV_H__

#include "riscv.h"
#include "lib_tisp.h"

#define LOG2_GAIN_SHIFT 16

int sensor_init(int vinum);
sensor_attr_t *get_sensor_attr(uint32_t vinum);

#endif /* __SENSOR_DRV_H__ */
