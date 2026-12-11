#ifndef __RISCV_COMMON_H
#define __RISCV_COMMON_H

#include <stdint.h>
#include "config.h"
int get_timer(void);
void riscv_udelay(uint32_t udelay);
void riscv_mdelay(uint32_t mdelay);
void riscv_sdelay(uint32_t sdelay);
void stop_riscv_early();

/* 收敛停机后小核去向：0 = 停机（默认，不可唤醒）；1 = 待命（常驻，保留 MSIP 门铃） */
extern int g_riscvStandbyEnable;

inline void riscv_cache_refresh()
{
	asm volatile ("fence.i");
	asm volatile ("fence");
}
#endif
