#ifndef __RISCV_GET_CPUINFO_H_
#define __RISCV_GET_CPUINFO_H_
#include "riscv_common.h"
typedef enum {
	SOC_T31_START,
	SOC_T31_L = SOC_T31_START,
	SOC_T31_N,
	SOC_T31_X,
	SOC_T31_A,
	SOC_T31_ZL,
	SOC_T31_ZX,
	SOC_T31_END = SOC_T31_ZX,
} IMPCPUID;


int get_cpuinfo(uint32_t addr, uint32_t *value);
IMPCPUID get_cpu_id(void);
uint32_t get_ddr_size();

#endif
