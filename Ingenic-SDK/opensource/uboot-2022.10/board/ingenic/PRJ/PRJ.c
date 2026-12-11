// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
 * Author: Keven <keven.ywhan@ingenic.com>
 */

#include <common.h>
#include <asm/spl.h>
#ifdef CONFIG_PRJ_A
#include <env.h>
#include <asm/global_data.h>
#endif

void board_boot_order(u32 *spl_boot_list)
{
#if defined(CONFIG_SPL_MMC_SUPPORT)
	spl_boot_list[0] = BOOT_DEVICE_MMC1;
#endif
#ifdef CONFIG_SPL_SFC_NOR_SUPPORT
	spl_boot_list[0] = BOOT_DEVICE_NOR;
#endif
#ifdef CONFIG_SPL_SFC_NAND_SUPPORT
	spl_boot_list[0]  = BOOT_DEVICE_NAND;
#endif
}

#ifdef CONFIG_PRJ_A
DECLARE_GLOBAL_DATA_PTR;

/* 依据运行期探测到的 DDR_SIZE 选择内核 mem/rmem 参数, 直接套用 configs/PRJ.h 预定义宏 */
int board_late_init(void)
{
	const char *mem;

	/* 环境中已有 bootargs_mem(用户 saveenv 持久化), 尊重之, 不覆盖 */
	if (env_get("bootargs_mem"))
		return 0;

	switch (gd->ram_size) {
	case 0x02000000: /* 32MB  - 256Mb */
		mem = BOOTARGS_MEM_256;
		break;
	case 0x04000000: /* 64MB  - 512Mb */
		mem = BOOTARGS_MEM_512;
		break;
	case 0x08000000: /* 128MB - 1Gb */
		mem = BOOTARGS_MEM_1G;
		break;
	case 0x10000000: /* 256MB - 2Gb */
		mem = BOOTARGS_MEM_2G;
		break;
	case 0x20000000: /* 512MB - 4Gb */
		mem = BOOTARGS_MEM_4G;
		break;
	case 0x40000000: /* 1GB   - 8Gb */
		mem = BOOTARGS_MEM_8G;
		break;
	default:
		mem = BOOTARGS_MEM_DEF;
		break;
	}

	/* BOOTARGS_MEM_xxx 以 BOOTARGS_CONSOLE 后的空格开头, 此处去掉前导空格 */
	if (*mem == ' ')
		mem++;

	env_set("bootargs_mem", mem);

	return 0;
}
#endif
