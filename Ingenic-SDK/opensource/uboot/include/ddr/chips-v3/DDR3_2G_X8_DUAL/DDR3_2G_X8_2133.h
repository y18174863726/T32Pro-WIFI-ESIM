/*
 * =====================================================================================
 *
 *       Filename:  DDR3_2G_X8_2133_DUAL.h
 *
 *    Description:
 *        2133MT/s -> 1066MHz
 *
 *        Version:  1.0
 *        Created:  2026-06-30
 *       Revision:  none
 *       Compiler:  gcc
 *
 * =====================================================================================
 */

#ifndef __DDR3_2G_X8_2133_DUAL_H__
#define __DDR3_2G_X8_2133_DUAL_H__

#ifndef CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ
#define CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ (CONFIG_SYS_MEM_FREQ * 2)
#endif

/* PRJ008/PRJ009 X8 single-device addressing is limited to 1Gbit. */
#if defined(CONFIG_PRJ008A) || defined(CONFIG_PRJ009A)
#define DDR3_2G_X8_DUAL_ROW 14
#define DDR3_2G_X8_DUAL_SIZE 256
#else
#define DDR3_2G_X8_DUAL_ROW 15
#define DDR3_2G_X8_DUAL_SIZE 512
#endif

#if ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ >= 300000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ < 330000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 5
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 5
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ >= 330000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 400000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 6
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 5
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ > 400000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 533000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 7
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 6
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ > 533000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 667000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 9
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 7
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ > 667000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 800000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 11
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 8
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ > 800000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 933000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 13
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 9
#elif ((CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ > 933000000) && (CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ <= 1066000000))
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 14
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 10
#else
#warning "Overclocking is risky - use it, but use it wisely and cherish what you have."
#define CONFIG_DDR3_2G_X8_2133_DUAL_CL 14
#define CONFIG_DDR3_2G_X8_2133_DUAL_CWL 10
#endif

static inline void DDR3_2G_X8_2133_DUAL_INIT(void *data)
{
	struct ddr_chip_info *c = (struct ddr_chip_info *)data;

	c->DDR_ROW          = DDR3_2G_X8_DUAL_ROW;
	c->DDR_COL          = 10;
	c->DDR_BANK         = 8;
	c->DDR_BIT          = 8;

	c->DDR_BL           = 8;
	c->DDR_CL           = CONFIG_DDR3_2G_X8_2133_DUAL_CL;
	c->DDR_CWL          = CONFIG_DDR3_2G_X8_2133_DUAL_CWL;

	c->DDR_AL           = 0;

	c->DDR_tRFC         = DDR__ns(160);
	c->DDR_tREFI        = DDR__ns(7800);

	c->DDR_tRAS_max     = 9 * c->DDR_tREFI;
	c->DDR_tRAS_min     = DDR__ns(33);

	c->DDR_tRP          = DDR__ps(13090);
	c->DDR_tRC          = c->DDR_tRAS_min + c->DDR_tRP;

	c->DDR_RL           = CONFIG_DDR3_2G_X8_2133_DUAL_CL;
	c->DDR_WL           = CONFIG_DDR3_2G_X8_2133_DUAL_CWL + c->DDR_AL;

	c->DDR_tRTP         = DDR_SELECT_MAX__tCK_ps(4, 7500);

	c->DDR_tRCD         = DDR__ps(13090);

	c->DDR_tRRD         = DDR_SELECT_MAX__tCK_ps(4, 5000);
	c->DDR_tWR          = DDR__ns(15);
	c->DDR_tMOD         = DDR_SELECT_MAX__tCK_ps(12, 15000);
	c->DDR_tMRD         = DDR__tck(4);
	c->DDR_tWTR         = DDR_SELECT_MAX__tCK_ps(4, 7500);
	c->DDR_tCCD         = DDR__tck(4);
	c->DDR_tFAW         = DDR__ns(25);

	c->DDR_tCKE         = DDR_SELECT_MAX__tCK_ps(3, 5000);
	c->DDR_tCKESR       = c->DDR_tCKE + DDR__tck(1);
	c->DDR_tXP          = DDR_SELECT_MAX__tCK_ps(3, 6000);
	c->DDR_tXPDLL       = DDR_SELECT_MAX__tCK_ps(10, 24000);
	c->DDR_tXPR         = DDR_SELECT_MAX__tCK_ps(5, c->DDR_tRFC + DDR__ns(10));
	c->DDR_tCKSRX       = DDR_SELECT_MAX__tCK_ps(5, 10000);
	c->DDR_tCKSRE       = DDR_SELECT_MAX__tCK_ps(5, 10000);

	c->DDR_tDLLK        = DDR__tck(512); /* tDLLLOCK  DLL locking time */
	c->DDR_tXSDLL       = c->DDR_tDLLK;
	c->DDR_tXS          = DDR_SELECT_MAX__tCK_ps(5, c->DDR_tRFC + DDR__ns(10));
}

#define DDR3_2G_X8_2133_DUAL                      \
	{                                         \
		.name = "DDR3_2G_X8_2133_DUAL",           \
		.tim_v = TIM_DDR3_2G_X8_2133_DUAL,            \
		.type = TYPE_DDR3,                    \
		.freq = CONFIG_DDR3_2G_X8_2133_DUAL_MEM_FREQ, \
		.size = DDR3_2G_X8_DUAL_SIZE,                          \
		.init = DDR3_2G_X8_2133_DUAL_INIT,            \
		.bus_mode = DDRC_FULL_BUS,     \
	},

#endif
