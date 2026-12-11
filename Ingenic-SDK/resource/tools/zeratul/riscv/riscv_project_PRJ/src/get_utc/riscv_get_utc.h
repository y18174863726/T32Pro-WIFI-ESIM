#ifndef __RISCV_GET_UTC_H__
#define __RISCV_GET_UTC_H__

#include <stdint.h>
#include "config.h"	/* GET_TIME_FROM_WIFI：置 0 时下面整套接口不存在 */

#if GET_TIME_FROM_WIFI

struct riscv_get_utc_info {
	uint32_t utc_seconds;
	uint32_t utc_usec;
	uint8_t status;
};

#define RISCV_GET_UTC_TZ_HOUR 8

void riscv_get_utc_init(void);
int riscv_get_utc_get(struct riscv_get_utc_info *time);
uint8_t riscv_get_utc_local_hour(uint32_t utc_seconds);

/* 取一次并写进 g_riscvFastControlPara->epoch_utc[]，失败不重试。 */
void get_time_from_wifi(void);

#endif /* GET_TIME_FROM_WIFI */

#endif /* __RISCV_GET_UTC_H__ */
