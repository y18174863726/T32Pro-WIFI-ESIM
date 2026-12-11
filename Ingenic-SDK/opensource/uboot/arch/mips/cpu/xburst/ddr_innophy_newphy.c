/*
 * DDR driver for Synopsys DWC DDR PHY.
 * Used by Jz4775, JZ4780...
 *
 * Copyright (C) 2013 Ingenic Semiconductor Co.,Ltd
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

#include <config.h>
#include <common.h>
#include <ddr/ddr_common.h>
#include <ddr/ddrc.h>
// #include <generated/ddr_reg_values.h>

#include <asm/io.h>
#include <asm/arch/clk.h>
#include <asm/arch/cpm.h>
#include <asm/ddr_dwc.h>
#define CONFIG_DWC_DEBUG 1
//#define CONFIG_TRAINING_DEBUG
#include "ddr_debug.h"

#if (CONFIG_DDR_CS1 == 1)
#ifndef DDR_ROW1
#error "please define DDR_ROW1"
#endif /* DDR_ROW1 */
#ifndef DDR_COL1
#error "please define DDR_COL1"
#endif /* DDR_COL1 */
#endif /* CONFIG_DDR_CS1 */

DECLARE_GLOBAL_DATA_PTR;
extern unsigned int sdram_size(int cs, struct ddr_params *p);

unsigned int tREFI = 0, tRFC = 0;
unsigned int CL = 10, CWL = 8;
//#define TIMG_TEST
#define DDR_FREQ 40000000
#ifdef CONFIG_FPGA
#define GATING_TRAINING
#endif

#define sys_ddr_writel(addr,value)	writel((value), addr)
#define sys_ddr_readl(addr)		    readl(addr)
#define SET_INNOPHY_REG(A, B)           SET_INNOPHY_REG2(A,B)
#define GET_INNOPHY_REG2(ADDR,A,B)					\
	({												\
		int data = 0;								\
		data = *(volatile unsigned int *)(ADDR);	\
		printf("phy %x is %x\n",ADDR, data);				\
	 })

#define GET_INNOPHY_REG(A)           GET_INNOPHY_REG2(A)
#define BNE_INNOPHY_REG(A, B)       BNE_INNOPHY_REG2(A, B)
#define STR(x) #x

#define SET_INNOPHY_REG2(ADDR,A,B,DATA)				\
	({												\
	 unsigned int value = 0, off = 0;				\
	 if(DATA < (2 << (A - B)))						\
	 {												\
	 value = readl(ADDR);							\
	 off = (1 << (A - B + 1)) - 1;					\
	 value &= ~(off << B);							\
	 value |= DATA << B;							\
	 writel(value, ADDR);							\
	 }else{											\
	 printf("data is err!, addr is %x, data is %x\n",ADDR, DATA);						\
	 }												\
	 })

#if 0
#define SET_INNOPHY_REG2(ADDR,A,B,DATA)	           \
({ int __res,__res1,__res2;                        \
__asm__ __volatile__(                              \
".set\t    push                             \n\t"  \
".set\t    reorder                          \n\t"  \
"  la  \t%0,"STR(ADDR)"                     \n\t"  \
"  lw  \t%1, 0(%0)                          \n\t"  \
"  not \t%1, %1                             \n\t"  \
"  li  \t%2, 0xffffffff                     \n\t"  \
"  sll \t%2, %2, ("STR(A)"-"STR(B)"+1)      \n\t"  \
"  not \t%2, %2                             \n\t"  \
"  sll \t%2, %2, "STR(B)"                   \n\t"  \
"  or  \t%1, %1, %2                         \n\t"  \
"  not \t%1, %1                             \n\t"  \
"  li  \t%2, ("STR(DATA)" << "STR(B)")      \n\t"  \
"  or  \t%1, %1, %2                         \n\t"  \
"  sw  \t%1, 0(%0)                          \n\t"  \
".set\t    pop                              \n\t"  \
: "=r" (__res),"=r"(__res1),"=r"(__res2));         \
   __res;})
#endif

#define BNE_INNOPHY_REG2(ADDR, A, B,DATA)          \
({ int __res,__res1,__res2;                        \
__asm__ __volatile__(                              \
".set\t    push                             \n\t"  \
".set\t    reorder                          \n\t"  \
" la  \t%1,"STR(ADDR)"                      \n\t"  \
" 1:                                        \n\t"  \
"  lw  \t%0, 0(%1)                          \n\t"  \
"  li  \t%2,(0xffffffff>>(31-"STR(A)"))     \n\t"  \
"  and \t%0,%0,%2                           \n\t"  \
"  srl \t%0,%0,"STR(B)"                     \n\t"  \
"  li  \t%2, "STR(DATA)"                    \n\t"  \
"  bne \t%2, %0,1b                          \n\t"  \
"  nop \t                                   \n\t"  \
".set\t    pop                              \n\t"  \
: "=r" (__res),"=r"(__res1),"=r"(__res2));         \
   __res;})

union ddrp_calib {
	/** raw register data */
	unsigned int d32;
	/** register bits */
	struct {
		unsigned delay:3;
		unsigned ophsel:3;
		unsigned sdlltap:5;
		unsigned reserved21:21;
	} calib;                    /* calib delay/bypass al/ah */
};

unsigned int __ps_per_tck = (1000000000 / (DDR_FREQ / 1000));
int ps_to_cycle(int ps)
{
	return ps / __ps_per_tck;
}
int cycle_to_ps(int cycle)
{
	return cycle * __ps_per_tck;
}
#ifdef GATING_TRAINING
#if 1
soft_phy_calibration_l(void)
{
	int dq0 = 0x0;
	int i, n, m = 0, delay = 0x10;
	unsigned int dq_value[0xff];
	unsigned int val = 0, addr = 0xa0100000;

	for(dq0 = 0; dq0 < 0xff; dq0 += delay)
	{
		SET_INNOPHY_REG(reg_a_l_cs0_dq0_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq1_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq2_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq3_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq4_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq5_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq6_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_l_cs0_dq7_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
		mdelay(1);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
		mdelay(1);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);

		for(i = 0; i < 0xff; i ++) {
			val = 0;
			for(n = 0; n < 4; n++ ) {
				val |= i <<(n * 8);
				val &= 0x00ff00ff;
			}
			*(volatile unsigned int *)(addr + i * 4) = val;
			val &= 0x00ff00ff;
			if((*(volatile unsigned int *)(addr + i * 4) & 0x00ff00ff)!= val) {
				//printf("AL fail! dq is %d\n", dq0);
				//GET_INNOPHY_REG(reg_a_l_cs0_dq0_invdelayselrx);
				//GET_INNOPHY_REG(reg_a_l_cs0_dq4_invdelayselrx);
				break;
			}
		}
		if(i == 0xff) {
			dq_value[m] = dq0;
			//printf("AL pass! dq is 0x%x\n", dq0);
			m++;
		}

	}
	if(!m) {
		//debug("AL calib bypass fail\n");
		//printf("AL calib bypass fail\n");
		return ;
	}

	m /= 2;
	SET_INNOPHY_REG(reg_a_l_cs0_dq0_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq1_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq2_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq3_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq4_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq5_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq6_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_l_cs0_dq7_invdelayselrx, dq_value[m]);
	training_debug("*****tyu AL dq is 0x%x\n", dq_value[m]);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
}

soft_phy_calibration_h(void)
{
	int dq0 = 0x0;
	int i, n, m = 0, delay = 0x10;
	unsigned int dq_value[0xff];
	unsigned int val = 0, addr = 0xa0100000;

	for(dq0 = 0; dq0 < 0xff; dq0 += delay)
	{
		SET_INNOPHY_REG(reg_a_h_cs0_dq0_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq1_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq2_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq3_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq4_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq5_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq6_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_a_h_cs0_dq7_invdelayselrx, dq0);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
		mdelay(1);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
		mdelay(1);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);

		mdelay(1);
		for(i = 0; i < 0xff; i ++) {
			val = 0;
			for(n = 1; n < 4; n++ ) {
				val |= i <<(n * 8);
				val &= 0xff00ff00;
			}
			*(volatile unsigned int *)(addr + i * 4) = val;
			val &= 0xff00ff00;
			if((*(volatile unsigned int *)(addr + i * 4) & 0xff00ff00)!= val) {
				//printf("AH fail! dq is %d\n", dq0);
				//GET_INNOPHY_REG(reg_a_h_cs0_dq0_invdelayselrx);
				//GET_INNOPHY_REG(reg_a_h_cs0_dq4_invdelayselrx);
				break;
			}
		}
		if(i == 0xff) {
			dq_value[m] = dq0;
			m++;
			//printf("AH pass! dq is 0x%x\n", dq0);
		}

	}
	if(!m) {
		//debug("AH calib bypass fail\n");
		//printf("AH calib bypass fail\n");
		return ;
	}
	m /= 2;
	SET_INNOPHY_REG(reg_a_h_cs0_dq0_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq1_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq2_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq3_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq4_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq5_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq6_invdelayselrx, dq_value[m]);
	SET_INNOPHY_REG(reg_a_h_cs0_dq7_invdelayselrx, dq_value[m]);
	training_debug("*****tyu AH dq is 0x%x\n", dq_value[m]);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
	mdelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
}
#endif

soft_phy_calibration(void)
{
	int delay_bp_l = 0, ophsel_bp_l = 0, sdlltap_bp_l = 0;
	int delay_bp_h = 0, ophsel_bp_h = 0, sdlltap_bp_h = 0;
	int dm = 0, dqs = 0, dqsb = 0;
	int dq0 = 0, dq1 = 0, dq2 = 0, dq3 = 0, dq4 = 0, dq5 = 0, dq6 = 0, dq7 = 0;
	int i, n, m = 0, delay = 0x20;
	unsigned int val = 0, addr = 0xa0100000;
	union ddrp_calib calib_val[8 * 32];
	printf("!!! soft_phy_calibration\n");
	SET_INNOPHY_REG(reg_calib_bypass, 0x1);

	for(delay_bp_l = 1; delay_bp_l < 3; delay_bp_l++){
		SET_INNOPHY_REG(reg_a_l_rxmen0_delay_bp, delay_bp_l);
		for(ophsel_bp_l = 0; ophsel_bp_l < 8; ophsel_bp_l++) {
			SET_INNOPHY_REG(reg_a_l_rxmen0_ophsel_bp, ophsel_bp_l);
			for(sdlltap_bp_l = 0; sdlltap_bp_l < 32; sdlltap_bp_l++) {
				SET_INNOPHY_REG(reg_a_l_rxmen0_sdlltap_bp, sdlltap_bp_l);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x1);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
#if 1
				soft_phy_calibration_l();
				mdelay(10);
				for(i = 0; i < 0xff; i ++) {
					val = 0;
					for(n = 0; n < 4; n++ ) {
						val |= i <<(n * 8);
						val &= 0x00ff00ff;
					}
					*(volatile unsigned int *)(addr + i * 4) = val;
					val &= 0x00ff00ff;
					if((*(volatile unsigned int *)(addr + i * 4) & 0x00ff00ff)!= val) {
						//printf(" AL fail VALUE 0x%x  sVALUE 0x%x error \n", val ,(*(volatile unsigned int *)(addr + i * 4)));
						break;
					}
				}
				if(i == 0xff) {
					calib_val[m].calib.delay = delay_bp_l;
					calib_val[m].calib.ophsel = ophsel_bp_l;
					calib_val[m].calib.sdlltap = sdlltap_bp_l;
					m++;
					training_debug("*************** AL ok delay %x, ophsel %x, sdlltap %x\n", delay_bp_l, ophsel_bp_l, sdlltap_bp_l);
				}
#endif
			}
		}
	}

	if(!m) {
		debug("AL calib bypass fail\n");
		printf("AL calib bypass fail\n");
		return ;
	}
	m /= 2;
	delay_bp_l = calib_val[m].calib.delay;
	ophsel_bp_l = calib_val[m].calib.ophsel;
	sdlltap_bp_l = calib_val[m].calib.sdlltap;
	SET_INNOPHY_REG(reg_a_l_rxmen0_delay_bp, delay_bp_l);
	SET_INNOPHY_REG(reg_a_l_rxmen0_ophsel_bp, ophsel_bp_l);
	SET_INNOPHY_REG(reg_a_l_rxmen0_sdlltap_bp, sdlltap_bp_l);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x1);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
	printf("tyu*************** AL ok delay %x, ophsel %x, sdlltap %x\n", delay_bp_l, ophsel_bp_l, sdlltap_bp_l);
	m = 0;
	for(delay_bp_h = 1; delay_bp_h < 3; delay_bp_h++){
		SET_INNOPHY_REG(reg_a_h_rxmen0_delay_bp, delay_bp_h);
		for(ophsel_bp_h = 0; ophsel_bp_h < 8; ophsel_bp_h++) {
			SET_INNOPHY_REG(reg_a_h_rxmen0_ophsel_bp, ophsel_bp_h);
			for(sdlltap_bp_h = 0; sdlltap_bp_h < 32; sdlltap_bp_h++) {
				SET_INNOPHY_REG(reg_a_h_rxmen0_sdlltap_bp, sdlltap_bp_h);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x1);
				mdelay(1);
				SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
#if 1
				soft_phy_calibration_h();
				mdelay(10);
				for(i = 0; i < 0xff; i ++) {
					val = 0;
					for(n = 1; n < 4; n++ ) {
						val |= i <<(n * 8);
						val &= 0xff00ff00;
					}
					*(volatile unsigned int *)(addr + i * 4) = val;
					val &= 0xff00ff00;
					if((*(volatile unsigned int *)(addr + i * 4) & 0xff00ff00)!= val) {
						//printf(" AH fail VALUE 0x%x  sVALUE 0x%x error \n", val ,(*(volatile unsigned int *)(addr + i * 4) >> 8));
						break;
					}
				}
				if(i == 0xff) {
					calib_val[m].calib.delay = delay_bp_h;
					calib_val[m].calib.ophsel = ophsel_bp_h;
					calib_val[m].calib.sdlltap = sdlltap_bp_h;
					m++;
					training_debug("*************** AH ok delay %x, ophsel %x, sdlltap %x\n", delay_bp_h, ophsel_bp_h, sdlltap_bp_h);
				}
#endif
			}
		}
	}
	if(!m) {
		debug("AH calib bypass fail\n");
		printf("AH calib bypass fail\n");
		return ;
	}
	m /= 2;
	delay_bp_h = calib_val[m].calib.delay;
	ophsel_bp_h = calib_val[m].calib.ophsel;
	sdlltap_bp_h = calib_val[m].calib.sdlltap;
	SET_INNOPHY_REG(reg_a_h_rxmen0_delay_bp, delay_bp_h);
	SET_INNOPHY_REG(reg_a_h_rxmen0_ophsel_bp, ophsel_bp_h);
	SET_INNOPHY_REG(reg_a_h_rxmen0_sdlltap_bp, sdlltap_bp_h);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x1);
	mdelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
	printf("tyu*************** AH ok delay %x, ophsel %x, sdlltap %x\n", delay_bp_h, ophsel_bp_h, sdlltap_bp_h);
	soft_phy_calibration_l();
	soft_phy_calibration_h();
	printf("!!! soft_phy_calibration end\n");
}
#endif
static int get_max_value(unsigned int min_time, unsigned int max_time)
{
	unsigned int max_value = 0;
	max_value = MAX(min_time, max_time);
	max_value = ps_to_cycle(max_value);
	if(!max_value)
		max_value = 1;
	return max_value;
}
static int get_min_value(unsigned int min_time, unsigned int max_time)
{
	unsigned int min_value = 0;
	min_value = MIN(min_time, max_time);
	min_value = ps_to_cycle(min_value);
	if(!min_value)
		min_value = 1;
	return min_value;
}
static void ddrc_init_ddr3(void)
{
    int data=0;
    unsigned int tRAS_min = 0, tRAS_max = 0, tFAW = 0, wr2pre = 0, tWL = 0, tWR = 0, BL =0;
	unsigned int tRC = 0, tRTP = 0, rd2pre = 0, tXP = 0;
	unsigned int tRL = 0, rd2wr = 0, tWTR = 0, wr2rd = 0;
	unsigned int tMRD = 0, tMOD = 0;
	unsigned int tRCD = 0, tCCD = 0, tRRD = 0, tRP = 0;
	unsigned int tCKSRX = 0, tCKSRE = 0, tCKE = 0, tCKESR = 0;
	unsigned int tDLLLOCK = 0, tXSDLL = 0, tXS = 0;
	sys_ddr_writel(SWCTLSTATIC, 0x1);
    sys_ddr_writel(SWCTL,0x0);
    /* burst:8; DDR3 */
	sys_ddr_writel(MSTR, 0x00040001);
    sys_ddr_writel(INIT1, 0x00000);
    /* CKE time */
	sys_ddr_writel(INIT0, 0x30003);
    /* MR0: BL=0,RBT=0,CL=10,TM=0,DLL=1,WR=12,PPD=1; MR1:0*/
	if(CL == 10)
		sys_ddr_writel(INIT3, 0x1d600000);
	if(CL == 7)
		sys_ddr_writel(INIT3, 0x1d300000);
    /* MR2: CWL=8, MR3: 0*/
	if(CWL == 8)
		sys_ddr_writel(INIT4, 0x00180000);
	if(CWL == 5)
		sys_ddr_writel(INIT4, 0x00000000);
	//dwc_debug("DDR3 DDRC address map....\n");
    /* ROW 15, COL 10, bank 3 */
#ifdef CONFIG_FPGA
//	sys_ddr_writel(ADDRMAP1, 0x181818);
//  sys_ddr_writel(ADDRMAP2, 0x0);
//  sys_ddr_writel(ADDRMAP3, 0x0);
//  sys_ddr_writel(ADDRMAP4, 0x1f1f);
//  sys_ddr_writel(ADDRMAP5, 0x04040404);
//  sys_ddr_writel(ADDRMAP6, 0x04040404);

	sys_ddr_writel(ADDRMAP1, 0x00161616);
	sys_ddr_writel(ADDRMAP2, 0x00000000);
	sys_ddr_writel(ADDRMAP3, 0x00000000);
	sys_ddr_writel(ADDRMAP4, 0x00001f1f);
	sys_ddr_writel(ADDRMAP5, 0x04040404);
	sys_ddr_writel(ADDRMAP6, 0x0f0f0404);
#else
	sys_ddr_writel(ADDRMAP1, 0x151515);
    sys_ddr_writel(ADDRMAP2, 0x0);
    sys_ddr_writel(ADDRMAP3, 0x0);
    sys_ddr_writel(ADDRMAP4, 0x1f1f);
    sys_ddr_writel(ADDRMAP5, 0x04040404);
    sys_ddr_writel(ADDRMAP6, 0x0f0f0f04);
#endif
    //dwc_debug("DDR3 DDRC timing cfg....\n");
#ifdef TIMG_TEST
	tRAS_max = get_max_value(36000, cycle_to_ps(9)) / 1024 + 1;
	tRAS_min = get_min_value(36000, cycle_to_ps(9)) / 2 + 1;
	tFAW = get_max_value(35000, 36000) / 2 + 1;
	tWL = CWL; //CWL + AL
	BL = 8;
	tWR = 12;
	wr2pre = (tWL + (BL / 2) + tWR) / 2;
	printf("CL %d, CWL %d, WL %d, BL %d, WR %d\n", CL, CWL, tWL, BL, tWR);
	printf("wr2pre %d, faw %d, ras_max %d, ras_min %d\n", wr2pre, tFAW, tRAS_max, tRAS_min);
	sys_ddr_writel(DRAMTMG0, wr2pre << 24 | tFAW << 16 | tRAS_max << 8 | tRAS_min);

	tRC = get_max_value(50000, cycle_to_ps(1)) / 2 +1;
	tRTP = get_max_value(75000, cycle_to_ps(4));
	rd2pre = 0 + MAX(tRTP, 4) / 2; //AL + tRTP
	tXP = get_max_value(60000, cycle_to_ps(3)) / 2 + 1;
	printf("rc %d, rtp %d, rd2pre %d, xp %d\n", tRC, tRTP, rd2pre, tXP);
	sys_ddr_writel(DRAMTMG1, tXP << 16 | rd2pre << 8 | tRC);

	tRL = CL + 0; //tCL + tAL
	rd2wr = (tRL + (BL / 2) + 2 - tWL) / 2 + 1;
	tWTR = get_max_value(75000, cycle_to_ps(4));
	wr2rd = (CWL + (BL / 2) + tWTR) / 2 + 1;
	printf("RL %d, rd2wr %d, WTR %d, wr2rd %d\n", tRL, rd2wr, tWTR, wr2rd);
	sys_ddr_writel(DRAMTMG2, rd2wr << 8 | wr2rd);

	tMRD = 4 / 2;
	tMOD = get_max_value(15000, cycle_to_ps(12)) / 2;
	printf("tMRD %d, tMOD %d\n", tMRD, tMOD);
	sys_ddr_writel(DRAMTMG3, tMRD << 12 | tMOD);

	tRCD = get_max_value(14000, cycle_to_ps(1));
	tCCD = 4 / 2;
	tRRD = get_max_value(75000, cycle_to_ps(4));
	tRP = get_max_value(14000, cycle_to_ps(1)) + 1;
	printf("tRCD %d, tCCD %d, tRRD %d, tRP %d\n", tRCD, tCCD, tRRD, tRP);
	sys_ddr_writel(DRAMTMG4, tRCD << 24 | tCCD << 16 | tRRD << 8 | tRP);

	tCKSRX = get_max_value(10000, cycle_to_ps(5)) / 2 + 1;
	tCKSRE = get_max_value(10000, cycle_to_ps(5)) / 2 + 1;
	tCKE = get_max_value(5000, cycle_to_ps(3)) / 2 + 1;
	tCKESR = tCKE + 1;
	printf("tCKSRX %d, tCKSRE %d, tCKESR %d, tCKE %d\n", tCKSRX, tCKSRE, tCKESR, tCKE);
	sys_ddr_writel(DRAMTMG5, tCKSRX << 24 | tCKSRE << 16 | tCKESR << 8 | tCKE);

	tDLLLOCK = 512 / 2;
	tXSDLL = tDLLLOCK / 32;
	tXS = (get_max_value(170000, cycle_to_ps(5)) / 32) + 1;
	printf("tXSDLL %d, tXS %d\n", tXSDLL, tXS);
	sys_ddr_writel(DRAMTMG8, tXSDLL << 8 | tXS);
#else
	sys_ddr_writel(DRAMTMG0, 0x0c101b0e);//--twtp=WL+BL/2+TWR(15ns)|
	//sys_ddr_writel(DRAMTMG0, 0x0e101b0e);//--twtp=WL+BL/2+TWR(15ns)|
	sys_ddr_writel(DRAMTMG1, 0x20213);
    sys_ddr_writel(DRAMTMG2, 0x0000070b);
    sys_ddr_writel(DRAMTMG3, 0x00002006);
    sys_ddr_writel(DRAMTMG4, 0x05020205);
    sys_ddr_writel(DRAMTMG5, 0x04040302);
    sys_ddr_writel(DRAMTMG8, 0x00000802);
#endif
    sys_ddr_writel(DFITMG0, 0x06030002);
    sys_ddr_writel(DFITMG1, 0x00080307);
    sys_ddr_writel(DFIUPD0, 0x80400003);
	//SET_INNOPHY_REG2(RFSHCTL0, 2, 2, 1);

	/*REFI 7800*1000 /__ps_per_tck / 2 */
	/*RFC 160*1000 /__ps_per_tck / 2 */
#ifdef CONFIG_FPGA
#ifdef TIMG_TEST
	tREFI = get_max_value(7800000, cycle_to_ps(1)) / 32 + 1;
	tRFC = get_max_value(160000, cycle_to_ps(1));
	printf("tREFI %d, tRFC %d\n", tREFI, tRFC);
	sys_ddr_writel(RFSHTMG, 0 << 31 |  tREFI << 16 | tRFC << 0);
#else
	//sys_ddr_writel(RFSHTMG, 0 << 31 |  10 << 16 | 6 << 0);
	sys_ddr_writel(RFSHTMG, 0 << 31 |  48 << 16 | 22 << 0);
#endif
#else
	sys_ddr_writel(RFSHTMG, 0 << 31 | 97 << 16 | 44 << 0);
#endif
	sys_ddr_writel(RFSHCTL3, 1 << 1 | 0 << 0);

    data=sys_ddr_readl(SCHED);
    data&=(~(1<<2));
    sys_ddr_writel(SCHED,data);
}

static void ddrp_init_ddr3(unsigned int ddrc_reset){
    int data=0;
    //dwc_debug("INNO PHY DDR3 DFI start...\n");
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
    //dwc_debug("------------------------PHY INITIAL START------------------------------.\n");
    //dwc_debug("---------------------PHY BASIC CONFIG START----------------------------.\n");
    //Configure the DQ WIDTH, DQ32 para3[3:0] = 4'b1111, DQ16 para3[3:0] = 4'b0011
    SET_INNOPHY_REG(reg_channel_en, 0x3);
    //dwc_debug("-----------------SET CWL OF PHY------------------\n");
    //para3[7:0], Configure the CWL = 8h'07 at frequency point0
	SET_INNOPHY_REG(CWL_FRE_OP0, CWL);
    //dwc_debug("---------------SET CWL OF PHY END----------------\n");
    //dwc_debug("-----------------SET CL OF PHY-------------------\n");
    //para3[7:0], Configure the CL = 8h'07 at frequency point0
	SET_INNOPHY_REG(CL_FRE_OP0, CL);
    //dwc_debug("-----------------SET AL OF PHY-------------------\n");
    //para3[7:0], Configure the AL = 8h'05 at frequency point0
    SET_INNOPHY_REG(AL_FRE_OP0, 0x0);
#ifdef CONFIG_FPGA
#ifdef TIMG_TEST
	tREFI = get_max_value(7800000, cycle_to_ps(1));
	tRFC = get_max_value(160000, cycle_to_ps(1));
	printf("phy tREFI %d, tRFC %d\n", tREFI, tRFC);
	SET_INNOPHY_REG(reg_phy_trfc, tRFC);
    SET_INNOPHY_REG(reg_phy_trefi, 0x500);
#else
	SET_INNOPHY_REG(reg_phy_trfc, 1);
    SET_INNOPHY_REG(reg_phy_trefi, 0x488);
	//SET_INNOPHY_REG(reg_phy_trfc, 1);
    //SET_INNOPHY_REG(reg_phy_trefi, 0x488);
#endif
#else
	SET_INNOPHY_REG(reg_phy_trfc, 0x2c);
    SET_INNOPHY_REG(reg_phy_trefi, 0xc30);
#endif
    //CHOOSE MEM TYPE, para3[2:0], DDR2 = 3'b000, LPDDR2 = 3'b001, DDR3=3'b010, LPDDR3=3'b011, DDR4=3'b100, LPDDR4=3'b101
    SET_INNOPHY_REG(mem_select_t, 0x2);
    //system_rstn = 1;
    //dwc_debug("INNO PHY DDR3 DFI start...\n");

	ddrc_reset &= ~(0x10); /* ddrc reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);
	data=sys_ddr_readl(DFIMISC);
    data|=0x20;
    sys_ddr_writel(DFIMISC,data);
    dwc_debug("wait_dfi_init_complete:\n");
    while(1){
       data=sys_ddr_readl(DFISTAT);
       data&=0x1;
       if(data !=0){
           break;
       }
    }
    dwc_debug("INNO PHY DDR3 DFI complete...\n");
    data=sys_ddr_readl(DFIMISC);
    data&=~(1<<5);
    sys_ddr_writel(DFIMISC,data);
}
static void ddrc_init_ddr2(void)
{
    int data=0;
    sys_ddr_writel(SWCTLSTATIC, 0x1);
    sys_ddr_writel(SWCTL,0x0);
    sys_ddr_writel(MSTR, 4 << 16 | 0 << 12);
    sys_ddr_writel(INIT1, 0xf << 0);
    sys_ddr_writel(INIT0, 2 << 16 | 41 << 0);
    sys_ddr_writel(INIT3, 0x1b630004);
    sys_ddr_writel(INIT4, 0x00000000);
    //dwc_debug("DDR3 DDRC address map....\n");
    sys_ddr_writel(ADDRMAP1, 22 << 16 | 22 << 8 | 22 << 0);
    sys_ddr_writel(ADDRMAP2, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP3, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP4, 31 << 8 | 31 << 0);
    sys_ddr_writel(ADDRMAP5, 4 << 24 | 4 << 16 | 4 << 8 | 4 << 0);
    sys_ddr_writel(ADDRMAP6, 15 << 24 | 15 << 16 | 4 << 8 | 4 << 0);
    //dwc_debug("DDR3 DDRC timing cfg....\n");
    sys_ddr_writel(DRAMTMG0, 8 << 24 | 7 << 16 | 13 << 8 | 9 << 0);//--twtp=WL+BL/2+TWR(15ns)|
    sys_ddr_writel(DRAMTMG1, 1 << 16 | 4 << 8 | 12 << 0);
    sys_ddr_writel(DRAMTMG2, 5 << 24 | 6 << 16 | 4 << 8 | 7 << 0);
    sys_ddr_writel(DRAMTMG3, 1 << 12);
    sys_ddr_writel(DRAMTMG4, 6 << 24 | 1 << 16 | 2 << 8 | 4 << 0);
    sys_ddr_writel(DRAMTMG5, 1 << 24 | 1 << 16 | 2 << 8 | 2 << 0);
    sys_ddr_writel(DRAMTMG8, 0x00000802);
    sys_ddr_writel(DFITMG0, 6 << 24 | 1 << 16 | 0 << 8 | 1 << 0);

	sys_ddr_writel(DFITMG1, 0 << 24 | 8 << 16 | 3 << 8 | 7 << 0);
	sys_ddr_writel(DFIUPD0, 1 << 31 | 0x40 << 16 | 3 << 0);
	//SET_INNOPHY_REG2(RFSHCTL0, 2, 2, 1);
	sys_ddr_writel(RFSHTMG, 0 << 31 | 48 << 16 | 40 << 0);
	sys_ddr_writel(RFSHCTL3, 1 << 1 | 0 << 0);

	sys_ddr_writel(ODTCFG, 6 << 24 | 1 << 16 | 6 << 8 | 2 << 2);
	data=sys_ddr_readl(SCHED);
	data&=(~(1<<2));
	sys_ddr_writel(SCHED,data);
}

static void ddrp_init_ddr2(unsigned int ddrc_reset){
	int data=0;
	//dwc_debug("INNO PHY DDR3 DFI start...\n");
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
	//dwc_debug("------------------------PHY INITIAL START------------------------------.\n");
	//dwc_debug("---------------------PHY BASIC CONFIG START----------------------------.\n");
	//Configure the DQ WIDTH, DQ32 para3[3:0] = 4'b1111, DQ16 para3[3:0] = 4'b0011
	SET_INNOPHY_REG(reg_channel_en, 0x3);
	//dwc_debug("-----------------SET CWL OF PHY------------------\n");
	//para3[7:0], Configure the CWL = 8h'07 at frequency point0
	SET_INNOPHY_REG(CWL_FRE_OP0, 0x5);
	//dwc_debug("---------------SET CWL OF PHY END----------------\n");
	//dwc_debug("-----------------SET CL OF PHY-------------------\n");
	//para3[7:0], Configure the CL = 8h'07 at frequency point0
	SET_INNOPHY_REG(CL_FRE_OP0, 0x6);
	//dwc_debug("-----------------SET AL OF PHY-------------------\n");
	//para3[7:0], Configure the AL = 8h'05 at frequency point0
	SET_INNOPHY_REG(AL_FRE_OP0, 0x0);
	SET_INNOPHY_REG(reg_phy_trfc, 40);
	SET_INNOPHY_REG(reg_phy_trefi, 0x618);
	//CHOOSE MEM TYPE, para3[2:0], DDR2 = 3'b000, LPDDR2 = 3'b001, DDR3=3'b010, LPDDR3=3'b011, DDR4=3'b100, LPDDR4=3'b101
	SET_INNOPHY_REG(mem_select_t, 0x0);
	//system_rstn = 1;
	SET_INNOPHY_REG(reg_a_l_rxen_lp4, 0x0);
	SET_INNOPHY_REG(reg_a_h_rxen_lp4, 0x0);
	//dwc_debug("INNO PHY DDR3 DFI start...\n");

	ddrc_reset &= ~(0x10); /* ddrc reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);
	data=sys_ddr_readl(DFIMISC);
	data|=0x20;
	sys_ddr_writel(DFIMISC,data);
	dwc_debug("wait_dfi_init_complete:\n");
	while(1){
		data=sys_ddr_readl(DFISTAT);
		data&=0x1;
		if(data !=0){
			break;
		}
	}
	dwc_debug("INNO PHY DDR3 DFI complete...\n");
	data=sys_ddr_readl(DFIMISC);
	data&=~(1<<5);
	sys_ddr_writel(DFIMISC,data);
}
static void ddrc_init_lpddr2(void)
{
    int data=0;
    sys_ddr_writel(SWCTLSTATIC, 0x1);
    sys_ddr_writel(SWCTL,0x0);
    sys_ddr_writel(MSTR, 4 << 16 | 0 << 12 | 1 << 2);

    sys_ddr_writel(INIT2, 32 << 8);
    sys_ddr_writel(INIT3, 0x00430004);
    sys_ddr_writel(INIT4, 0x00020000);
	sys_ddr_writel(INIT5, 32 << 16 | 9 << 0);
    //dwc_debug("DDR3 DDRC address map....\n");
    sys_ddr_writel(ADDRMAP1, 21 << 16 | 21 << 8 | 21 << 0);
    sys_ddr_writel(ADDRMAP2, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP3, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP4, 31 << 8 | 31 << 0);
    sys_ddr_writel(ADDRMAP5, 4 << 24 | 4 << 16 | 4 << 8 | 4 << 0);
    sys_ddr_writel(ADDRMAP6, 15 << 24 | 15 << 16 | 15 << 8 | 4 << 0);
    //dwc_debug("DDR3 DDRC timing cfg....\n");
    sys_ddr_writel(DRAMTMG0, 13 << 24 | 10 << 16 | 13 << 8 | 9 << 0);//--twtp=WL+BL/2+TWR(15ns)|
    sys_ddr_writel(DRAMTMG1, 2 << 16 | 3 << 8 | 12 << 0);
    sys_ddr_writel(DRAMTMG2, 3 << 24 | 6 << 16 | 4 << 8 | 6 << 0);
    sys_ddr_writel(DRAMTMG3, 3 << 20);
    sys_ddr_writel(DRAMTMG4, 5 << 24 | 1 << 16 | 2 << 8 | 5 << 0);
    sys_ddr_writel(DRAMTMG5, 1 << 24 | 1 << 16 | 3 << 8 | 3 << 0);
    sys_ddr_writel(DRAMTMG6, 1 << 24 | 1 << 16 | 3 << 0);
	sys_ddr_writel(DRAMTMG7, 1 << 8 | 1 << 0);
    sys_ddr_writel(DRAMTMG14, 28 << 0);
    sys_ddr_writel(DFITMG0, 6 << 24 | 2 << 16 | 0 << 8 | 0 << 0);

    sys_ddr_writel(DFITMG1, 8 << 16 | 3 << 8 | 7 << 0);
    sys_ddr_writel(DFIUPD0, 1 << 31 | 0x40 << 16 | 3 << 0);
	//SET_INNOPHY_REG2(RFSHCTL0, 2, 2, 1);
	sys_ddr_writel(RFSHTMG, 0 << 31 | 48 << 16 | 26 << 0);
	sys_ddr_writel(RFSHCTL3, 1 << 1 | 0 << 0);

    data=sys_ddr_readl(SCHED);
    data&=(~(1<<2));
    sys_ddr_writel(SCHED,data);
}

static void ddrp_init_lpddr2(unsigned int ddrc_reset){
    int data=0;
    //dwc_debug("INNO PHY DDR3 DFI start...\n");
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
    //dwc_debug("------------------------PHY INITIAL START------------------------------.\n");
    //dwc_debug("---------------------PHY BASIC CONFIG START----------------------------.\n");
    //Configure the DQ WIDTH, DQ32 para3[3:0] = 4'b1111, DQ16 para3[3:0] = 4'b0011
    SET_INNOPHY_REG(reg_channel_en, 0x3);
    //dwc_debug("-----------------SET CWL OF PHY------------------\n");
    //para3[7:0], Configure the CWL = 8h'07 at frequency point0
    SET_INNOPHY_REG(CWL_FRE_OP0, 0x3);
    //dwc_debug("---------------SET CWL OF PHY END----------------\n");
    //dwc_debug("-----------------SET CL OF PHY-------------------\n");
    //para3[7:0], Configure the CL = 8h'07 at frequency point0
    SET_INNOPHY_REG(CL_FRE_OP0, 0x6);
    //dwc_debug("-----------------SET AL OF PHY-------------------\n");
    //para3[7:0], Configure the AL = 8h'05 at frequency point0
    SET_INNOPHY_REG(AL_FRE_OP0, 0x0);
    SET_INNOPHY_REG(reg_phy_trfc, 0x23c);
    SET_INNOPHY_REG(reg_phy_trefi, 0x618);
    //CHOOSE MEM TYPE, para3[2:0], DDR2 = 3'b000, LPDDR2 = 3'b001, DDR3=3'b010, LPDDR3=3'b011, DDR4=3'b100, LPDDR4=3'b101
    SET_INNOPHY_REG(mem_select_t, 0x1);
    //system_rstn = 1;
	SET_INNOPHY_REG(reg_a_l_rxen_lp4, 0x0);
	SET_INNOPHY_REG(reg_a_h_rxen_lp4, 0x0);
    //dwc_debug("INNO PHY DDR3 DFI start...\n");

	ddrc_reset &= ~(0x10); /* ddrc reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);
	data=sys_ddr_readl(DFIMISC);
    data|=0x20;
    sys_ddr_writel(DFIMISC,data);
    dwc_debug("wait_dfi_init_complete:\n");
    while(1){
       data=sys_ddr_readl(DFISTAT);
       data&=0x1;
       if(data !=0){
           break;
       }
    }
    dwc_debug("INNO PHY DDR3 DFI complete...\n");
    data=sys_ddr_readl(DFIMISC);
    data&=~(1<<5);
    sys_ddr_writel(DFIMISC,data);
}

static void ddrc_init_lpddr3(void)
{
    int data=0;
    sys_ddr_writel(SWCTLSTATIC, 0x1);
    sys_ddr_writel(SWCTL,0x0);
    sys_ddr_writel(MSTR, 4 << 16 | 0 << 12 | 1 << 3);

    sys_ddr_writel(INIT3, 0x0043000a);
    sys_ddr_writel(INIT4, 0x00020000);
	sys_ddr_writel(INIT5, 32 << 16 | 9 << 0);
    //dwc_debug("DDR3 DDRC address map....\n");
    sys_ddr_writel(ADDRMAP1, 24 << 16 | 24 << 8 | 24 << 0);
    sys_ddr_writel(ADDRMAP2, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP3, 0 << 24 | 0 << 16 | 0 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP4, 31 << 8 | 0 << 0);
    sys_ddr_writel(ADDRMAP5, 5 << 24 | 5 << 16 | 5 << 8 | 5 << 0);
    sys_ddr_writel(ADDRMAP6, 15 << 24 | 5 << 16 | 5 << 8 | 5 << 0);
    //dwc_debug("DDR3 DDRC timing cfg....\n");
    sys_ddr_writel(DRAMTMG0, 12 << 24 | 20 << 16 | 25 << 8 | 18 << 0);//--twtp=WL+BL/2+TWR(15ns)|
    sys_ddr_writel(DRAMTMG1, 3 << 16 | 4 << 8 | 30 << 0);
    sys_ddr_writel(DRAMTMG2, 3 << 24 | 6 << 16 | 8 << 8 | 10 << 0);
    sys_ddr_writel(DRAMTMG3, 5 << 20 | 10 << 12);
    sys_ddr_writel(DRAMTMG4, 11 << 24 | 2 << 16 | 4 << 8 | 13 << 0);
    sys_ddr_writel(DRAMTMG5, 1 << 24 | 1 << 16 | 6 << 8 | 6 << 0);
    sys_ddr_writel(DRAMTMG6, 1 << 24 | 1 << 16 | 4 << 0);
	sys_ddr_writel(DRAMTMG7, 1 << 8 | 1 << 0);
    sys_ddr_writel(DRAMTMG14, 88 << 0);
    sys_ddr_writel(DFITMG0, 6 << 24 | 5 << 16 | 0 << 8 | 2 << 0);

    sys_ddr_writel(DFITMG1, 8 << 16 | 3 << 8 | 7 << 0);
    sys_ddr_writel(DFIUPD0, 1 << 31 | 0x40 << 16 | 3 << 0);
	//SET_INNOPHY_REG2(RFSHCTL0, 2, 2, 1);
	sys_ddr_writel(RFSHTMG, 0 << 31 | 48 << 16 | 84 << 0);
	sys_ddr_writel(RFSHCTL3, 1 << 1 | 0 << 0);
	sys_ddr_writel(ODTCFG, 10 << 24 | 2 << 16 | 10 << 8 | 9 << 2);

    data=sys_ddr_readl(SCHED);
    data&=(~(1<<2));
    sys_ddr_writel(SCHED,data);
}

static void ddrp_init_lpddr3(unsigned int ddrc_reset){
    int data=0;
    //dwc_debug("INNO PHY DDR3 DFI start...\n");
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
    //dwc_debug("------------------------PHY INITIAL START------------------------------.\n");
    //dwc_debug("---------------------PHY BASIC CONFIG START----------------------------.\n");
    //Configure the DQ WIDTH, DQ32 para3[3:0] = 4'b1111, DQ16 para3[3:0] = 4'b0011
    SET_INNOPHY_REG(reg_channel_en, 0x3);
    //dwc_debug("-----------------SET CWL OF PHY------------------\n");
    //para3[7:0], Configure the CWL = 8h'07 at frequency point0
    SET_INNOPHY_REG(CWL_FRE_OP0, 0x6);
    //dwc_debug("---------------SET CWL OF PHY END----------------\n");
    //dwc_debug("-----------------SET CL OF PHY-------------------\n");
    //para3[7:0], Configure the CL = 8h'07 at frequency point0
    SET_INNOPHY_REG(CL_FRE_OP0, 0xc);
    //dwc_debug("-----------------SET AL OF PHY-------------------\n");
    //para3[7:0], Configure the AL = 8h'05 at frequency point0
    SET_INNOPHY_REG(AL_FRE_OP0, 0x0);
    SET_INNOPHY_REG(reg_phy_trfc, 0x163);
    SET_INNOPHY_REG(reg_phy_trefi, 0xc30);
    //CHOOSE MEM TYPE, para3[2:0], DDR2 = 3'b000, LPDDR2 = 3'b001, DDR3=3'b010, LPDDR3=3'b011, DDR4=3'b100, LPDDR4=3'b101
    SET_INNOPHY_REG(mem_select_t, 0x3);
	SET_INNOPHY_REG(reg_wrtrain_odt_keep, 0xf);
    //system_rstn = 1;
	SET_INNOPHY_REG(reg_a_l_rxen_lp4, 0x0);
	SET_INNOPHY_REG(reg_a_h_rxen_lp4, 0x0);
	SET_INNOPHY_REG(reg_dq_invalid_value, 0x1);
    //dwc_debug("INNO PHY DDR3 DFI start...\n");

	ddrc_reset &= ~(0x10); /* ddrc reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);
	data=sys_ddr_readl(DFIMISC);
    data|=0x20;
    sys_ddr_writel(DFIMISC,data);
    dwc_debug("wait_dfi_init_complete:\n");
    while(1){
       data=sys_ddr_readl(DFISTAT);
       data&=0x1;
       if(data !=0){
           break;
       }
    }
    dwc_debug("INNO PHY DDR3 DFI complete...\n");
    data=sys_ddr_readl(DFIMISC);
    data&=~(1<<5);
    sys_ddr_writel(DFIMISC,data);
}

static void ddrp_trining()
{
	unsigned int stat = 0;
	sys_ddr_writel(PCTRL0,0x1);
    sys_ddr_writel(PCTRL1,0x1);
    sys_ddr_writel(PCTRL2,0x1);
    sys_ddr_writel(PCTRL3,0x1);
    sys_ddr_writel(PCTRL4,0x1);
    sys_ddr_writel(PCTRL5,0x1);
    sys_ddr_writel(PCTRL6,0x1);

	SET_INNOPHY_REG(reg_dq_wr_train_auto, 0x0);
#ifndef CONFIG_FPGA
#if defined(CONFIG_DDR_TYPE_DDR2) || defined(CONFIG_DDR_TYPE_LPDDR2)
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x1);
	SET_INNOPHY_REG(reg_a_l_cs0_dm_invdelayselrx, 0x0);
	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, 0x1f);
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, 0x1f);
	SET_INNOPHY_REG(reg_a_h_cs0_dm_invdelayselrx, 0x0);
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, 0x1f);
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, 0x1f);
	SET_INNOPHY_REG(reg_rdtrain_cs_sel, 0x0);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
#endif

	stat = sys_ddr_readl(STAT);
	while(!(stat & 0x1))
	{
		stat = sys_ddr_readl(STAT);
	}
#if defined(CONFIG_DDR_TYPE_DDR3) || defined(CONFIG_DDR_TYPE_LPDDR3)
	/* write_leveling */
	SET_INNOPHY_REG(reg_wlcs_sel, 0x2);
#ifdef CONFIG_DDR_TYPE_DDR3
	SET_INNOPHY_REG(reg_wl_loadmode, 0x4000);
#else
	SET_INNOPHY_REG(reg_wl_loadmode, 0xa);
#endif
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
    SET_INNOPHY_REG(reg_wl_enable, 0x1);
	dwc_debug("wait_write_leveling_done:\n");
    BNE_INNOPHY_REG(wl_done_byte, 0x3);
	dwc_debug("wait_write_leveling2_done:\n");
    BNE_INNOPHY_REG(reg_wl_end, 0x1);
    SET_INNOPHY_REG(reg_wl_enable, 0x0);
    SET_INNOPHY_REG(reg_wlcs_sel, 0x0);
#endif
#endif
	//The related registers hold default value
#if 1
	/* dqs_gating（calibration） */
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
    SET_INNOPHY_REG(reg_calcs_sel, 0x2);
    SET_INNOPHY_REG(reg_start_calib, 0x1);

    dwc_debug("wait_dqs_gating_done1:\n");
    BNE_INNOPHY_REG(calib_end,0x1);

    dwc_debug("wait_dqs_gating_done2:\n");
    BNE_INNOPHY_REG(calib_done_byte, 0x3);

    SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);
    SET_INNOPHY_REG(reg_start_calib, 0x0);
    SET_INNOPHY_REG(reg_calcs_sel, 0x0);
	GET_INNOPHY_REG(reg_a_l_cycsel);
	GET_INNOPHY_REG(reg_a_h_cycsel);
#ifdef CONFIG_FPGA
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x1);
	SET_INNOPHY_REG(reg_rx_lock_code_bp_en, 0x1);
	SET_INNOPHY_REG(reg_rx_lock_code_bp_value, 0xff);
	soft_phy_calibration();
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
#endif
#else
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x1);
	SET_INNOPHY_REG(reg_rx_lock_code_bp_en, 0x1);
	SET_INNOPHY_REG(reg_rx_lock_code_bp_value, 0xff);
	soft_phy_calibration();
    SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
#endif

#ifndef CONFIG_FPGA
#if defined(CONFIG_DDR_TYPE_DDR3) || defined(CONFIG_DDR_TYPE_LPDDR3)
	/* read_training */
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
    SET_INNOPHY_REG(reg_rdtrain_cs_sel, 0x2);
    SET_INNOPHY_REG(reg_a_l_rd_train_dqs_default, 0x1f);
    SET_INNOPHY_REG(reg_a_h_rd_train_dqs_default, 0x1f);
    SET_INNOPHY_REG(reg_dq_rd_train_en, 0x1);
    dwc_debug("wait_read_training_done:   \n");
    BNE_INNOPHY_REG(train_true_done, 0x1);

    SET_INNOPHY_REG(reg_dq_rd_train_en, 0x0);
    SET_INNOPHY_REG(reg_rd_train_dqs_range_bypass, 0x0);
    SET_INNOPHY_REG(reg_rdtrain_cs_sel, 0x0);
    SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);
#endif
#endif
#ifndef CONFIG_FPGA
#if defined(CONFIG_DDR_TYPE_DDR3) || defined(CONFIG_DDR_TYPE_LPDDR3)
    /* write_training */
	SET_INNOPHY_REG(reg_wrtrain_check_data_value_random_gen, 0x1);
    SET_INNOPHY_REG(reg_wrtrain_cs_sel, 0x2);
    SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
    SET_INNOPHY_REG(reg_wr_train_dqs_default_bypass, 0x0);
    SET_INNOPHY_REG(reg_dq_wr_train_auto, 0x1);
    SET_INNOPHY_REG(reg_dq_wr_train_en, 0x1);
    dwc_debug("wait_write_training_done1:\n");
    BNE_INNOPHY_REG(train_step1_delay_done, 0x1);

    dwc_debug("wait_write_training_done2:\n");
    BNE_INNOPHY_REG(train_all_step_done, 0x1);

    SET_INNOPHY_REG(reg_dq_wr_train_en, 0x0);
    SET_INNOPHY_REG(reg_wr_train_dqs_default_bypass, 0x0);
    SET_INNOPHY_REG(reg_wrtrain_cs_sel, 0x0);
    SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);
#endif
#endif
}

/* DDR sdram init */
void sdram_init(void)
{
	unsigned int ddrc_reset = 0;
	dwc_debug("sdram init Begin   \n");
#ifdef CONFIG_DDR4_PHY_INIT
	printf("DDR4 ...\n");
	return ;
#endif

#ifndef CONFIG_FPGA
	clk_set_rate(DDR, gd->arch.gi->ddrfreq);
#endif
	ddrc_reset = readl(CPM_BASE + CPM_SRBC0);
	ddrc_reset |= 0x18; /* bit3/4 apb reset;ddrc reset*/
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
#ifndef CONFIG_FPGA
	SET_INNOPHY_REG2((IO_BASE+0x20), 19, 19, 0);
	SET_INNOPHY_REG2((IO_BASE+0x20), 28, 28, 0);
	SET_INNOPHY_REG2((IO_BASE+0x28), 3, 3, 0);
	SET_INNOPHY_REG2((IO_BASE+0x28), 11, 11, 0);
#endif
	udelay(500);
	ddrc_reset &= ~(0x8);/* apb reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);


#ifdef CONFIG_DDR_TYPE_DDR3
	ddrc_init_ddr3();
	ddrp_init_ddr3(ddrc_reset);
#endif
#ifdef CONFIG_DDR_TYPE_DDR2
	ddrc_init_ddr2();
	ddrp_init_ddr2(ddrc_reset);
#endif
#ifdef CONFIG_DDR_TYPE_LPDDR3
	ddrc_init_lpddr3();
	ddrp_init_lpddr3(ddrc_reset);
#endif
#ifdef CONFIG_DDR_TYPE_LPDDR2
	ddrc_init_lpddr2();
	ddrp_init_lpddr2(ddrc_reset);
#endif
	ddrp_trining();
#ifndef CONFIG_FPGA
	SET_INNOPHY_REG2((IO_BASE+0x20), 19, 19, 1);
	SET_INNOPHY_REG2((IO_BASE+0x20), 28, 28, 1);
	SET_INNOPHY_REG2((IO_BASE+0x28), 3, 3, 1);
	SET_INNOPHY_REG2((IO_BASE+0x28), 11, 11, 1);
#endif
	sys_ddr_writel(SWCTLSTATIC, 0x0);
    sys_ddr_writel(SWCTL,0x1);
	dwc_debug("sdram init Finished\n");
}
phys_size_t initdram(int board_type)
{
	return 0x10000000; /* 256M */
}
