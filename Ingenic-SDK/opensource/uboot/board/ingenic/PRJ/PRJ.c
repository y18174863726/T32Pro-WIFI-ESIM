/*
 * Ingenic PRJ007 setup code
 *
 * Copyright (c) 2013 Ingenic Semiconductor Co.,Ltd
 * Author: Matthew <xu.guo@ingenic.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <common.h>
#include <nand.h>
#include <net.h>
#include <netdev.h>
#include <asm/gpio.h>
#include <asm/arch/cpm.h>
#include <asm/arch/nand.h>
#include <asm/arch/mmc.h>
#include <asm/arch/clk.h>
#include <power/d2041_core.h>

DECLARE_GLOBAL_DATA_PTR;

extern int jz_net_initialize(bd_t *bis);
struct cgu_clk_src cgu_clk_src[] = {
	{HELIX, MPLL},
	{MACPHY, CONFIG_MACPHY_SEL_PLL},
	{MSC, MPLL},
	{SSI, MPLL},
	{CIM, MPLL},
	{ISP, MPLL},
	{SFC0, MPLL},
	{SFC1, MPLL},
	{I2S, EXCLK},
	{SRC_EOF,SRC_EOF}
};

#ifdef CONFIG_BOOT_ANDROID
extern void boot_mode_select(void);
#endif

#ifdef CONFIG_PMU_D2041
extern int d2041_regulator_init(void);
#endif
#ifdef CONFIG_PMU_RICOH6x
extern int ricoh61x_regulator_init(void);
#endif

int board_early_init_f(void)
{
	/*MSC0 GPIO默认输出低，避免IO漏电*/
	ingenic_msc_gpio_enable(0);

	return 0;
}

#ifdef CONFIG_REGULATOR
int regulator_init(void)
{
	int ret;
#ifdef CONFIG_PMU_D2041
	ret = d2041_regulator_init();
#endif
#ifdef CONFIG_PMU_RICOH6x
	ret = ricoh61x_regulator_init();
#endif
	return ret;
}
#endif /* CONFIG_REGULATOR */

int board_early_init_r(void)
{
#ifdef CONFIG_REGULATOR
	regulator_init();
#endif
	return 0;
}

#ifdef CONFIG_USB_GADGET
int jz_udc_probe(void);
void board_usb_init(void)
{
	jz_udc_probe();
}
#endif /* CONFIG_USB_GADGET */

int misc_init_r(void)
{
#if defined(CONFIG_DDR_PARAMS_STRUCT)
	char *bootargs_env;

	/* 检查环境变量中是否已经有 bootargs */
	bootargs_env = getenv("bootargs");

	/* 如果环境变量中没有 bootargs，则自动设置 */
	if (!bootargs_env || !strstr(bootargs_env, "mem="))
	{
		switch (gd->ram_size)
		{
			case 0x04000000:  // 64MByte == 512Mbit
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_512 CONFIG_BOOTARGS);
				break;
			case 0x08000000: // 128MByte == 1024Mbit
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_1G CONFIG_BOOTARGS);
				break;
			case 0x10000000: // 256MByte == 2048Mbit
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_2G CONFIG_BOOTARGS);
				break;
			case 0x20000000: // 512MByte == 4096Mbit
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_4G CONFIG_BOOTARGS);
				break;
			case 0x40000000: // 1GMByte == 8GMbit
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_8G CONFIG_BOOTARGS);
				break;
			default:
				printf("*** Warning - [bootargs] This RAM(%dMB) size is not supported. The default configuration is 64MB.\n", gd->ram_size / 1024 / 1024);
				setenv("bootargs", BOOTARGS_CONSOLE BOOTARGS_MEM_512 CONFIG_BOOTARGS);
				break;
		}
	}
#endif
#if 0 /* TO DO */
	uint8_t mac[6] = { 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc };

	/* set MAC address */
	eth_setenv_enetaddr("ethaddr", mac);
#endif
#ifdef CONFIG_BOOT_ANDROID
	boot_mode_select();
#endif

#if defined(CONFIG_CMD_BATTERYDET) && defined(CONFIG_BATTERY_INIT_GPIO)
	battery_init_gpio();
#endif
	return 0;
}

/* int board_nand_init(struct nand_chip *nand)
{
	return 0;
} */
#ifdef CONFIG_SYS_NAND_SELF_INIT
void board_nand_init(void)
{
}
#else
int board_nand_init(struct nand_chip *nand)
{
    return 0;
}
#endif

#ifdef CONFIG_MMC
int board_mmc_init(bd_t *bd)
{
	jz_mmc_init();
	return 0;
}
#endif

int board_eth_init(bd_t *bis)
{
	return jz_net_initialize(bis);
}

#ifdef CONFIG_SPL_NAND_SUPPORT
void nand_init(void)
{
}

int nand_spl_load_image(uint32_t offs, unsigned int size, void *dst)
{
	return 0;
}

void nand_deselect(void)
{
}
#endif

#ifdef CONFIG_SPL_NOR_SUPPORT
int spl_start_uboot(void)
{
	return 1;
}
#endif
/* U-Boot common routines */
int checkboard(void)
{
#ifdef CONFIG_PRJ010
	puts("Board: PRJ010 (Ingenic XBurst SoC)\n");
#elif defined CONFIG_PRJ007
	puts("Board: PRJ007 (Ingenic XBurst PRJ007 SoC)\n");
#elif defined CONFIG_PRJ008
	puts("Board: PRJ008 (Ingenic XBurst PRJ008 SoC)\n");
#elif defined CONFIG_PRJ009
	puts("Board: PRJ009 (Ingenic XBurst PRJ009 SoC)\n");
#else
	puts("Board: PRJ (Ingenic XBurst PRJ SoC)\n");
#endif
	return 0;
}

#ifdef CONFIG_SPL_BUILD

void spl_board_init(void)
{
}

#endif /* CONFIG_SPL_BUILD */
