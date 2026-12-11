/* SPDX-License-Identifier: GPL-2.0+ */
/*
* Xburst u-boot global infomation structure.
*
* Copyright (c) 2013 Ingenic Semiconductor Co.,Ltd
*
*/

#ifndef __GLOBAL_INFO_H__
#define __GLOBAL_INFO_H__

#include <asm/arch/gpio.h>

typedef union soc {
	uint32_t d32;
	struct {
		unsigned PRJ007:1;
		unsigned PRJ008:1;
		unsigned PRJ009:1;
		unsigned reserved_0:5;
		unsigned kgd_type:8;
		unsigned kgd_id:8;
		unsigned soc_version:8;
	} xburst; /* soc type */

	struct {
		unsigned reserved_0:8;
		unsigned info:16;
		unsigned reserved_1:8;
	} kgd;
} jz_soc_info;

typedef union ddr {
	uint32_t d32;
	struct {
		unsigned reserved0:8;
		unsigned ddrp_wrap_v:8;
		unsigned efuse_ddrpar_v:8;
		unsigned ddr_timing_v:8;
	} ddr_par;
} jz_ddr_config;

struct global_info {
	uint32_t extal;
	uint32_t cpufreq;
	uint32_t ddrfreq;
	uint32_t ddr_div;
	uint32_t uart_idx;
	uint32_t baud_rate;
	jz_soc_info soc;
	jz_ddr_config ddr_config;
};

#endif /* __GLOBAL_INFO_H__ */
