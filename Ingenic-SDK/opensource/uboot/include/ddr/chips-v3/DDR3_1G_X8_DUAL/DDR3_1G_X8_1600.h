/*
 * =====================================================================================
 *
 *       Filename:  DDR3_1G_1600.h
 *
 *    Description:
 *        1600MT/s -> 800MHz
 *
 *        Version:  1.0
 *        Created:  2026-06-30
 *       Revision:  none
 *       Compiler:  gcc
 *
 * =====================================================================================
 */

#ifndef __DDR3_1G_X8_1600_DUAL_H__
#define __DDR3_1G_X8_1600_DUAL_H__

#ifndef CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ
#define CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ (CONFIG_SYS_MEM_FREQ * 2)
#endif

#if (CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ <= 400000000)
#define CONFIG_DDR3_1G_X8_1600_DUAL_CL 6
#define CONFIG_DDR3_1G_X8_1600_DUAL_CWL 5
#elif (CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ <= 533000000)
#define CONFIG_DDR3_1G_X8_1600_DUAL_CL 7
#define CONFIG_DDR3_1G_X8_1600_DUAL_CWL 6
#elif (CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ <= 667000000)
#define CONFIG_DDR3_1G_X8_1600_DUAL_CL 9
#define CONFIG_DDR3_1G_X8_1600_DUAL_CWL 7
#elif (CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ <= 800000000)
#define CONFIG_DDR3_1G_X8_1600_DUAL_CL 11
#define CONFIG_DDR3_1G_X8_1600_DUAL_CWL 8
#else
#warning "Overclocking is risky - use it, but use it wisely and cherish what you have."
#define CONFIG_DDR3_1G_X8_1600_DUAL_CL 11
#define CONFIG_DDR3_1G_X8_1600_DUAL_CWL 8
#endif

static inline void DDR3_1G_X8_1600_DUAL_INIT(void *data)
{
	struct ddr_chip_info *c = (struct ddr_chip_info *)data;

	c->DDR_ROW          = 14;
	c->DDR_COL          = 10;
	c->DDR_BANK         = 8;
	c->DDR_BIT          = 8;         /* The bit width of DDR. */

	c->DDR_BL           = 8;
	c->DDR_CL           = CONFIG_DDR3_1G_X8_1600_DUAL_CL;
	c->DDR_CWL          = CONFIG_DDR3_1G_X8_1600_DUAL_CWL;

	c->DDR_AL           = 0;

	c->DDR_tRFC         = DDR__ns(110);
	c->DDR_tREFI        = DDR__ns(7800);

	c->DDR_tRAS_max     = 9 * c->DDR_tREFI;
	c->DDR_tRAS_min     = DDR__ns(35);

	c->DDR_tRP          = DDR__ps(13750);
	c->DDR_tRC          = c->DDR_tRAS_min + c->DDR_tRP;

	c->DDR_RL           = CONFIG_DDR3_1G_X8_1600_DUAL_CL;
	c->DDR_WL           = CONFIG_DDR3_1G_X8_1600_DUAL_CWL + c->DDR_AL;

	c->DDR_tRTP         = DDR_SELECT_MAX__tCK_ps(4, 7500);

	c->DDR_tRCD         = DDR__ps(13750);

	c->DDR_tRRD         = DDR_SELECT_MAX__tCK_ps(4, 6000);
	c->DDR_tWR          = DDR__ns(15);
	c->DDR_tMOD         = DDR_SELECT_MAX__tCK_ps(12, 15000);
	c->DDR_tMRD         = DDR__tck(4);
	c->DDR_tWTR         = DDR_SELECT_MAX__tCK_ps(4, 7500);
	c->DDR_tCCD         = DDR__tck(4);
	c->DDR_tFAW         = DDR__ns(30);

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

/* 双x8颗粒组成x16 */
#define DDR3_1G_X8_1600_DUAL                          \
	{                                            \
		.name = "DDR3_1G_X8_1600_DUAL",               \
		.tim_v = TIM_DDR3_1G_X8_1600_DUAL,            \
		.type = TYPE_DDR3,                       \
		.freq = CONFIG_DDR3_1G_X8_1600_DUAL_MEM_FREQ, \
		.size = 256,                             \
		.init = DDR3_1G_X8_1600_DUAL_INIT,            \
		.bus_mode = DDRC_FULL_BUS,               \
	},

#endif
