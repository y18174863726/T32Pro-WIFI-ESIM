/*
 * T33 pll configuration
 *
 * Copyright (c) 2017 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <ykli@ingenic.cn>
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

// #define DEBUG
#include <config.h>
#include <common.h>
#include <asm/io.h>
#include <asm/errno.h>
#include <asm/arch/cpm.h>
#include <asm/arch/clk.h>
#include <asm/ddr_innophy.h>

DECLARE_GLOBAL_DATA_PTR;

#define JZ_AHB_MAX_HZ 200000000

struct pll_cfg {
	unsigned apll_freq;
	unsigned mpll_freq;
	unsigned vpll_freq;
	unsigned cdiv;
	unsigned l2div;
	unsigned h0div;
	unsigned h2div;
	unsigned pdiv;
} pll_cfg;

#ifdef CONFIG_DDR_PARAMS_STRUCT
#define SEL_SRC		0X2
#define SEL_CPLL	((CONFIG_CPU_SEL_PLL == APLL) ? 0x1 : 0x2)
#define SEL_H0CLK	((CONFIG_DDR_SEL_PLL == APLL) ? 0x1 : 0x2)
#define SEL_H2CLK	SEL_H0CLK

#define CPCCR_CFG	\
	 (((SEL_SRC & 3) << 30)                \
	 | ((SEL_CPLL & 3) << 28)                \
	 | ((SEL_H0CLK & 3) << 26)                 \
	 | ((SEL_H2CLK & 3) << 24)                 \
	 | (((pll_cfg.pdiv - 1) & 0xf) << 16)       \
	 | (((pll_cfg.h2div - 1) & 0xf) << 12)         \
	 | (((pll_cfg.h0div - 1) & 0xf) << 8)          \
	 | (((pll_cfg.l2div - 1) & 0xf) << 4)          \
	 | (((pll_cfg.cdiv - 1) & 0xf) << 0))
#else
/**
 * Board CPCCR configure.
 * CONFIG_SYS_CPCCR_SEL should be define in [board].h
 */
#define CPCCR_CFG CONFIG_SYS_CPCCR_SEL
#endif

#if defined(CONFIG_DDR_PARAMS_STRUCT)
static unsigned int get_pllreg_value(unsigned int pll)
{
#define PLL_MIN_M 16
#define PLL_MAX_M 4095
#define PLL_MIN_N 1
#define PLL_MAX_N 63
#define PLL_MIN_OD1 2
#define PLL_MAX_OD1 7
#define PLL_MIN_FVCO 1250
#define PLL_MAX_FVCO 5000
#define PLL_DIVISOR 24
	unsigned int count = 0;
	const unsigned int od0 = 1;
	unsigned int m, n, od1;
	unsigned int numerator;
	unsigned int fvco, actual_pll;

	pll /= 1000000; // 单位转换成MHz

	for (od1 = PLL_MIN_OD1; od1 <= PLL_MAX_OD1; od1++)
	{
		for (n = PLL_MIN_N; n <= PLL_MAX_N; n++)
		{
			numerator = pll * n * od1 * od0;
			if (numerator % PLL_DIVISOR != 0)
			{
				continue;
			}

			m = (unsigned int)(numerator / PLL_DIVISOR);

			if (m < PLL_MIN_M || m > PLL_MAX_M)
			{
				continue;
			}

			fvco = (24 * m) / n;
			if ((24 * m) % n != 0 || fvco < PLL_MIN_FVCO || fvco > PLL_MAX_FVCO)
			{
				continue;
			}

			actual_pll = fvco / (od1 * od0);
			if (actual_pll != pll)
			{
				continue;
			}

			count++;

			debug("count %d  | m %d  | n %d  | od1 %d  | od0 %d  | fvco %d  | actual_pll %d\n",
				   count, m, n, od1, od0, fvco, actual_pll);
			return ((m << 20) | (n << 14) | (od1 << 11) | (od0 << 8));
		}
	}

	printf("Pll(m n od1 od0) No valid combinations found that meet all constraints!\n");
	return 0;

}

static int calc_pll_and_div(void)
{
	/*
	 * PLL自动初始化：
	 * 根据CONFIG_CPU_SEL_PLL和CONFIG_DDR_SEL_PLL选择CPU和DDR的时钟源，
	 * 自动计算APLL/MPLL频率及总线分频系数。
	 * 1. CPU选APLL，DDR选MPLL → APLL由cpufreq算，MPLL由ddrfreq算
	 * 2. CPU选MPLL，DDR选APLL → 交换，MPLL由cpufreq算，APLL由ddrfreq算
	 * 3. CPU和DDR都选MPLL → DDR优先算MPLL（上限1066MHz），APLL默认1000M
	 * 4. CPU和DDR都选APLL → DDR优先算APLL（上限1066MHz），MPLL默认1000M
	 */
#define SEL_MAP(cpu, ddr) (((cpu) << 16) | ((ddr) & 0xffff))
#define PLL_DEFAULT_FREQ    1000000000    /* 默认PLL频率 1000MHz */
#define PLL_MAX_FREQ        1600000000    /* PLL上限 1600MHz（总线分频系数上限16） */
#define SHARED_PLL_MAX_FREQ 1000000000    /* 共享PLL时，DDR频率上限 1000MHz */

	unsigned int ddr_div;       /* DDR分频系数 */
	unsigned ddr_pll_freq;


	switch (SEL_MAP(CONFIG_CPU_SEL_PLL, CONFIG_DDR_SEL_PLL))
	{
		case SEL_MAP(APLL, MPLL):
			/* CPU用APLL，DDR用MPLL */

			ddr_div = PLL_MAX_FREQ / gd->arch.gi->ddrfreq;

			pll_cfg.apll_freq = gd->arch.gi->cpufreq;
			pll_cfg.mpll_freq = ddr_div * gd->arch.gi->ddrfreq;
			break;

		case SEL_MAP(MPLL, APLL):
			ddr_div = PLL_MAX_FREQ / gd->arch.gi->ddrfreq;

			pll_cfg.mpll_freq = gd->arch.gi->cpufreq;
			pll_cfg.apll_freq = ddr_div * gd->arch.gi->ddrfreq;
			break;

		case SEL_MAP(MPLL, MPLL):
			/* CPU和DDR都用MPLL，以DDR为主计算MPLL */
			ddr_div = SHARED_PLL_MAX_FREQ / gd->arch.gi->ddrfreq;

			pll_cfg.mpll_freq = ddr_div * gd->arch.gi->ddrfreq;
			pll_cfg.apll_freq = PLL_DEFAULT_FREQ;
			break;

		case SEL_MAP(APLL, APLL):
			/* CPU和DDR都用APLL，以DDR为主计算APLL（与上面交换） */
			ddr_div = SHARED_PLL_MAX_FREQ / gd->arch.gi->ddrfreq;

			pll_cfg.apll_freq = ddr_div * gd->arch.gi->ddrfreq;
			pll_cfg.mpll_freq = PLL_DEFAULT_FREQ;
			break;

		default:
			printf("ERROR: unsupported PLL selection: CPU_SEL=%d, DDR_SEL=%d\n",
				CONFIG_CPU_SEL_PLL, CONFIG_DDR_SEL_PLL);
			return -1;
	}


	/* 根据DDR时钟源PLL计算cdiv/l2div和总线分频 */
	pll_cfg.cdiv = pll_cfg.apll_freq / gd->arch.gi->cpufreq;
	if (pll_cfg.cdiv == 0)
		pll_cfg.cdiv = 1;
	pll_cfg.l2div = DIV_L2;

	/* 总线分频基于DDR时钟源PLL */
	ddr_pll_freq = (CONFIG_DDR_SEL_PLL == APLL) ? pll_cfg.apll_freq : pll_cfg.mpll_freq;
	pll_cfg.h0div = ddr_pll_freq / JZ_AHB_MAX_HZ + ((ddr_pll_freq % JZ_AHB_MAX_HZ) ? 1 : 0);
	pll_cfg.h2div = pll_cfg.h0div;
	pll_cfg.pdiv = pll_cfg.h0div * 2;

	if (gd->arch.gi->soc.xburst.PRJ007 || gd->arch.gi->soc.xburst.PRJ009 ||
	    gd->arch.gi->soc.xburst.PRJ010)
		pll_cfg.vpll_freq = CONFIG_SYS_VPLL_FREQ > 0 ? CONFIG_SYS_VPLL_FREQ : 0;

#undef SHARED_PLL_MAX_FREQ
#undef PLL_MAX_FREQ
#undef PLL_DEFAULT_FREQ
#undef SEL_MAP

	return 0;
}

#else
static int calc_pll_and_div()
{
	pll_cfg.apll_freq = CONFIG_SYS_APLL_MNOD;
	pll_cfg.mpll_freq = CONFIG_SYS_MPLL_MNOD;
	if (gd->arch.gi->soc.xburst.PRJ007 || gd->arch.gi->soc.xburst.PRJ009 ||
	    gd->arch.gi->soc.xburst.PRJ010)
		pll_cfg.vpll_freq = CONFIG_SYS_VPLL_MNOD;

	return 0;
}
#endif


static void pll_set(int pll,u_int32_t freq, u_int32_t reg)
{
	cpm_cpxpcr_t cppcr;

#ifdef CONFIG_DDR_PARAMS_STRUCT
	cppcr.d32 = get_pllreg_value(freq);
#else
	cppcr.d32 = freq;
#endif

	if((gd->arch.gi->soc.xburst.PRJ009 || gd->arch.gi->soc.xburst.PRJ010) &&
	   reg == CPM_CPMPCR)
	{
		cppcr.b.PLLOD0 = (cppcr.b.PLLOD0) ? (cppcr.b.PLLOD0 - 1) : 0;
		cppcr.b.PLLOD1 = (cppcr.b.PLLOD1) ? (cppcr.b.PLLOD1 - 1) : 0;
	}

	cpm_outl(cppcr.d32 | (0x1 << 0), reg);
	while(!(cpm_inl(reg) & (0x1 << 3)));
}


static int freq_correcting(void)
{
	if (!gd->arch.gi->cpufreq && !gd->arch.gi->ddrfreq) {
		error("cpufreq = %d and ddrfreq = %d can not be zero, check board config\n",
				gd->arch.gi->cpufreq,gd->arch.gi->ddrfreq);
		asm volatile ("wait\n\t");
		return -1;
	}

	return calc_pll_and_div();
}


static void riscvhcdr_init(void)
{
	// while((cpm_inl(CPM_RISCVHCDR) & (0x1 << 28))); // 正常情况下这个时间点，riscv cpm busy应该为 0，所以不用等待 riscv busy
	if((cpm_inl(CPM_RISCVHCDR) & (0x1 << 28)))
		printf("riscv cpm busy!!!!\n"); //以防万一，加个打印；如果busy的话可能需要加上wait riscv busy动作
	cpm_outl(0x1 | (0x1 << 29), CPM_RISCVHCDR); // 配置riscv cpm默认2分频
}

/*
 *bit 20 :22  使能分频值的写功能
 *
 * */
static void cpccr_init(void)
{
	unsigned int cpccr;

	/* change div 改变低24位 改变 分频值 */
	cpccr = (cpm_inl(CPM_CPCCR) & (0xff << 24))
		| (CPCCR_CFG & ~(0xff << 24))
		| (7 << 20);
	cpm_outl(cpccr,CPM_CPCCR);
	while(cpm_inl(CPM_CPCSR) & 0x7);

	/* change sel 改变高8位 选择时钟源 */
	cpccr = (CPCCR_CFG & (0xff << 24)) | (cpm_inl(CPM_CPCCR) & ~(0xff << 24));
	cpm_outl(cpccr,CPM_CPCCR);
	debug("cppcr 0x%x\n",cpm_inl(CPM_CPCCR));
}

int pll_init(void)
{
	if (gd->arch.gi->soc.xburst.PRJ008 || gd->arch.gi->soc.xburst.PRJ009 ||
	    gd->arch.gi->soc.xburst.PRJ010)
		riscvhcdr_init();
	debug("riscvhcdr_init %x\n", readl(0xb000009c));

	freq_correcting();
#ifdef CONFIG_SPL_PARAMS_FIXER
	/* Switch SCLKA to EXCLK, and switch CPU/H0/H2 to SCLKA.
	 * 防止变频导致总线超频卡死
	 */
	cpm_outl((cpm_inl(CPM_CPCCR) & ~(0xff << 24)) | (0x55 << 24), CPM_CPCCR);
#endif

	pll_set(APLL, pll_cfg.apll_freq, CPM_CPAPCR);
	pll_set(MPLL, pll_cfg.mpll_freq, CPM_CPMPCR);
	if (gd->arch.gi->soc.xburst.PRJ007 || gd->arch.gi->soc.xburst.PRJ009 ||
	    gd->arch.gi->soc.xburst.PRJ010)
		pll_set(VPLL, pll_cfg.vpll_freq, CPM_CPVPCR);

	cpccr_init();

	{
		printf("apll_freq = %d \nmpll_freq = %d\n",clk_get_rate(APLL),clk_get_rate(MPLL));
		if (gd->arch.gi->soc.xburst.PRJ007 || gd->arch.gi->soc.xburst.PRJ009 ||
		    gd->arch.gi->soc.xburst.PRJ010)
			printf("vpll_freq = %d\n", clk_get_rate(VPLL));
		printf("\n");
	}

	return 0;
}
