#ifndef __DDR_CHIP_INFO_H__
#define __DDR_CHIP_INFO_H__

#include <ddr/ddrcp_chip_v3/ddrc.h>
#include <ddr/ddrcp_chip_v3/ddrp_inno.h>

#include <ddr/ddr_common.h>

/*
 * ddrc 总线位宽枚举。值对齐 MSTR.data_bus_width:
 *   DDRC_FULL_BUS = 0 -> x16 器件(全总线)
 *   DDRC_HALF_BUS = 1 -> x8  器件(半总线)
 * 与板级选择开关 CONFIG_DDRC_HALF_BUS(#ifdef) 语义独立, 供颗粒表按颗粒携带位宽。
 */
typedef enum {
	DDRC_FULL_BUS = 0,
	DDRC_HALF_BUS = 1,
} DDRC_BUS_MODE;

struct ddr_chip_info {
	char name[32];
	unsigned int tim_v;     /* timing version */
	unsigned int type;	/*lpddr2/lpddr3...*/
	unsigned int size;	/*MBytes*/
	unsigned int freq;	/*ddr frequency.*/
	unsigned int bus_mode;	/*ddrc bus mode: half_bus->x8_device; full_bus->x16_device.*/
    // struct ddrc_reg ddrc_value;
    // struct ddrp_reg ddrp_value;
	void (*init)(void *data);

	unsigned int DDR_BIT;       /* The bit width of DDR. */
	unsigned int DDR_ROW;		/* ROW : 12 to 14 row address for chip0 	*/
	unsigned int DDR_ROW1;		/* ROW1 : 12 to 14 row address for chip1 	*/
	unsigned int DDR_COL;		/* COL :  8 to 10 column address for chip0 	*/
	unsigned int DDR_COL1;		/* COL1 :  8 to 10 column address for chip1 	*/
	unsigned int DDR_BANK;		/* DDR_BANK num */
	unsigned int DDR_BL;		/* LPDDR3 Burst length : 3 - 8 burst, 2 - 4 burst , 4 - 16 burst */
	unsigned int DDR_RL;
	unsigned int DDR_WL;

	unsigned int DDR_tRAS_max;
	unsigned int DDR_tRAS_min;
	unsigned int DDR_tRTP;
	unsigned int DDR_tRP;
	unsigned int DDR_tRCD;
	unsigned int DDR_tRC;
	unsigned int DDR_tRRD;
	unsigned int DDR_tWR;
	unsigned int DDR_tWTR;
	unsigned int DDR_tCCD;
	unsigned int DDR_tFAW;

	unsigned int DDR_tRFC;		/* tRFC: AUTO-REFRESH command period.*/
	unsigned int DDR_tREFI;		/* tREFI: Refresh period: 4096 refresh cycles/64ms , line / 64ms*/
	unsigned int DDR_tCKE;
	unsigned int DDR_tCKESR;
	unsigned int DDR_tXSR;
	unsigned int DDR_tXP;
	unsigned int DDR_tXPR;

	/*DDR3 need.*/
	unsigned int DDR_tXSDLL;
	unsigned int DDR_tMOD;
	unsigned int DDR_tXPDLL;
	unsigned int DDR_tCKSRE;
	unsigned int DDR_CL;
	unsigned int DDR_CWL;
	unsigned int DDR_tAL;
	unsigned int DDR_tCL;
	/*DDR2 need*/
	unsigned int DDR_tRDLAT;
	unsigned int DDR_tWDLAT;
	unsigned int DDR_tRTW;
	unsigned int DDR_tXS;
	unsigned int DDR_tCWL;
	unsigned int DDR_tXSNR;
	unsigned int DDR_tXARD;
	unsigned int DDR_tXARDS;
	unsigned int DDR_tXSRD;
	unsigned int DDR_tMRD;


	unsigned int DDR_AL;
	unsigned int DDR_tCKSRX;
	unsigned int DDR_tDLLK;

	/* LPDDR3 need */
	unsigned int DDR_tDQSCK_min;	/* tDQSCK: QS output access from ck_t/ck_c.*/
	unsigned int DDR_tDQSCK_max;	/* tDQSCKMAX: MAX DQS output access from ck_t/ck_c.*/
	unsigned int DDR_tMRW;		/* tMRD: Mode Register Delay . max(14nS, 10nCK ) */
};

// struct ddr_chip_info *chip;

/* ddr_params_creator.c */
// struct ddr_creator_ops{
// 	int type;
// 	void (*ddr3_init_timing)(struct ddrc_reg *ddrc_reg, struct ddr_chip_info *p);

// };
#endif
