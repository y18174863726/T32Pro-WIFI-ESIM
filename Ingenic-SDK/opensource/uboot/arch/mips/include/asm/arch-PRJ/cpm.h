/*
 * T21  cpm definitions
 *
 * Copyright (c) 2017 Ingenic Semiconductor Co.,Ltd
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

#ifndef __CPM_H__
#define __CPM_H__
#include <asm/arch/base.h>
/**********CGU registers Configuration*****/
#define CPM_CPCCR       (0x00)
#define CPM_CPPCR       (0x0c)
#define CPM_CPAPCR      (0x10)
#define CPM_CPMPCR      (0x14)
#define CPM_CPVPCR      (0xe0)
#define CPM_CPAPACR     (0x18)
#define CPM_CPMPACR     (0x1c)
#define CPM_CPVPACR     (0xe4)

#define CPM_DDRCDR      (0x2c)
#define CPM_HELIXCDR    (0x30) // VPU

#define CPM_CPSPR       (0x34)
#define CPM_CPSPPR      (0x38)

#define CPM_USBPCR      (0x3c)
#define CPM_USBRDT      (0x40)
#define CPM_USBVBFIL    (0x44)
#define CPM_USBPCR1     (0x48)

#define CPM_RSACDR      (0x4c)
#define CPM_MACCDR      (0x54)
#define CPM_MACPHYC     (0xe8)
#define CPM_SFC0CDR     (0x58)
#define CPM_SFC1CDR     (0xac)
#define CPM_PWMCDR      (0x5c)
#define CPM_SSICDR      (0x74)
#define CPM_SLVCDR      (0x60)
#define CPM_LPCDR       (0x64)
#define CPM_MSC0CDR     (0x68)
#define CPM_MSC1CDR     (0xa4)
#define CPM_LDCCDR      (0x6c)
#define CPM_I2STCDR     (0x70)
#define CPM_I2STCDR1    (0x78)
#define CPM_I2SRCDR     (0x84)
#define CPM_I2SRCDR1    (0x88)
#define CPM_CIMCDR      (0x7c)
#define CPM_ISPMCDR     (0x80)
#define CPM_ISPSCDR     (0x90)
#define CPM_ISPACDR     (0x94)
#define CPM_RISCVHCDR   (0x9c)
#define CPM_OSC_CTRL    (0x8c)
#define CPM_INTR        (0xb0)
#define CPM_INTRE       (0xb4)
#define CPM_DRCG        (0xd0)
#define CPM_CPCSR       (0xd4)

#define CPM_FRAM_CTRL   (0xa0)


/************power/reset management*********/
#define CPM_LCR         (0x04)
#define CPM_CLKGR0      (0x20)
#define CPM_CLKGR1      (0x28)
#define CPM_TNPUCDR     (0x98)
#define CPM_SRBC0       (0xc4)
// #define CPM_SRBC1   (0xAC)
#define CPM_MESTSEL     (0xEC)
#define CPM_OPCR        (0x24)

#define MEMSCR0         (0xF0)
#define MEMSCR1         (0xF4)
#define MEMPDR0         (0xF8)
/******************************************/

typedef union cpm_cpxpcr {
	/** raw register data */
	uint32_t d32;
	/** register bits */
	struct {
		unsigned PLLEN:1;       /* bit[0]     */
		unsigned reserved1:1;   /* bit[1]     */
		unsigned LOCK:1;        /* bit[2]     */
		unsigned PLL_ON:1;      /* bit[3]     */
		unsigned VCOPD:1;       /* bit[4]     */
		unsigned POSTDIVPD:1;   /* bit[5]     */
		unsigned PHASEPD:1;     /* bit[6]     */
		unsigned DSMPD:1;       /* bit[7]     */
		unsigned PLLOD0:3;      /* bit[10: 8] */
		unsigned PLLOD1:3;      /* bit[13:11] */
		unsigned PLLN:6;        /* bit[19:14] */
		unsigned PLLM:12;       /* bit[31:20] */
	} b; /* CPAPCR */
} cpm_cpxpcr_t;

typedef union reg_cpm_bit
{
	unsigned int d32;

	struct {
		unsigned cdiv : 4;              /* bit[ 3: 0] */
		unsigned l2cdiv : 4;            /* bit[ 7: 4] */
		unsigned h0div : 4;             /* bit[11: 8] */
		unsigned h2div : 4;             /* bit[15:12] */
		unsigned pdiv : 4;              /* bit[19:16] */
		unsigned ce_ahb2 : 1;           /* bit[20]    */
		unsigned ce_ahb0 : 1;           /* bit[21]    */
		unsigned ce_cpu : 1;            /* bit[22]    */
		unsigned gate_sclka : 1;        /* bit[23]    */
		unsigned sel_h2pll : 2;         /* bit[25:24] */
		unsigned sel_h0pll : 2;         /* bit[27:26] */
		unsigned sel_cpll : 2;          /* bit[29:28] */
		unsigned sel_src : 2;           /* bit[31:30] */
	} cpccr; /* 0x00 */

	struct {
		unsigned pllst : 8;     /* bit[ 7: 0] */
		unsigned reserved : 20; /* bit[27: 8] */
		unsigned mpll_bp : 1;   /* bit[28] */
		unsigned mdac_pd : 1;   /* bit[29] */
		unsigned apll_bp : 1;   /* bit[30] */
		unsigned adac_pd : 1;   /* bit[31] */
	} cppcr; /* 0x0C */

	struct {
		unsigned apllen : 1;        /* bit[0]     */
		unsigned reserved : 1;      /* bit[1]     */
		unsigned alock : 1;         /* bit[2]     */
		unsigned apll_on : 1;       /* bit[3]     */
		unsigned a_vcopd : 1;       /* bit[4]     */
		unsigned a_postdivpd : 1;   /* bit[5]     */
		unsigned a_phasepd : 1;     /* bit[6]     */
		unsigned a_dsmpd : 1;       /* bit[7]     */
		unsigned apllod0 : 3;       /* bit[10: 8] */
		unsigned apllod1 : 3;       /* bit[13:11] */
		unsigned aplln : 6;         /* bit[19:14] */
		unsigned apllm : 12;        /* bit[31:20] */
	} cpapcr; /* 0x10 */

	struct {
		unsigned mpllen : 1;        /* bit[0]     */
		unsigned reserved : 1;      /* bit[1]     */
		unsigned mlock : 1;         /* bit[2]     */
		unsigned mpll_on : 1;       /* bit[3]     */
		unsigned m_vcopd : 1;       /* bit[4]     */
		unsigned m_postdivpd : 1;   /* bit[5]     */
		unsigned m_phasepd : 1;     /* bit[6]     */
		unsigned m_dsmpd : 1;       /* bit[7]     */
		unsigned mpllod0 : 3;       /* bit[10: 8] */
		unsigned mpllod1 : 3;       /* bit[13:11] */
		unsigned mplln : 6;         /* bit[19:14] */
		unsigned mpllm : 12;        /* bit[31:20] */
	} cpmpcr; /* 0x14 */

	struct {
		unsigned vpllen : 1;        /* bit[0]     */
		unsigned reserved : 1;      /* bit[1]     */
		unsigned vlock : 1;         /* bit[2]     */
		unsigned vpll_on : 1;       /* bit[3]     */
		unsigned v_vcopd : 1;       /* bit[4]     */
		unsigned v_postdivpd : 1;   /* bit[5]     */
		unsigned v_phasepd : 1;     /* bit[6]     */
		unsigned v_dsmpd : 1;       /* bit[7]     */
		unsigned vpllod0 : 3;       /* bit[10: 8] */
		unsigned vpllod1 : 3;       /* bit[13:11] */
		unsigned vplln : 6;         /* bit[19:14] */
		unsigned vpllm : 12;        /* bit[31:20] */
	} cpvpcr; /* 0xE0 */

	struct {
		unsigned frac : 24;         /* bit[23: 0] */
		unsigned reserved : 8;      /* bit[31:24] */
	} cpapacr; /* 0x18 */

	struct {
		unsigned frac : 24;         /* bit[23: 0] */
		unsigned reserved : 8;      /* bit[31:24] */
	} cpmpacr; /* 0x1C */

	struct {
		unsigned frac : 24;         /* bit[23: 0] */
		unsigned reserved : 8;      /* bit[31:24] */
	} cpvpacr; /* 0xEC */

	struct {
		unsigned ddrcdr : 4;            /* bit[ 3: 0] */
		unsigned reserved : 20;         /* bit[23: 4] */
		unsigned flag : 1;              /* bit[24]    */
		unsigned ddr_auto_change_en : 1;/* bit[25]    */
		unsigned ddr_auto_stop_en : 1;  /* bit[26]    */
		unsigned ddr_stop : 1;          /* bit[27]    */
		unsigned ddr_busy : 1;          /* bit[28]    */
		unsigned ce_ddr : 1;            /* bit[29]    */
		unsigned dcs : 2;               /* bit[31:30] */
	} ddrcdr; /* 0x2C */

	struct {
		unsigned vpucdr : 4;            /* bit[ 3: 0] */
		unsigned reserved : 23;         /* bit[26: 4] */
		unsigned vpu_stop : 1;          /* bit[27]    */
		unsigned vpu_busy : 1;          /* bit[28]    */
		unsigned ce_vpu : 1;            /* bit[29]    */
		unsigned vpucs : 2;             /* bit[31:30] */
	} vpucdr; /* 0x30 */

	struct {
		unsigned maccdr : 8;            /* bit[ 7: 0] */
		unsigned mac_delay : 7;         /* bit[14: 8] */
		unsigned reserved : 10;         /* bit[24:15] */
		unsigned mac_dycs : 1;          /* bit[25]    */
		unsigned mac_refcs : 1;         /* bit[26]    */
		unsigned mac_stop : 1;          /* bit[27]    */
		unsigned mac_busy : 1;          /* bit[28]    */
		unsigned ce_mac : 1;            /* bit[29]    */
		unsigned macpcs : 2;            /* bit[31:30] */
	} maccdr; /* 0x54 */

	struct {
		unsigned reserved2 : 3;         /* bit[ 2: 0] */
		unsigned soft_rst : 1;          /* bit[3]     */
		unsigned reserved1 : 26;        /* bit[29: 4] */
		unsigned mac_speed : 2;         /* bit[31:30] */
	} macphyc; /* 0xE8 */

	struct {
		unsigned sfc0cdr : 8;           /* bit[ 7: 0] */
		unsigned sfc0_ori_sel : 2;      /* bit[ 9: 8] */
		unsigned reserved1 : 17;        /* bit[26:10] */
		unsigned sfc0_stop : 1;         /* bit[27]    */
		unsigned sfc0_busy : 1;         /* bit[28]    */
		unsigned ce_sfc0 : 1;           /* bit[29]    */
		unsigned sfc0cs : 2;            /* bit[31:30] */
	} sfc0cdr; /* 0x58 */

	struct {
		unsigned sfc1cdr : 8;           /* bit[ 7: 0] */
		unsigned sfc1_ori_sel : 2;      /* bit[ 9: 8] */
		unsigned reserved1 : 17;        /* bit[26:10] */
		unsigned sfc1_stop : 1;         /* bit[27]    */
		unsigned sfc1_busy : 1;         /* bit[28]    */
		unsigned ce_sfc1 : 1;           /* bit[29]    */
		unsigned sfc1cs : 2;            /* bit[31:30] */
	} sfc1cdr; /* 0xAC */

	struct {
		unsigned pwmcdr : 8;            /* bit[ 7: 0] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned pwm_stop : 1;          /* bit[27]    */
		unsigned pwm_busy : 1;          /* bit[28]    */
		unsigned ce_pwm : 1;            /* bit[29]    */
		unsigned pwmcs : 2;             /* bit[31:30] */
	} pwmcdr; /* 0x5C */

	struct {
		unsigned ssicdr : 8;            /* bit[ 7: 0] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned ssi_stop : 1;          /* bit[27]    */
		unsigned ssi_busy : 1;          /* bit[28]    */
		unsigned ce_ssi : 1;            /* bit[29]    */
		unsigned ssics : 2;             /* bit[31:30] */
	} ssicdr; /* 0x74 */

	struct {
		unsigned ssi_slvcdr : 8;        /* bit[ 7: 0] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned ssi_slv_stop : 1;      /* bit[27]    */
		unsigned ssi_slv_busy : 1;      /* bit[28]    */
		unsigned ce_ssi_slv : 1;        /* bit[29]    */
		unsigned ssi_slvpcs : 2;        /* bit[31:30] */
	} slvcdr; /* 0x60 */

	struct {
		unsigned lpcdr : 8;             /* bit[ 7: 0] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned lcd_stop : 1;          /* bit[27]    */
		unsigned lcd_busy : 1;          /* bit[28]    */
		unsigned ce_lcd : 1;            /* bit[29]    */
		unsigned lpcs : 2;              /* bit[31:30] */
	} lpcdr; /* 0x64 */

	struct {
		unsigned msc0cdr : 8;           /* bit[ 7: 0] */
		unsigned msc0_ds_delay : 7;     /* bit[14: 8] */
		unsigned tx_sel : 2;            /* bit[16:15] */
		unsigned rx_sel : 3;            /* bit[19:17] */
		unsigned tuningdis : 1;         /* bit[20]    */
		unsigned exclk_en : 1;          /* bit[21]    */
		unsigned reserved1 : 5;         /* bit[26:22] */
		unsigned msc0_stop : 1;         /* bit[27]    */
		unsigned msc0_busy : 1;         /* bit[28]    */
		unsigned ce_msc0 : 1;           /* bit[29]    */
		unsigned msc0cs : 2;            /* bit[31:30] */
	} msc0cdr; /* 0x68 */

	struct {
		unsigned msc1cdr : 8;           /* bit[ 7: 0] */
		unsigned reserved3 : 7;         /* bit[14: 8] */
		unsigned tx_sel : 2;            /* bit[16:15] */
		unsigned rx_sel : 3;            /* bit[19:17] */
		unsigned tuningdis : 1;         /* bit[20]    */
		unsigned reserved2 : 1;         /* bit[21]    */
		unsigned reserved1 : 5;         /* bit[26:22] */
		unsigned msc1_stop : 1;         /* bit[27]    */
		unsigned msc1_busy : 1;         /* bit[28]    */
		unsigned ce_msc1 : 1;           /* bit[29]    */
		unsigned msc1cs : 2;            /* bit[31:30] */
	} msc1cdr; /* 0xA4 */

	struct {
		unsigned ldccdr : 8;            /* bit[ 7: 0] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned ldc_stop : 1;          /* bit[27]    */
		unsigned ldc_busy : 1;          /* bit[28]    */
		unsigned ce_ldc : 1;            /* bit[29]    */
		unsigned ldccs : 2;             /* bit[31:30] */
	} ldccdr; /* 0x6C */

	struct {
		unsigned i2stdiv_n : 20;        /* bit[19: 0] */
		unsigned i2stdiv_m : 9;         /* bit[28:20] */
		unsigned ce_i2s : 1;            /* bit[29]    */
		unsigned i2pcs : 2;             /* bit[31:30] */
	} i2stcdr; /* 0x70 */

	struct {
		unsigned i2stdiv_d : 20;        /* bit[19: 0] */
		unsigned reserved : 10;         /* bit[29:20] */
		unsigned i2s_den : 1;           /* bit[30]    */
		unsigned i2s_nen : 1;           /* bit[31]    */
	} i2stcdr1; /* 0x78 */

	struct {
		unsigned i2srdiv_n : 20;        /* bit[19: 0] */
		unsigned i2srdiv_m : 9;         /* bit[28:20] */
		unsigned ce_i2s : 1;            /* bit[29]    */
		unsigned reserved : 2;          /* bit[31:30] */
	} i2srcdr; /* 0x84 */

	struct {
		unsigned i2srdiv_d : 20;        /* bit[19: 0] */
		unsigned reserved : 10;         /* bit[29:20] */
		unsigned i2s_den : 1;           /* bit[30]    */
		unsigned i2s_nen : 1;           /* bit[31]    */
	} i2srcdr1; /* 0x88 */

	struct {
		unsigned cim_div_n : 20;        /* bit[19: 0] */
		unsigned cim_div_m : 9;         /* bit[28:20] */
		unsigned ce_cim : 1;            /* bit[29]    */
		unsigned cimcs : 2;             /* bit[31:30] */
	} cimcdr; /* 0x7C */

	struct {
		unsigned cimdiv_d : 20;         /* bit[19: 0] */
		unsigned reserved : 10;         /* bit[29:20] */
		unsigned cim_den : 1;           /* bit[30]    */
		unsigned cim_nen : 1;           /* bit[31]    */
	} cimcdr1; /* 0x90 */

	struct {
		unsigned ispmcdr : 4;           /* bit[ 3: 0] */
		unsigned reserved2 : 2;         /* bit[ 5: 4] */
		unsigned odvp_cs : 1;           /* bit[6]     */
		unsigned reserved1 : 20;        /* bit[26: 7] */
		unsigned ispm_stop : 1;         /* bit[27]    */
		unsigned ispm_busy : 1;         /* bit[28]    */
		unsigned ce_ispm : 1;           /* bit[29]    */
		unsigned ispmcs : 2;            /* bit[31:30] */
	} ispmcdr; /* 0x80 */

	struct {
		unsigned ispacdr : 4;           /* bit[ 3: 0] */
		unsigned reserved : 23;         /* bit[26: 4] */
		unsigned ispa_stop : 1;         /* bit[27]    */
		unsigned ispa_busy : 1;         /* bit[28]    */
		unsigned ce_ispa : 1;           /* bit[29]    */
		unsigned ispacs : 2;            /* bit[31:30] */
	} ispacdr; /* 0x94 */

	struct {
		unsigned tnpu_hdiv : 4;         /* bit[ 3: 0] */
		unsigned tnpu_cdiv : 4;         /* bit[ 7: 4] */
		unsigned reserved : 19;         /* bit[26: 8] */
		unsigned tnpu_stop : 1;         /* bit[27]    */
		unsigned tnpu_busy : 1;         /* bit[28]    */
		unsigned ce_tnpu : 1;           /* bit[29]    */
		unsigned tnpucs : 2;            /* bit[31:30] */
	} tnpucdr; /* 0x98 */

	struct {
		unsigned riscvhcdr : 4;         /* bit[ 3: 0] */
		unsigned reserved : 23;         /* bit[26: 4] */
		unsigned riscvh_stop : 1;       /* bit[27]    */
		unsigned riscvh_busy : 1;       /* bit[28]    */
		unsigned ce_riscvh : 1;         /* bit[29]    */
		unsigned riscvhcs : 2;          /* bit[31:30] */
	} riscvhcdr; /* 0x9C */

	struct {
		unsigned rsacdr : 4;            /* bit[ 3: 0] */
		unsigned reserved : 23;         /* bit[26: 4] */
		unsigned rsa_stop : 1;          /* bit[27]    */
		unsigned rsa_busy : 1;          /* bit[28]    */
		unsigned ce_rsa : 1;            /* bit[29]    */
		unsigned rsacs : 2;             /* bit[31:30] */
	} rsacdr; /* 0x4C */

	struct {
		unsigned ram_direct_en : 1;     /* bit[0]     */
		unsigned reserved2 : 8;         /* bit[ 8: 1] */
		unsigned por : 1;              /* bit[9]     */
		unsigned reserved1 : 22;        /* bit[31:10] */
	} usbpcr; /* 0x3C */

	struct {
		unsigned iddig_reg : 1;         /* bit[0]     */
		unsigned iddig_en : 1;          /* bit[1]     */
		unsigned reserved2 : 24;        /* bit[25: 2] */
		unsigned utmi_rst : 1;          /* bit[26]    */
		unsigned reserved1 : 4;         /* bit[30:27] */
		unsigned reserved3 : 1;         /* bit[31]    */
	} usbrdt; /* 0x40 */

	struct {
		unsigned reserved2 : 28;        /* bit[27: 0] */
		unsigned dmpd_en : 1;           /* bit[28]    */
		unsigned dppd_en : 1;           /* bit[29]    */
		unsigned reserved1 : 2;         /* bit[31:30] */
	} usbpcr1; /* 0x48 */

	struct {
		unsigned osc_ds : 2;            /* bit[ 1: 0] */
		unsigned reserved : 26;         /* bit[27: 2] */
		unsigned pa_vddio_mode : 4;     /* bit[31:28] */
	} osc_ctrl; /* 0x8C */

	struct {
		unsigned reserved2 : 8;         /* bit[ 7: 0] */
		unsigned i2c_clkgate_bypass : 1;/* bit[8]     */
		unsigned reserved1 : 23;        /* bit[31: 9] */
	} drcg; /* 0xD0 */

	struct {
		unsigned cdiv_busy : 1;         /* bit[0]     */
		unsigned h0div_busy : 1;        /* bit[1]     */
		unsigned h2div_busy : 1;        /* bit[2]     */
		unsigned reserved : 24;         /* bit[26: 3] */
		unsigned src_mux : 1;           /* bit[27]    */
		unsigned cpu_mux : 1;           /* bit[28]    */
		unsigned ahb0_mux : 1;          /* bit[29]    */
		unsigned ahb2_mux : 1;          /* bit[30]    */
		unsigned ddr_mux : 1;           /* bit[31]    */
	} cpcsr; /* 0xD4 */

	struct {
		unsigned fb_ram_clk_ctrl : 1;   /* bit[0]     */
		unsigned reserved : 31;         /* bit[31: 1] */
	} fram_ctrl; /* 0xA0 */

	struct {
		unsigned gate_nemc : 1;         /* bit[0]  */
		unsigned gate_efuse : 1;        /* bit[1]  */
		unsigned gate_otg : 1;          /* bit[2]  */
		unsigned gate_msc0 : 1;         /* bit[3]  */
		unsigned gate_msc1 : 1;         /* bit[4]  */
		unsigned gate_ssi0 : 1;         /* bit[5]  */
		unsigned gate_smb0 : 1;         /* bit[6]  */
		unsigned gate_smb1 : 1;         /* bit[7]  */
		unsigned gate_aic : 1;          /* bit[8]  */
		unsigned gate_dmic : 1;         /* bit[9]  */
		unsigned gate_sadc : 1;         /* bit[10] */
		unsigned gate_uart0 : 1;        /* bit[11] */
		unsigned gate_uart1 : 1;        /* bit[12] */
		unsigned gate_uart2 : 1;        /* bit[13] */
		unsigned gate_smb2 : 1;         /* bit[14] */
		unsigned gate_sc_hash : 1;      /* bit[15] */
		unsigned gate_bus_monitor : 1;  /* bit[16] */
		unsigned gate_sfc0 : 1;         /* bit[17] */
		unsigned gate_pdma : 1;         /* bit[18] */
		unsigned gate_isp : 1;          /* bit[19] */
		unsigned gate_lcd : 1;          /* bit[20] */
		unsigned gate_mipi_csi : 1;     /* bit[21] */
		unsigned gate_riscv : 1;        /* bit[22] */
		unsigned gate_rsa : 1;          /* bit[23] */
		unsigned gate_des : 1;          /* bit[24] */
		unsigned gate_rtc : 1;          /* bit[25] */
		unsigned gate_tcu : 1;          /* bit[26] */
		unsigned gate_ddr : 1;          /* bit[27] */
		unsigned gate_vpu : 1;          /* bit[28] */
		unsigned gate_dtrng : 1;        /* bit[29] */
		unsigned gate_ipu : 1;          /* bit[30] */
		unsigned gate_ldc : 1;          /* bit[31] */
	} clkgr0; /* 0x20 */

	struct {
		unsigned gate_gmac : 1;         /* bit[0]  */
		unsigned gate_aes : 1;          /* bit[1]  */
		unsigned gate_ahb1 : 1;         /* bit[2]  */
		unsigned gate_ivdc : 1;         /* bit[3]  */
		unsigned gate_lzma0 : 1;        /* bit[4]  */
		unsigned gate_odvp : 1;         /* bit[5]  */
		unsigned gate_ahb0 : 1;         /* bit[6]  */
		unsigned gate_sys_ost : 1;      /* bit[7]  */
		unsigned gate_i2d : 1;          /* bit[8]  */
		unsigned gate_pwm : 1;          /* bit[9]  */
		unsigned gate_apb0 : 1;         /* bit[10] */
		unsigned gate_tnpu : 1;         /* bit[11] */
		unsigned gate_cpu : 1;          /* bit[12] */
		unsigned gate_sfc1 : 1;         /* bit[13] */
		unsigned gate_slv : 1;          /* bit[14] */
		unsigned gate_lzma1 : 1;        /* bit[15] */
		unsigned reserved : 16;         /* bit[31:16] */
	} clkgr1; /* 0x28 */
} cpm_reg_t;


/**********CLKGR0 0x20**************/
#define CPM_CLKGR_LDC           (1 << 31)
#define CPM_CLKGR_IPU           (1 << 30)
#define CPM_CLKGR_DTRNG         (1 << 29)
#define CPM_CLKGR_VPU           (1 << 28)
#define CPM_CLKGR_DDR           (1 << 27)
#define CPM_CLKGR_TCU           (1 << 26)
#define CPM_CLKGR_RTC           (1 << 25)
#define CPM_CLKGR_DES           (1 << 24)
#define CPM_CLKGR_RSA           (1 << 23)
#define CPM_CLKGR_RISCV         (1 << 22)
#define CPM_CLKGR_MIPI_CSI      (1 << 21)
#define CPM_CLKGR_LCD           (1 << 20)
#define CPM_CLKGR_ISP           (1 << 19)
#define CPM_CLKGR_PDMA          (1 << 18)
#define CPM_CLKGR_SFC           (1 << 17)
#define CPM_CLKGR_SFC0          (1 << 17)
#define CPM_CLKGR_BUS_MONITOR   (1 << 16)
#define CPM_CLKGR_SC_HASH       (1 << 15)
#define CPM_CLKGR_SMB2          (1 << 14)
#define CPM_CLKGR_UART2         (1 << 13)
#define CPM_CLKGR_UART1         (1 << 12)
#define CPM_CLKGR_UART0         (1 << 11)
#define CPM_CLKGR_SADC          (1 << 10)
#define CPM_CLKGR_DMIC          (1 << 9)
#define CPM_CLKGR_AIC           (1 << 8)
#define CPM_CLKGR_I2C1          (1 << 7)
#define CPM_CLKGR_I2C0          (1 << 6)
#define CPM_CLKGR_SSI0          (1 << 5)
#define CPM_CLKGR_MSC1          (1 << 4)
#define CPM_CLKGR_MSC0          (1 << 3)
#define CPM_CLKGR_OTG           (1 << 2)
#define CPM_CLKGR_EFUSE         (1 << 1)
#define CPM_CLKGR_NEMC          (1 << 0)


#define CPM_CLKGR1_LZMA1        (1 << 15)
#define CPM_CLKGR1_SLV          (1 << 14)
#define CPM_CLKGR1_SFC1         (1 << 13)
#define CPM_CLKGR1_CPU          (1 << 12)
#define CPM_CLKGR1_TNPU         (1 << 11)
#define CPM_CLKGR1_APB0         (1 << 10)
#define CPM_CLKGR1_PWM          (1 << 9)
#define CPM_CLKGR1_I2D          (1 << 8)
#define CPM_CLKGR1_SYS_OST      (1 << 7)
#define CPM_CLKGR1_AHB0         (1 << 6)
#define CPM_CLKGR1_ODVP         (1 << 5)
#define CPM_CLKGR1_LZMA0        (1 << 4)
#define CPM_CLKGR1_IVDC         (1 << 3)
#define CPM_CLKGR1_AHB1         (1 << 2)
#define CPM_CLKGR1_AES          (1 << 1)
#define CPM_CLKGR1_GMAC         (1 << 0)

#define CPM_RSR_HR              (1 << 3)
#define CPM_RSR_P0R             (1 << 2)
#define CPM_RSR_WR              (1 << 1)
#define CPM_RSR_PR              (1 << 0)

#define OPCR_ERCS               (1 << 2)
#define OPCR_PD                 (1 << 3)
#define OPCR_IDLE               (1 << 31)

#define cpm_readl(off)          readl(CPM_BASE + (off))
#define cpm_writel(val,off)     writel(val, CPM_BASE + (off))
#define cpm_inl(off)            readl(CPM_BASE + (off))
#define cpm_outl(val,off)       writel(val, CPM_BASE + (off))
#define cpm_test_bit(bit,off)   (cpm_inl(off) & 0x1<<(bit))
#define cpm_set_bit(bit,off)    (cpm_outl((cpm_inl(off) | 0x1<<(bit)),off))
#define cpm_clear_bit(bit,off)  (cpm_outl(cpm_inl(off) & ~(0x1 << bit), off))

/*USBCDR*/
#define USBCDR_UCS_PLL      (1 << 31)
#define USBCDR_UPCS_MPLL    (1 << 30)
#define USBCDR_CE_USB       (1 << 29)
#define USBCDR_USB_BUSY     (1 << 28)
#define USBCDR_USB_STOP     (1 << 27)
#define USBCDR_USB_DIS      (1 << 26)
#define USBCDR_MIPI_CS      (1 << 25)
#define USBCDR_USBCDR_MSK   (0xff)

/*USBPCR*/
#define USBPCR_USB_MODE_ORG     (1 << 31)
#define USBPCR_VBUSVLDEXT       (1 << 24)
#define USBPCR_VBUSVLDEXTSEL    (1 << 23)
#define USBPCR_POR              (1 << 22)
#define USBPCR_OTG_DISABLE      (1 << 20)

/*USBPCR1*/
#define USBPCR1_REFCLKSEL_BIT   (26)
#define USBPCR1_REFCLKSEL_MSK   (0x3 << USBPCR1_REFCLKSEL_BIT)
#define USBPCR1_REFCLKSEL_CORE  (0x2 << USBPCR1_REFCLKSEL_BIT)
#define USBPCR1_REFCLKSEL_EXT   (0x1 << USBPCR1_REFCLKSEL_BIT)
#define USBPCR1_REFCLKSEL_CSL   (0x0 << USBPCR1_REFCLKSEL_BIT)
#define USBPCR1_REFCLKDIV_BIT   (24)
#define USBPCR1_REFCLKDIV_MSK   (0X3 << USBPCR1_REFCLKDIV_BIT)
#define USBPCR1_REFCLKDIV_19_2M (0x3 << USBPCR1_REFCLKDIV_BIT)
#define USBPCR1_REFCLKDIV_48M   (0x2 << USBPCR1_REFCLKDIV_BIT)
#define USBPCR1_REFCLKDIV_24M   (0x1 << USBPCR1_REFCLKDIV_BIT)
#define USBPCR1_REFCLKDIV_12M   (0x0 << USBPCR1_REFCLKDIV_BIT)
#define USBPCR1_WORD_IF0_16_30  (1 << 19)

/*OPCR*/
#define OPCR_SPENDN0            (1 << 7)

/* CPM scratch pad protected register(CPSPPR) */
#define CPSPPR_CPSPR_WRITABLE   (0x00005a5a)
#define RECOVERY_SIGNATURE      (0x1a1a)        /* means "RECY" */
#define RECOVERY_SIGNATURE_SEC  0x800           /* means "RECY" */
#define FASTBOOT_SIGNATURE      (0x0666)        /* means "FASTBOOT" */

#define cpm_get_scrpad()        readl(CPM_BASE + CPM_CPSPR)
#define cpm_set_scrpad(data)                    \
do {                                            \
	volatile int i = 0x3fff;                    \
	writel(0x5a5a,CPM_BASE + CPM_CPSPPR);       \
	while(i--);                                 \
	writel(data,CPM_BASE + CPM_CPSPR);          \
	writel(0xa5a5,CPM_BASE + CPM_CPSPPR);       \
} while (0)

#endif /* __CPM_H__ */
