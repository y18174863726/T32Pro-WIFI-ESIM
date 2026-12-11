/*
 * T30 clock common interface
 *
 * Copyright (C) 2017 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <ykli@ingenic.cn>
 * Based on: newxboot/modules/clk/jz4775_clk.c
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
#include <config.h>
#include <riscv_cpm.h>
#include <riscv_clk.h>
#include <riscv_timer.h>
#include "riscv_hw_i2c.h"



/* DECLARE_GLOBAL_DATA_PTR; */
static const char *pll_name[2] __attribute__((unused)) = {"APLL", "MPLL"};

/* #define DUMP_CGU_SELECT */
#ifdef DUMP_CGU_SELECT
static char clk_name[][10] = {
	//	[VPU] = {"vpu"},
	[HELIX] = {"helix"},
	[MACPHY] = {"macphy"},
	/*[OTG] = {"otg"},*/
	[I2S] = {"i2s"},
	//[SFC] = {"sfc"},
	[CIM] = {"cim"},
	[ISP] = {"ispm"},
	[ISPA] = {"ispa"},
	[DDR] = {"ddr"},
	[SFC0] = {"sfc0"},
	[SFC1] = {"sfc1"},
	[PWM] = {"pwm"},
	[MSC] = {"msc"},
	[MSC1] = {"msc1"},
	[LCD] = {"lcd"},
	[TNPU] = {"tnpu"},
};

static char * cgu_name(int clk) {
	return clk_name[clk];
}
#endif
static struct cgu_clk_src cgu_clk_src[] = {
	{HELIX, MPLL},
	{MACPHY, CONFIG_MACPHY_SEL_PLL},
	{MSC, MPLL},
	{SSI, MPLL},
	{CIM, MPLL},
	/* {CIM, VPLL}, */
	{ISP, MPLL},
	{SFC0, VPLL},
	{SFC1, VPLL},
	{I2S, EXCLK},
	{TNPU, APLL},
	{SRC_EOF,SRC_EOF}
};

static struct cgu cgu_clk_sel[CGU_CNT] = {
	[DDR] = {1, CPM_DDRCDR, 30, CONFIG_DDR_SEL_PLL, {0, APLL, MPLL, -1}, 29, 28, 27},
	[HELIX] = {1, CPM_HELIXCDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[MACPHY] = {1, CPM_MACCDR, 30, APLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[LCD] = {1, CPM_LPCDR, 30, VPLL, {APLL, MPLL, VPLL}, 28, 27, 26},
	[I2S] = {1, CPM_I2STCDR, 30, VPLL, {APLL, MPLL, VPLL}, 29, 28, 27}, //需要再配置; i2s 使用VPLL
	[MSC] = {1, CPM_MSC0CDR, 30, CONFIG_CPU_SEL_PLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[MSC1] = {1, CPM_MSC1CDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[SFC0] = {1, CPM_SFC0CDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[SFC1] = {1, CPM_SFC1CDR, 30, VPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[PWM] = {1, CPM_PWMCDR, 30, APLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[SSI] = {1, CPM_SSICDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[CIM] = {1, CPM_CIMCDR, 30, VPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[ISP] = {1, CPM_ISPMCDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[ISPA] = {1, CPM_ISPACDR, 30, MPLL, {APLL, MPLL, VPLL}, 29, 28, 27},
	[TNPU] = {1, CPM_TNPUCDR, 30, APLL, {APLL, MPLL, VPLL}, 29, 28, 27},
};

#if 0
void clk_prepare(void)
{
	/*stop clk and set div max*/
	int id;
	struct cgu *cgu = NULL;
	unsigned regval = 0, reg = 0;
	for (id = 0; id < CGU_CNT; id++) {
		cgu = &(cgu_clk_sel[id]);
		reg = CPM_BASE + cgu->off;

		if (id == MSC || id == MSC1 || id == TNPU || id == ISPA || id == ISPS)
			continue;

		regval = readl(reg);
		/*set div max*/
		regval |= 0xff | (1 << cgu->ce);
		while (readl(reg) & (1 << cgu->busy));
		writel(regval, reg);

		/*stop clk*/
		while (readl(reg) & (1 << cgu->busy));
		regval = readl(reg);
		regval |= ((1 << cgu->stop) | (1 << cgu->ce));
		writel(regval, reg);
		while (readl(reg) & (1 << cgu->busy));

		/*clear ce*/
		regval = readl(reg);
		regval &= ~(1 << cgu->ce);
		writel(regval, reg);
#ifdef DUMP_CGU_SELECT
		printf_debug("%s(0x%x) :0x%x\n",clk_name[id] ,reg,  readl(reg));
#endif
	}
}

/***************外设时钟源选择30 31位******************/
void cgu_clks_set(struct cgu *cgu_clks, int nr_cgu_clks)
{
	int i, j, id;
	unsigned int xcdr = 0;
	unsigned int reg = 0;

	for (i = 0; cgu_clk_src[i].cgu_clk != SRC_EOF; i++) {
		id = cgu_clk_src[i].cgu_clk;
		cgu_clks[id].sel_src = cgu_clk_src[i].src;
	}

	for(i = 0; i < nr_cgu_clks; i++) {
		for (j = 0; j < 4; j++) {
			if (cgu_clks[i].sel_src == cgu_clks[i].sel[j] &&
					cgu_clks[i].en == 1) {
				reg = CPM_BASE + cgu_clks[i].off;
				xcdr = readl(reg);
				xcdr &= ~(3 << 30);

				xcdr |= j << cgu_clks[i].sel_bit;
				writel(xcdr, reg);

#ifdef DUMP_CGU_SELECT
				printf_debug("%s: 0x%X: value=0x%X j = %d\n", cgu_name(i), reg, readl(reg), j);
#endif
				break;
			}
		}

	}
	
}
#endif

static unsigned int pll_get_rate(int pll)
{
	unsigned int cpxpcr = 0;
	unsigned int m, n, od0, od1;

	switch (pll) {
	case APLL:
//#ifdef CONFIG_SYS_APLL_FRAC
//		return CONFIG_SYS_APLL_FREQ;
//#endif
		cpxpcr = cpm_inl(CPM_CPAPCR);
		break;
	case MPLL:
//#ifdef CONFIG_SYS_MPLL_FRAC
//		return CONFIG_SYS_MPLL_FREQ;
//#endif
		cpxpcr = cpm_inl(CPM_CPMPCR);
		break;
	case VPLL:
//#ifdef CONFIG_SYS_VPLL_FRAC
//		return CONFIG_SYS_VPLL_FREQ;
//#endif
		cpxpcr = cpm_inl(CPM_CPVPCR);
		break;
	default:
		return 0;
	}

	m = (cpxpcr >> 20) & 0xfff;
	n = (cpxpcr >> 14) & 0x3f;
	od1 = (cpxpcr >> 11) & 0x7;
	od0 = (cpxpcr >> 8) & 0x7;
#if SOC_PRJ009
	/* PRJ009 的 MPLL：OD0/OD1 存的是减一值 */
	if (pll == MPLL) {
		od0 += 1;
		od1 += 1;
	}
#endif
	if (!n || !od0 || !od1)
		return 0;
//#ifdef CONFIG_BURNER
//	return (unsigned int)((unsigned long)gd->arch.gi->extal * m / n / od0 / od1);
//#else
	return (unsigned int)((unsigned long)(CONFIG_SYS_EXTAL / 4000) * m / n / od0 / od1 * 4000);
//#endif
}

#if 0
static unsigned int get_ddr_rate(void)
{
	unsigned int ddrcdr  = cpm_inl(CPM_DDRCDR);

	switch ((ddrcdr >> 30) & 3) {
	case 1:
		return pll_get_rate(APLL) / ((ddrcdr & 0xf) + 1);
	case 2:
		return pll_get_rate(MPLL) / ((ddrcdr & 0xf) + 1);
	}
	return 0;
}

static unsigned int get_cclk_rate(void)
{
	unsigned int cpccr  = cpm_inl(CPM_CPCCR);

	switch ((cpccr >> 28) & 3) {
	case 1:
		return pll_get_rate(APLL) / ((cpccr & 0xf) + 1);
	case 2:
		return pll_get_rate(MPLL) / ((cpccr & 0xf) + 1);
	}
	return 0;
}

#if 0
static unsigned int get_mac_rate(unsigned int xcdr)
{
	unsigned int maccdr  = cpm_inl( CPM_MACCDR );

	switch ( maccdr >> 30 ) {
	case 0:
		pll_get_rate(APLL) / ((maccdr & 0xff) + 1);
		break;
	case 1:
		pll_get_rate(MPLL) / ((maccdr & 0xff) + 1);
		break;
	case 2:
		pll_get_rate(VPLL) / ((maccdr & 0xff) + 1);
		break;
	default:
		break;
	}

	return 0;
}
#endif

static unsigned int get_msc_rate(unsigned int xcdr)
{
	unsigned int msc0cdr  = cpm_inl(CPM_MSC0CDR);
	unsigned int mscxcdr  = cpm_inl(xcdr);
	unsigned int ret = 1;

	switch (msc0cdr >> 30) {
	case 0:
		ret = pll_get_rate(APLL) / (((mscxcdr & 0xff) + 1) * 2);
		break;
	case 1:
		ret = pll_get_rate(MPLL) / (((mscxcdr & 0xff) + 1) * 2);
		break;
	default:
		break;
	}

	return ret;
}

unsigned int cpm_get_h2clk(void)
{
	int h2clk_div;
	unsigned int cpccr  = cpm_inl(CPM_CPCCR);

	h2clk_div = (cpccr >> 12) & 0xf;

	switch ((cpccr >> 24) & 3) {
	case 1:
		return pll_get_rate(APLL) / (h2clk_div + 1);
	case 2:
		return pll_get_rate(MPLL) / (h2clk_div + 1);
	}
	return 0;
}

unsigned int clk_get_rate(int clk)
{
	switch (clk){
	case DDR:
		return get_ddr_rate();
	case CPU:
		return get_cclk_rate();
	case H2CLK:
		return cpm_get_h2clk();
	/* case MACPHY: */
	/* 	return get_mac_rate(CPM_MACCDR); */
	case MSC0:
		return get_msc_rate(CPM_MSC0CDR);
	case MSC1:
		return get_msc_rate(CPM_MSC1CDR);
	case APLL:
		return pll_get_rate(APLL);
	case MPLL:
		return pll_get_rate(MPLL);
	case VPLL:
		return pll_get_rate(VPLL);
	case EXCLK:
		return pll_get_rate(EXCLK);
	}

	return 0;
}
#endif

void clk_set_rate(int clk, unsigned long rate)
{
	unsigned int cdr;
	unsigned int pll_rate;
	struct cgu *cgu = NULL;
	unsigned regval = 0;
	unsigned int busy_timeout = 150000;
	if (clk >= CGU_CNT) {
		printf("[clk] set rate: bad clk id %d\n", clk);
		return;
	}
	if (!rate) {
		printf("[clk] set rate: id %d, rate 0\n", clk);
		return;
	}

	cgu = &(cgu_clk_sel[clk]);
	regval = cpm_inl(cgu->off);
	pll_rate = pll_get_rate(cgu->sel_src);
	if (!pll_rate) {
		printf("[clk] set rate: id %d, src has no rate\n", clk);
		return;
	}

	if (pll_rate % rate >= rate/ 2)
		pll_rate += rate - ( pll_rate % rate );
	else
		pll_rate -= ( pll_rate % rate );

	if (clk == MSC0 || clk == MSC1) {
		cdr = (pll_rate / rate) / 2;
		cdr = cdr ? cdr - 1 : 0;
	} else {
		cdr = pll_rate / rate;
		cdr = cdr ? cdr - 1 : 0;
	}
	if (cdr > 0xff)
		cdr = 0xff;
	#ifdef DUMP_CGU_SELECT
	printf_debug("pll_rate = %d, rate = %d, cdr = %d\n",pll_rate,rate,cdr);
	#endif

	if (clk == DDR)
		regval &= ~(0xf | 0x3f << 24);
	else
		regval &= ~(3 << cgu->stop | 0xff);
	regval |= ((1 << cgu->ce) | cdr);

	/* TNPU 总线与工作两个分频字段取同值。 */
	if(clk == TNPU)
		regval |= (cdr << 4);
	cpm_outl(regval, cgu->off);
	/* MSC1's CDR busy bit is not implemented on the RISC-V view. */
	if (clk != MSC1) {
		while ((cpm_inl(cgu->off) & (1 << cgu->busy)) && busy_timeout--)
			;
		if (!busy_timeout)
			printf("[clk] id %d busy timeout, reg=0x%x\n", clk,
			       cpm_inl(cgu->off));
	}
#ifdef DUMP_CGU_SELECT
	printf_debug("%s(0x%x) :0x%x\n",clk_name[clk] ,regval,  cpm_inl(cgu->off));
#endif


	return;
}

#if 0
void clk_init(void)
{
	/*********打开外设时钟门控开关**********************/
	unsigned int reg_clkgr = cpm_inl(CPM_CLKGR0);
	unsigned int reg_clkgr1 = cpm_inl(CPM_CLKGR1);
	unsigned int gate = 0
#ifdef CONFIG_JZ_MMC_MSC0
		| CPM_CLKGR_MSC0
#endif
#ifdef CONFIG_JZ_MMC_MSC1
		| CPM_CLKGR_MSC1
#endif
#if defined(CONFIG_SFC0_NOR) || defined(CONFIG_SFC0_NAND)
		| CPM_CLKGR_SFC0
#endif
#ifdef CONFIG_JZ_SPL_ADC
		| CPM_CLKGR_SADC
#endif
		| CPM_CLKGR_I2C1
		| CPM_CLKGR_I2C0
		| CPM_CLKGR_ISP
		| CPM_CLKGR_VPU
		| CPM_CLKGR1_PWM
		;

	reg_clkgr &= ~gate;
	cpm_outl(reg_clkgr,CPM_CLKGR0);

	gate = 0
#ifdef CONFIG_NET_GMAC
		| CPM_CLKGR1_GMAC
#endif
#if defined(CONFIG_SFC1_NOR) || defined(CONFIG_SFC1_NAND)
		| CPM_CLKGR1_SFC1
#endif
#ifdef CONFIG_HARD_LZMA
		| CPM_CLKGR1_LZMA0
		| CPM_CLKGR1_LZMA1
#endif
		| CPM_CLKGR1_TNPU
#ifdef CONFIG_JZ_SPL_PWM
		| CPM_CLKGR1_PWM
#endif
		;

	reg_clkgr1 &= ~gate;
	cpm_outl(reg_clkgr1,CPM_CLKGR1);

	/*************设置外设的时钟源 31:30 ***************/
	cgu_clks_set(cgu_clk_sel, ARRAY_SIZE(cgu_clk_sel));
}
#endif
/*************开启串口时钟门控**********************/
// void enable_uart_clk(void)
// {
// 	unsigned int clkgr = cpm_inl(CPM_CLKGR0);

// 	switch (gd->arch.gi->uart_idx) {
// #define _CASE(U, N) case U: clkgr &= ~N; break
// 		_CASE(0, CPM_CLKGR_UART0);
// 		_CASE(1, CPM_CLKGR_UART1);
// 	default:
// 		break;
// 	}
// 	cpm_outl(clkgr, CPM_CLKGR0);
// }

void otg_phy_init(enum otg_mode_t mode, unsigned extclk)
{
#ifndef CONFIG_SPL_BUILD
	int ext_sel = 0;
	int tmp_reg = 0;
	/* int timeout = 0x7fffff; */

	tmp_reg = cpm_inl(CPM_USBPCR1);
	tmp_reg &= ~(USBPCR1_REFCLKSEL_MSK | USBPCR1_REFCLKDIV_MSK);
	tmp_reg |= USBPCR1_REFCLKSEL_CORE | USBPCR1_WORD_IF0_16_30;
	switch (extclk/1000000) {
	case 12:
		tmp_reg |= USBPCR1_REFCLKDIV_12M;
		break;
	case 19:
		tmp_reg |= USBPCR1_REFCLKDIV_19_2M;
		break;
	case 48:
		tmp_reg |= USBPCR1_REFCLKDIV_48M;
		break;
	default:
		ext_sel = 1;
	case 24:
		tmp_reg |= USBPCR1_REFCLKDIV_24M;
		break;
	}
	cpm_outl(tmp_reg,CPM_USBPCR1);

#if 0 /* no usb cdr in t5 */
	/*set usb cdr clk*/
	tmp_reg = cpm_inl(CPM_USBCDR);
	tmp_reg &= ~USBCDR_UCS_PLL;
	cpm_outl(tmp_reg, CPM_USBCDR);
	if (ext_sel) {
		unsigned int pll_rate = pll_get_rate(APLL);	//FIXME: default apll
		unsigned int cdr = pll_rate/24000000;
		cdr = cdr ? cdr - 1 : cdr;
		tmp_reg |= (cdr & USBCDR_USBCDR_MSK) | USBCDR_CE_USB;
		tmp_reg &= ~USBCDR_USB_STOP;
		cpm_outl(tmp_reg, CPM_USBCDR);
		while ((cpm_inl(CPM_USBCDR) & USBCDR_USB_BUSY) || timeout--);
		tmp_reg = cpm_inl(CPM_USBCDR);
		tmp_reg &= ~USBCDR_UPCS_MPLL;
		tmp_reg |= USBCDR_UCS_PLL;
		cpm_outl(tmp_reg, CPM_USBCDR);
	} else {
		tmp_reg |= USBCDR_USB_STOP;
		cpm_outl(tmp_reg, CPM_USBCDR);
		while ((cpm_inl(CPM_USBCDR) & USBCDR_USB_BUSY) || timeout--);
	}
	tmp_reg = cpm_inl(CPM_USBCDR);
	tmp_reg &= ~USBCDR_USB_DIS;
	cpm_outl(tmp_reg, CPM_USBCDR);
	if (!timeout)
		printf("USBCDR wait busy bit failed\n");
#endif /* #if 0 */
	ext_sel = ext_sel;
	tmp_reg = cpm_inl(CPM_USBPCR);
	switch (mode) {
	case OTG_MODE:
	case HOST_ONLY_MODE:
		tmp_reg |= USBPCR_USB_MODE_ORG;
		tmp_reg &= ~(USBPCR_VBUSVLDEXTSEL|USBPCR_VBUSVLDEXT|USBPCR_OTG_DISABLE);
		break;
	case DEVICE_ONLY_MODE:
		tmp_reg &= ~USBPCR_USB_MODE_ORG;
		tmp_reg |= USBPCR_VBUSVLDEXTSEL|USBPCR_VBUSVLDEXT|USBPCR_OTG_DISABLE;
	}
	cpm_outl(tmp_reg, CPM_USBPCR);

	tmp_reg = cpm_inl(CPM_OPCR);
	tmp_reg |= OPCR_SPENDN0;
	cpm_outl(tmp_reg, CPM_OPCR);

	tmp_reg = cpm_inl(CPM_USBPCR);
	tmp_reg |= USBPCR_POR;
	cpm_outl(tmp_reg, CPM_USBPCR);
	riscv_udelay(30);
	tmp_reg = cpm_inl(CPM_USBPCR);
	tmp_reg &= ~USBPCR_POR;
	cpm_outl(tmp_reg, CPM_USBPCR);
	riscv_udelay(300);

	tmp_reg = cpm_inl(CPM_CLKGR0);
	tmp_reg &= ~CPM_CLKGR_OTG;
	cpm_outl(tmp_reg, CPM_CLKGR0);
#endif
}

void config_cpm()
{
	/* OPCR bit31：idle 下保持时钟。 */
	WRITE_ADDR(CPM_BASE + CPM_OPCR, READ_ADDR(CPM_BASE + CPM_OPCR) | (1 << 31));
}

static unsigned int cpccr_src_mhz(unsigned int sel, unsigned int apllclk, unsigned int mpllclk)
{
	if ((sel & 3) == 1)
		return apllclk;
	if ((sel & 3) == 2)
		return mpllclk;
	return 0;
}

static void pll_mhz(unsigned int *apll, unsigned int *mpll, unsigned int *vpll)
{
	*apll = pll_get_rate(APLL) / 1000000;
	*mpll = pll_get_rate(MPLL) / 1000000;
	*vpll = pll_get_rate(VPLL) / 1000000;
}

static unsigned int pll_of(unsigned int id, unsigned int apll, unsigned int mpll, unsigned int vpll)
{
	switch (id) {
	case APLL:
		return apll;
	case MPLL:
		return mpll;
	case VPLL:
		return vpll;
	}
	return 0;
}

static const char *pll_of_name(unsigned int id)
{
	switch (id) {
	case APLL:
		return "apll";
	case MPLL:
		return "mpll";
	case VPLL:
		return "vpll";
	}
	return "none";
}

static unsigned int cgu_src_mhz(unsigned int reg, unsigned int apllclk, unsigned int mpllclk,
				unsigned int vpllclk)
{
	switch ((reg >> 30) & 3) {
	case 0:
		return apllclk;
	case 1:
		return mpllclk;
	case 2:
		return vpllclk;
	}
	return 0;
}

void dump_clk_tree(void)
{
	unsigned int apllclk;
	unsigned int mpllclk;
	unsigned int vpllclk;
	unsigned int cpccr = cpm_inl(CPM_CPCCR);
	unsigned int ddrcdr = cpm_inl(CPM_DDRCDR);
	unsigned int sfc0cdr = cpm_inl(CPM_SFC0CDR);
	unsigned int ispmcdr = cpm_inl(CPM_ISPMCDR);
	unsigned int ispacdr = cpm_inl(CPM_ISPACDR);
	unsigned int riscvhcdr = cpm_inl(CPM_RISCVHCDR);
	unsigned int tnpucdr = cpm_inl(CPM_TNPUCDR);
	unsigned int h0src;
	unsigned int pclk;

	pll_mhz(&apllclk, &mpllclk, &vpllclk);
	h0src = cpccr_src_mhz(cpccr >> 26, apllclk, mpllclk);
	pclk = h0src / (((cpccr >> 16) & 0xf) + 1);

	printf_debug("[clk] APLL:%uMHz MPLL:%uMHz VPLL:%uMHz\n", apllclk, mpllclk, vpllclk);
	printf_debug("[clk] CCLK:%uMHz L2CLK:%uMHz H0CLK:%uMHz H2CLK:%uMHz PCLK:%uMHz\n",
		     cpccr_src_mhz(cpccr >> 28, apllclk, mpllclk) / ((cpccr & 0xf) + 1),
		     cpccr_src_mhz(cpccr >> 28, apllclk, mpllclk) / (((cpccr >> 4) & 0xf) + 1),
		     h0src / (((cpccr >> 8) & 0xf) + 1),
		     cpccr_src_mhz(cpccr >> 24, apllclk, mpllclk) / (((cpccr >> 12) & 0xf) + 1),
		     pclk);
	printf_debug("[clk] DDR:%uMHz SFC0:%uMHz ISP:%uMHz ISPA:%uMHz RISCV:%uMHz TNPU:%uMHz\n",
		     cpccr_src_mhz(ddrcdr >> 30, apllclk, mpllclk) / ((ddrcdr & 0xf) + 1),
		     cgu_src_mhz(sfc0cdr, apllclk, mpllclk, vpllclk) / (((sfc0cdr & 0xff) + 1) * 4),
		     cgu_src_mhz(ispmcdr, apllclk, mpllclk, vpllclk) / ((ispmcdr & 0xff) + 1),
		     cgu_src_mhz(ispacdr, apllclk, mpllclk, vpllclk) / ((ispacdr & 0xff) + 1),
		     cgu_src_mhz(riscvhcdr, apllclk, mpllclk, vpllclk) / ((riscvhcdr & 0xff) + 1),
		     cgu_src_mhz(tnpucdr, apllclk, mpllclk, vpllclk) / ((tnpucdr & 0xf) + 1));
}

/* div_mul：分频字段之外的固定分频（msc0/msc1 ÷2、sfc0 ÷4）。 */
struct clk_name_row {
	const char *name;
	unsigned char id;
	unsigned char div_mul;
};

static const struct clk_name_row clk_name_tab[] = {
	{"helix", HELIX, 1}, {"macphy", MACPHY, 1}, {"lcd", LCD, 1},   {"i2s", I2S, 1},
	{"msc0", MSC0, 2},   {"msc1", MSC1, 2},     {"sfc0", SFC0, 4}, {"sfc1", SFC1, 1},
	{"pwm", PWM, 1},     {"ssi", SSI, 1},       {"cim", CIM, 1},   {"isp", ISP, 1},
	{"ispa", ISPA, 1},   {"tnpu", TNPU, 1},
};

/* src 传 APLL/MPLL/VPLL 指定源，CLK_SRC_AUTO 时按当前源优先自动挑。 */
void check_clk_src(const char *name, unsigned int mhz, int src)
{
	const struct clk_name_row *row = NULL;
	const struct cgu *cgu;
	unsigned int apll;
	unsigned int mpll;
	unsigned int vpll;
	unsigned int reg;
	unsigned int cur_idx;
	unsigned int cur_id;
	unsigned int cur_div;
	unsigned int cur_mhz;
	unsigned int idx[4] = {4, 4, 4, 4};
	unsigned int new_idx = 4;
	unsigned int new_id = 0;
	unsigned int new_div;
	unsigned int timeout = 150000;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(clk_name_tab); i++) {
		if (!strcmp(clk_name_tab[i].name, name)) {
			row = &clk_name_tab[i];
			break;
		}
	}
	if (!row || !mhz) {
		printf("[clk] %s: no such module or target is 0MHz\n", name);
		return;
	}
	cgu = &cgu_clk_sel[row->id];
	pll_mhz(&apll, &mpll, &vpll);

	reg = cpm_inl(cgu->off);
	cur_idx = (reg >> cgu->sel_bit) & 3;
	cur_id = (signed char)cgu->sel[cur_idx];
	cur_div = ((reg & 0xff) + 1) * row->div_mul;
	cur_mhz = pll_of(cur_id, apll, mpll, vpll) / cur_div;
	if (cur_mhz == mhz)
		return;

	/* 未指定源：当前源排第一，其余按表序。 */
	if (src >= 0) {
		for (i = 0; i < 4; i++) {
			if ((signed char)cgu->sel[i] == src) {
				idx[0] = i;
				break;
			}
		}
	} else {
		unsigned int n = 0;

		idx[n++] = cur_idx;
		for (i = 0; i < 3; i++)
			if (cur_idx != i)
				idx[n++] = i;
	}
	for (i = 0; i < 4; i++) {
		unsigned int id;
		unsigned int rate;

		if (idx[i] > 3)
			continue;
		id = (signed char)cgu->sel[idx[i]];
		rate = pll_of(id, apll, mpll, vpll);
		if (rate && rate % (mhz * row->div_mul) == 0) {
			new_idx = idx[i];
			new_id = id;
			break;
		}
	}
	if (new_idx > 3) {
		printf("[clk] %s: set %uMHz but keep %uMHz(%s/%u)\n", name, mhz, cur_mhz,
		       pll_of_name(cur_id), cur_div);
		return;
	}

	new_div = pll_of(new_id, apll, mpll, vpll) / (mhz * row->div_mul);
	if (!new_div || new_div > 0x100) {
		printf("[clk] %s: div %u out of field\n", name, new_div);
		return;
	}

	reg &= ~((3u << cgu->sel_bit) | (3u << cgu->busy) | 0xffu);
	reg |= (new_idx << cgu->sel_bit) | (1u << cgu->ce) | (new_div - 1);
	if (row->id == TNPU) /* TNPU 总线与工作两个分频字段取同值 */
		reg |= ((new_div - 1) << 4);
	cpm_outl(reg, cgu->off);
	/* MSC1's CDR busy bit is not implemented on the RISC-V view. */
	if (row->id != MSC1) {
		while ((cpm_inl(cgu->off) & (1u << cgu->busy)) && timeout--)
			;
		if (!timeout) {
			printf("[clk] %s busy timeout, cdr=0x%08x\n", name, cpm_inl(cgu->off));
			return;
		}
	}
	printf_debug("[clk] %s:%uMHz(%s/%u) -> %uMHz(%s/%u)\n", name, cur_mhz, pll_of_name(cur_id),
		     cur_div, mhz, pll_of_name(new_id), new_div * row->div_mul);
}

void check_clk(const char *name, unsigned int mhz)
{
	check_clk_src(name, mhz, CLK_SRC_AUTO);
}

void riscv_clk_init(void)
{
	unsigned int apll;
	unsigned int mpll;
	unsigned int vpll;
	unsigned int riscvhcdr;
	unsigned int div;

#ifdef CONFIG_FPGA
	g_riscvClk = 60000000;
	return;
#endif

	riscvhcdr = cpm_inl(CPM_RISCVHCDR);
	div = (riscvhcdr & 0xf) + 1;
	pll_mhz(&apll, &mpll, &vpll);
	switch (riscvhcdr >> 30) {
	case 0:
		g_riscvClk = apll / div * 1000000;
		break;
	case 1:
		g_riscvClk = mpll / div * 1000000;
		break;
	default:
		printf("[clk] riscvhcdr: bad source\n");
		break;
	}
}
