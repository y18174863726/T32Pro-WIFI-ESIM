/*
 * =====================================================================================
 *
 *       Filename:  DDR2_256M_667.h
 *
 *    Description:  ESMT DDR2 SDRAM, 4M x 16 Bit x 4 Banks (256Mbit / 32MByte)
 *                  Timing referenced from datasheet M14D2561616A(2S) Rev.1.1,
 *                  speed grade -1.5BG2S : 667MHz, DDR2-1333 (9-10-10).
 *
 *        Version:  1.0
 *       Compiler:  gcc
 *
 * =====================================================================================
 */

#ifndef __DDR2_256M_667_H__
#define __DDR2_256M_667_H__


#ifndef CONFIG_DDR2_256M_667_MEM_FREQ
#define CONFIG_DDR2_256M_667_MEM_FREQ (CONFIG_SYS_MEM_FREQ * 2)
#endif

/*
 * CAS Latency per M14D2561616A(2S) ordering table:
 *   -2.5BG2S : 400MHz  DDR2-800  (5-5-5)  -> CL 5
 *   -1.8BG2S : 533MHz  DDR2-1066 (7-7-7)  -> CL 7
 *   -1.6BG2S : 600MHz  DDR2-1200 (9-9-9)  -> CL 9
 *   -1.5BG2S : 667MHz  DDR2-1333 (9-10-10)-> CL 9
 */
#if (CONFIG_DDR2_256M_667_MEM_FREQ <= 400000000)
#define CONFIG_DDR2_256M_667_CL 5
#elif (CONFIG_DDR2_256M_667_MEM_FREQ <= 533000000)
#define CONFIG_DDR2_256M_667_CL 7
#else
#define CONFIG_DDR2_256M_667_CL 9
#endif


static inline void DDR2_256M_667_init(void *data)
{
	struct ddr_chip_info *c = (struct ddr_chip_info *)data;

	c->DDR_ROW          = 13;         /* Row address    A0~A12 */
	c->DDR_COL          = 9;          /* Column address A0~A8  */
	c->DDR_BANK         = 4;          /* Quad bank operation   */
	c->DDR_BIT          = 16;         /* The bit width of DDR. */

	c->DDR_BL           = 8;
	c->DDR_AL           = 0;
	c->DDR_CL           = CONFIG_DDR2_256M_667_CL;
	c->DDR_RL           = CONFIG_DDR2_256M_667_CL + c->DDR_AL;
	c->DDR_WL           = c->DDR_RL - 1;
	c->DDR_CWL          = c->DDR_RL - 1;

	c->DDR_tRFC         = DDR__ns(90);      /* tRFC  : 90 ns  */
	c->DDR_tREFI        = DDR__ns(7800);    /* tREFI : 1.95 us (KGD 16ms refresh / 8K cycle) */

	c->DDR_tRAS_max     = DDR__ns(70000);   /* tRAS max : 70K ns */
	c->DDR_tRAS_min     = DDR__ns(45);      /* tRAS min : 45 ns  */

	c->DDR_tRP          = DDR__ns(15);      /* tRP   : 15 ns */
	c->DDR_tRC          = DDR__ps(58125);   /* tRC   : 58.125 ns (same bank) */

	c->DDR_tRTP         = DDR_SELECT_MAX__tCK_ps(2, 7500);  /* tRTP : max(2tCK, 7.5ns) */

	c->DDR_tRCD         = DDR__ns(15);      /* tRCD  : 15 ns */

	c->DDR_tRRD         = DDR__ns(10);      /* tRRD  : 10 ns */
	c->DDR_tWR          = DDR__ns(15);      /* tWR   : 15 ns */
	c->DDR_tMRD         = DDR__tck(5);      /* tMRD  : 5 tCK (-1.5 grade) */
	c->DDR_tWTR         = DDR_SELECT_MAX__tCK_ps(2, 7500);  /* tWTR : max(2tCK, 7.5ns), note 19 */
	c->DDR_tCCD         = DDR__tck(2);      /* tCCD  : 2 tCK */
	c->DDR_tFAW         = DDR__ns(50);

	c->DDR_tCKE         = DDR__tck(5);      /* tCKE  : 5 tCK (-1.5 grade) */
	c->DDR_tXP          = DDR__tck(5);      /* tXP   : 5 tCK (-1.5 grade) */

	/* Exit Self Refresh to Read command */
	c->DDR_tXSRD        = DDR__tck(200);    /* tXSRD : 200 tCK */

	/* Exit Self Refresh to non-Read command */
	c->DDR_tXSNR        = (c->DDR_tRFC + DDR__ns(10));  /* tXSNR : tRFC + 10 ns */

	/* Exit active power down to Read command */
	c->DDR_tXARD        = DDR__tck(5);              /* tXARD  : 5 tCK (-1.5 grade) */
	/* Exit active power down to Read command(slow exit, lower power) */
	c->DDR_tXARDS       = DDR__tck(10) - c->DDR_AL; /* tXARDS : (10 - AL) tCK */
}

#define DDR2_256M_667                              \
	{                                               \
		.name = "DDR2_256M_667",                   \
		.tim_v = KGD_DDR2_256_667,             \
		.type = TYPE_DDR2,                                \
		.freq = CONFIG_DDR2_256M_667_MEM_FREQ,     \
		.size = 32,                                 \
		.init = DDR2_256M_667_init,                \
		.bus_mode = DDRC_FULL_BUS,      \
	}

#endif
