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

// #define CONFIG_DWC_DEBUG 1

#include <config.h>
#include <common.h>
#include <ddr/ddr_common.h>
#include <ddr/ddrc.h>
#include <generated/ddr_reg_values.h>

#include <asm/io.h>
#include <asm/arch/clk.h>
#include <asm/arch/cpm.h>

DECLARE_GLOBAL_DATA_PTR;

static void sys_ddrc_dump()
{
	dwc_debug("=============== DDRC Register ================\n");
	sys_ddrc("MSTR        ", MSTR);
	sys_ddrc("INIT1       ", INIT1);
	sys_ddrc("INIT0       ", INIT0);
	sys_ddrc("INIT3       ", INIT3);
	sys_ddrc("INIT4       ", INIT4);
	sys_ddrc("ADDRMAP1    ", ADDRMAP1);
	sys_ddrc("ADDRMAP2    ", ADDRMAP2);
	sys_ddrc("ADDRMAP3    ", ADDRMAP3);
	sys_ddrc("ADDRMAP4    ", ADDRMAP4);
	sys_ddrc("ADDRMAP5    ", ADDRMAP5);
	sys_ddrc("ADDRMAP6    ", ADDRMAP6);
	sys_ddrc("DRAMTMG0    ", DRAMTMG0);
	sys_ddrc("DRAMTMG1    ", DRAMTMG1);
	sys_ddrc("DRAMTMG2    ", DRAMTMG2);
	sys_ddrc("DRAMTMG3    ", DRAMTMG3);
	sys_ddrc("DRAMTMG4    ", DRAMTMG4);
	sys_ddrc("DRAMTMG5    ", DRAMTMG5);
	sys_ddrc("DRAMTMG6    ", DRAMTMG6);
	sys_ddrc("DRAMTMG7    ", DRAMTMG7);
	sys_ddrc("DRAMTMG8    ", DRAMTMG8);
	sys_ddrc("DRAMTMG14   ", DRAMTMG14);
	sys_ddrc("DFITMG0     ", DFITMG0);
	sys_ddrc("DFITMG1     ", DFITMG1);
	sys_ddrc("DFIUPD0     ", DFIUPD0);
	sys_ddrc("RFSHTMG     ", RFSHTMG);
	sys_ddrc("RFSHCTL3    ", RFSHCTL3);
}

static void get_ddr_type(void)
{
	switch (DDR_TYPE)
	{
		case TYPE_DDR2:
			dwc_debug("DDR: %s type is : DDR2\n", DDR_NAME);
			break;
		case TYPE_DDR3:
			dwc_debug("DDR: %s type is : DDR3\n", DDR_NAME);
			break;
		case TYPE_LPDDR2:
			dwc_debug("DDR: %s type is : LPDDR2\n", DDR_NAME);
			break;
		case TYPE_LPDDR3:
			dwc_debug("DDR: %s type is : LPDDR3\n", DDR_NAME);
			break;
		default:
			dwc_debug("unsupport ddr type! %x\n", DDR_TYPE);
	}
}

static void ddrc_init(unsigned int kgd_rtt_dic)
{
	unsigned int data = 0;

	ddrc_writel(MSTR, DDRC_MSTR);

	ddrc_writel(INIT0, DDRC_INIT0);
	ddrc_writel(INIT1, DDRC_INIT1);

	if (DDR_TYPE == TYPE_LPDDR2)
		ddrc_writel(INIT2, DDRC_INIT2);

	if (DDR_TYPE == TYPE_DDR3)
		ddrc_writel(INIT3, ((DDRC_INIT3 & (~0x266)) | kgd_rtt_dic));
	else if (DDR_TYPE == TYPE_DDR2)
		ddrc_writel(INIT3, ((DDRC_INIT3 & (~0x46)) | kgd_rtt_dic));
	else
		ddrc_writel(INIT3, DDRC_INIT3);

	if ((DDR_TYPE == TYPE_LPDDR3) || (DDR_TYPE == TYPE_LPDDR2))
		ddrc_writel(INIT4, ((DDRC_INIT4 & (~0xf0000)) | (kgd_rtt_dic << 16)));
	else
		ddrc_writel(INIT4, DDRC_INIT4);

	if (DDR_TYPE != TYPE_DDR2)
		ddrc_writel(INIT5, DDRC_INIT5);

	ddrc_writel(ADDRMAP1, DDRC_ADDRMAP1);
	ddrc_writel(ADDRMAP2, DDRC_ADDRMAP2);
	ddrc_writel(ADDRMAP3, DDRC_ADDRMAP3);
	ddrc_writel(ADDRMAP4, DDRC_ADDRMAP4);
	ddrc_writel(ADDRMAP5, DDRC_ADDRMAP5);
	ddrc_writel(ADDRMAP6, DDRC_ADDRMAP6);

	ddrc_writel(DRAMTMG0, DDRC_TIMING0);
	ddrc_writel(DRAMTMG1, DDRC_TIMING1);
	ddrc_writel(DRAMTMG2, DDRC_TIMING2);
	ddrc_writel(DRAMTMG3, DDRC_TIMING3);
	ddrc_writel(DRAMTMG4, DDRC_TIMING4);
	ddrc_writel(DRAMTMG5, DDRC_TIMING5);
	ddrc_writel(DRAMTMG7, DDRC_TIMING7);
	if ((DDR_TYPE == TYPE_DDR3) || (DDR_TYPE == TYPE_DDR2))
		ddrc_writel(DRAMTMG8, DDRC_TIMING8);
	else if ((DDR_TYPE == TYPE_LPDDR2) || (DDR_TYPE == TYPE_LPDDR3))
	{
		ddrc_writel(DRAMTMG6, DDRC_TIMING6);
		ddrc_writel(DRAMTMG14, DDRC_TIMING14);
	}

	if (DDR_TYPE == TYPE_LPDDR2)
	{
		ddrc_writel(DFITMG0, 6 << 24 | 2 << 16 | 0 << 8 | 0 << 0);
		ddrc_writel(DFITMG1, 8 << 16 | 3 << 8 | 7 << 0);
		ddrc_writel(DFIUPD0, 1 << 31 | 0x40 << 16 | 3 << 0);
	}
	else
	{
		ddrc_writel(DFITMG0, DDRC_DFITMG0);
		ddrc_writel(DFITMG1, DDRC_DFITMG1);
		ddrc_writel(DFIUPD0, DDRC_DFIUPD0);
	}

	ddrc_writel(RFSHTMG, DDRC_RFSHTMG);
	ddrc_writel(RFSHCTL3, DDRC_RFSHCTL3);

	ddrc_writel(ODTCFG, DDRC_ODTCFG);

	data = ddrc_readl(SCHED);
	data &= (~(1 << 2));
	ddrc_writel(SCHED, data);
}

#define EN_EFUSE_DDRPMAP_V0 ((JZ_REG32(0xb3540274) >> 30) & 0x1)
static void ddrp_map_set()
{
	const unsigned char *ddrp_map = efuse_ddrpmap_get();

	if(NULL == ddrp_map) // 为空代表使用 DDR Phy Default Config
	{
		if(EN_EFUSE_DDRPMAP_V0)
			return ;
		ddrp_map = get_ddrp_map(gd->arch.gi->ddr_config.ddr_par.ddrp_wrap_v);
		if(NULL == ddrp_map) // 为空代表使用 DDR Phy Default Config
			return ;
	}

	SET_INNOPHY_REG(reg_cmd0_wrap_sel, (u32)ddrp_map[0]);
	SET_INNOPHY_REG(reg_cmd1_wrap_sel, (u32)ddrp_map[1]);
	SET_INNOPHY_REG(reg_cmd2_wrap_sel, (u32)ddrp_map[2]);
	SET_INNOPHY_REG(reg_cmd3_wrap_sel, (u32)ddrp_map[3]);
	SET_INNOPHY_REG(reg_cmd4_wrap_sel, (u32)ddrp_map[4]);
	SET_INNOPHY_REG(reg_cmd5_wrap_sel, (u32)ddrp_map[5]);
	SET_INNOPHY_REG(reg_cmd6_wrap_sel, (u32)ddrp_map[6]);
	SET_INNOPHY_REG(reg_cmd7_wrap_sel, (u32)ddrp_map[7]);
	SET_INNOPHY_REG(reg_cmd8_wrap_sel, (u32)ddrp_map[8]);
	SET_INNOPHY_REG(reg_cmd9_wrap_sel, (u32)ddrp_map[9]);
	SET_INNOPHY_REG(reg_cmd10_wrap_sel, (u32)ddrp_map[10]);
	SET_INNOPHY_REG(reg_cmd11_wrap_sel, (u32)ddrp_map[11]);
	SET_INNOPHY_REG(reg_cmd12_wrap_sel, (u32)ddrp_map[12]);
	SET_INNOPHY_REG(reg_cmd13_wrap_sel, (u32)ddrp_map[13]);
	SET_INNOPHY_REG(reg_cmd16_wrap_sel, (u32)ddrp_map[14]); // WEB
	SET_INNOPHY_REG(reg_cmd17_wrap_sel, (u32)ddrp_map[15]); // CASB
	SET_INNOPHY_REG(reg_cmd18_wrap_sel, (u32)ddrp_map[16]); // RASB
	SET_INNOPHY_REG(reg_cmd19_wrap_sel, (u32)ddrp_map[17]); // BA0
	SET_INNOPHY_REG(reg_cmd20_wrap_sel, (u32)ddrp_map[18]); // BA1
	SET_INNOPHY_REG(reg_cmd21_wrap_sel, (u32)ddrp_map[19]); // BA2
	SET_INNOPHY_REG(reg_a_l_dm_bit_wrap_sel, (u32)ddrp_map[20]);
	SET_INNOPHY_REG(reg_a_l_dq0_bit_wrap_sel, (u32)ddrp_map[21]);
	SET_INNOPHY_REG(reg_a_l_dq1_bit_wrap_sel, (u32)ddrp_map[22]);
	SET_INNOPHY_REG(reg_a_l_dq2_bit_wrap_sel, (u32)ddrp_map[23]);
	SET_INNOPHY_REG(reg_a_l_dq3_bit_wrap_sel, (u32)ddrp_map[24]);
	SET_INNOPHY_REG(reg_a_l_dq4_bit_wrap_sel, (u32)ddrp_map[25]);
	SET_INNOPHY_REG(reg_a_l_dq5_bit_wrap_sel, (u32)ddrp_map[26]);
	SET_INNOPHY_REG(reg_a_l_dq6_bit_wrap_sel, (u32)ddrp_map[27]);
	SET_INNOPHY_REG(reg_a_l_dq7_bit_wrap_sel, (u32)ddrp_map[28]);
	SET_INNOPHY_REG(reg_a_h_dm_bit_wrap_sel, (u32)ddrp_map[29]);
	SET_INNOPHY_REG(reg_a_h_dq0_bit_wrap_sel, (u32)ddrp_map[30]);
	SET_INNOPHY_REG(reg_a_h_dq1_bit_wrap_sel, (u32)ddrp_map[31]);
	SET_INNOPHY_REG(reg_a_h_dq2_bit_wrap_sel, (u32)ddrp_map[32]);
	SET_INNOPHY_REG(reg_a_h_dq3_bit_wrap_sel, (u32)ddrp_map[33]);
	SET_INNOPHY_REG(reg_a_h_dq4_bit_wrap_sel, (u32)ddrp_map[34]);
	SET_INNOPHY_REG(reg_a_h_dq5_bit_wrap_sel, (u32)ddrp_map[35]);
	SET_INNOPHY_REG(reg_a_h_dq6_bit_wrap_sel, (u32)ddrp_map[36]);
	SET_INNOPHY_REG(reg_a_h_dq7_bit_wrap_sel, (u32)ddrp_map[37]);

	dwc_debug("=============== DDR PHY WRAP =================\n");
	PRINT_DDRP(reg_cmd0_wrap_sel);
	PRINT_DDRP(reg_cmd1_wrap_sel);
	PRINT_DDRP(reg_cmd2_wrap_sel);
	PRINT_DDRP(reg_cmd3_wrap_sel);
	PRINT_DDRP(reg_cmd4_wrap_sel);
	PRINT_DDRP(reg_cmd5_wrap_sel);
	PRINT_DDRP(reg_cmd6_wrap_sel);
	PRINT_DDRP(reg_cmd7_wrap_sel);
	PRINT_DDRP(reg_cmd8_wrap_sel);
	PRINT_DDRP(reg_cmd9_wrap_sel);
	PRINT_DDRP(reg_cmd10_wrap_sel);
	PRINT_DDRP(reg_cmd11_wrap_sel);
	PRINT_DDRP(reg_cmd12_wrap_sel);
	PRINT_DDRP(reg_cmd13_wrap_sel);
	PRINT_DDRP(reg_cmd16_wrap_sel);
	PRINT_DDRP(reg_cmd17_wrap_sel);
	PRINT_DDRP(reg_cmd18_wrap_sel);
	PRINT_DDRP(reg_cmd19_wrap_sel);
	PRINT_DDRP(reg_cmd20_wrap_sel);
	PRINT_DDRP(reg_cmd21_wrap_sel);
	PRINT_DDRP(reg_a_l_dm_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq0_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq1_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq2_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq3_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq4_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq5_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq6_bit_wrap_sel);
	PRINT_DDRP(reg_a_l_dq7_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dm_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq0_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq1_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq2_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq3_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq4_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq5_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq6_bit_wrap_sel);
	PRINT_DDRP(reg_a_h_dq7_bit_wrap_sel);
}

static void ddrp_init(unsigned int ddrc_reset)
{
	int data = 0;

	SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);
	SET_INNOPHY_REG(reg_channel_en, DDRP_REG_CHANNEL_EN);
	SET_INNOPHY_REG(CWL_FRE_OP0, DDRP_CWL_FRE_OP0);
	SET_INNOPHY_REG(CL_FRE_OP0, DDRP_CL_FRE_OP0);
	SET_INNOPHY_REG(AL_FRE_OP0, DDRP_AL_FRE_OP0);
	SET_INNOPHY_REG(reg_phy_trfc, DDRP_REG_PHY_TRFC);
	SET_INNOPHY_REG(reg_phy_trefi, DDRP_REG_PHY_TREFI);
	SET_INNOPHY_REG(mem_select_t, DDRP_MEM_SELECT_T);

	SET_INNOPHY_REG(reg_pllpostdiven_fsp0, DDRP_REG_PLLPOSTDIVEN);
	SET_INNOPHY_REG(reg_pllpostdiven_fsp1, DDRP_REG_PLLPOSTDIVEN);
	SET_INNOPHY_REG(reg_pllpostdiven_fsp2, DDRP_REG_PLLPOSTDIVEN);
	SET_INNOPHY_REG(reg_pllpostdiven_fsp3, DDRP_REG_PLLPOSTDIVEN);
	SET_INNOPHY_REG(reg_pllpostdiv_fsp0, DDRP_REG_PLLPOSTDIV);
	SET_INNOPHY_REG(reg_pllpostdiv_fsp1, DDRP_REG_PLLPOSTDIV);
	SET_INNOPHY_REG(reg_pllpostdiv_fsp2, DDRP_REG_PLLPOSTDIV);
	SET_INNOPHY_REG(reg_pllpostdiv_fsp3, DDRP_REG_PLLPOSTDIV);

	SET_INNOPHY_REG(reg_pllcpp_bias_dqcmd, 0x4); // inno: 获得更大带宽
	SET_INNOPHY_REG(reg_pllcpi_bias_fsp0, 0x5); // inno: 获得较好的jitter性能
	SET_INNOPHY_REG(reg_pllcpi_bias_fsp1, 0x5); // inno: 获得较好的jitter性能
	SET_INNOPHY_REG(reg_pllcpi_bias_fsp2, 0x5); // inno: 获得较好的jitter性能
	SET_INNOPHY_REG(reg_pllcpi_bias_fsp3, 0x5); // inno: 获得较好的jitter性能

	dwc_debug("=============== DDR PHY Pll Config ===========\n");
	PRINT_DDRP(reg_pllpostdiven_fsp0);
	PRINT_DDRP(reg_pllpostdiven_fsp1);
	PRINT_DDRP(reg_pllpostdiven_fsp2);
	PRINT_DDRP(reg_pllpostdiven_fsp3);
	PRINT_DDRP(reg_pllpostdiv_fsp0);
	PRINT_DDRP(reg_pllpostdiv_fsp1);
	PRINT_DDRP(reg_pllpostdiv_fsp2);
	PRINT_DDRP(reg_pllpostdiv_fsp3);

#if (!defined(CONFIG_PRJ007) && !defined(CONFIG_PRJ008A) && !defined(CONFIG_PRJ009A))
	if ((gd->arch.gi->soc.xburst.PRJ008 || gd->arch.gi->soc.xburst.PRJ009) && \
	 (0x44 != gd->arch.gi->soc.xburst.soc_version))
		ddrp_map_set();
#endif

	// SET_INNOPHY_REG(reg_a_l_rxen_lp4, 0x0);
	// SET_INNOPHY_REG(reg_a_h_rxen_lp4, 0x0);

	ddrc_reset &= ~(0x10); /* ddrc reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);
	data = ddrc_readl(DFIMISC);
	data |= 0x20;
	ddrc_writel(DFIMISC, data);

	dwc_debug("wait_dfi_init_complete:\n");
	while (!(ddrc_readl(DFISTAT) & 0x1))
		;

	dwc_debug("INNO PHY DDR DFI complete...\n");
	data = ddrc_readl(DFIMISC);
	data &= ~(1 << 5);
	ddrc_writel(DFIMISC, data);
}

static void ddrp_set_drv_odt(unsigned int *p)
{
	SET_INNOPHY_REG(reg_a_l_abutodtpudq_reg,    p[ODT_PU]);    // [ 7: 0]ODT pull up     The bit[5:0] of the ODT pull-up resistance of byte0.
	SET_INNOPHY_REG(reg_a_h_abutodtpudq_reg,    p[ODT_PU]);    // [15: 8]ODT pull up     The bit[5:0] of the ODT pull-up resistance of byte1.
	SET_INNOPHY_REG(reg_a_l_abutodtpddq_reg,    p[ODT_PD]);    // [ 7: 0]ODT pull down   The bit[5:0] of the ODT pull-down resistance of byte0.
	SET_INNOPHY_REG(reg_a_h_abutodtpddq_reg,    p[ODT_PD]);    // [15: 8]ODT pull down   The bit[5:0] of the ODT pull-down resistance of byte1.
	SET_INNOPHY_REG(reg_cmd_abutprcomp_reg,     p[CMD_RC_PU]); // [ 7: 0]CMD pull up     The bit[5:0] of the pull-up resistance of CMD except CK.
	SET_INNOPHY_REG(reg_cmd_abutnrcomp_reg,     p[CMD_RC_PD]); // [ 7: 0]CMD pull down   The bit[5:0] of the pull-down resistance of CMD except CK.
	SET_INNOPHY_REG(reg_cmd_abutprcomp_ck0_reg, p[CLK_RC_PU]); // [ 7: 0]CK0 pull up     The bit[5:0] of the pull-up resistance of CK.
	SET_INNOPHY_REG(reg_cmd_abutnrcomp_ck0_reg, p[CLK_RC_PD]); // [ 7: 0]CK0 pull down   The bit[5:0] of the pull-down resistance of CK.
	SET_INNOPHY_REG(reg_a_l_abutprcompdq_reg,   p[DQX_RC_PU]); // [ 7: 0]DQ  pull up     The bit[5:0] of the driver pull-up resistance of byte0.
	SET_INNOPHY_REG(reg_a_h_abutprcompdq_reg,   p[DQX_RC_PU]); // [15: 8]DQ  pull up     The bit[5:0] of the driver pull-up resistance of byte1.
	SET_INNOPHY_REG(reg_a_l_abutnrcompdq_reg,   p[DQX_RC_PD]); // [ 7: 0]DQ  pull down   The bit[5:0] of the driver pull-down resistance of byte0.
	SET_INNOPHY_REG(reg_a_h_abutnrcompdq_reg,   p[DQX_RC_PD]); // [15: 8]DQ  pull down   The bit[5:0] of the driver pull-down resistance of byte1.

	dwc_debug("=============== DDR IO Drive Strength ========\n");
	PRINT_DDRP(reg_a_l_abutodtpudq_reg);
	PRINT_DDRP(reg_a_h_abutodtpudq_reg);
	PRINT_DDRP(reg_a_l_abutodtpddq_reg);
	PRINT_DDRP(reg_a_h_abutodtpddq_reg);
	PRINT_DDRP(reg_cmd_abutprcomp_reg);
	PRINT_DDRP(reg_cmd_abutnrcomp_reg);
	PRINT_DDRP(reg_cmd_abutprcomp_ck0_reg);
	PRINT_DDRP(reg_cmd_abutnrcomp_ck0_reg);
	PRINT_DDRP(reg_a_l_abutprcompdq_reg);
	PRINT_DDRP(reg_a_h_abutprcompdq_reg);
	PRINT_DDRP(reg_a_l_abutnrcompdq_reg);
	PRINT_DDRP(reg_a_h_abutnrcompdq_reg);
}

static void ddrc_set_port_priority()
{
	unsigned int port = 0, val = 0;

	/* port aging */
	/* ISP port high */
	port = 0;
	val = ddrc_readl(DDRCAPB_BASE + (0x404 + 0xb0 * port));
	val |= ((0 << 13) | (1 << 12));
	val &= ~(0x3ff);
	ddrc_writel(DDRCAPB_BASE + (0x404 + 0xb0 * port), val);
	dwc_debug("port0 read       %x\n", ddrc_readl(DDRCAPB_BASE + (0x404 + 0xb0 * port)));

	val = ddrc_readl(DDRCAPB_BASE + (0x408 + 0xb0 * port));
	val |= ((0 << 13) | (1 << 12));
	val &= ~(0x3ff);
	ddrc_writel(DDRCAPB_BASE + (0x408 + 0xb0 * port), val);
	dwc_debug("port0 write       %x\n", ddrc_readl(DDRCAPB_BASE + (0x408 + 0xb0 * port)));
	/* CPU port high*/
	port = 6;
	val = ddrc_readl(DDRCAPB_BASE + (0x404 + 0xb0 * port));
	val |= ((0 << 13) | (1 << 12));
	val &= ~(0x3ff);
	ddrc_writel(DDRCAPB_BASE + (0x404 + 0xb0 * port), val);
	dwc_debug("port6 read       %x\n", ddrc_readl(DDRCAPB_BASE + (0x404 + 0xb0 * port)));

	val = ddrc_readl(DDRCAPB_BASE + (0x408 + 0xb0 * port));
	val |= ((0 << 13) | (1 << 12));
	val &= ~(0x3ff);
	ddrc_writel(DDRCAPB_BASE + (0x408 + 0xb0 * port), val);
	dwc_debug("port6 write       %x\n", ddrc_readl(DDRCAPB_BASE + (0x408 + 0xb0 * port)));

	/* VPU port high*/
	port = 4;
	val = 0x500d;
	ddrc_writel(DDRCAPB_BASE + (0x404 + 0xb0 * port), val);
	dwc_debug("port4 read       %x\n", ddrc_readl(DDRCAPB_BASE + (0x404 + 0xb0 * port)));

	ddrc_writel(DDRCAPB_BASE + (0x408 + 0xb0 * port), val);
	dwc_debug("port4 write       %x\n", ddrc_readl(DDRCAPB_BASE + (0x408 + 0xb0 * port)));

	/* map_region: 13~15 HPR; 0~12 LPR */
	for(port = 0; port < 7; port++){
		if(port == 5)
			continue;
		val = ddrc_readl(DDRCAPB_BASE + (0x494 + 0xb0 * port));
		val |= ((2 << 20) | (0 << 16) | 12);
		ddrc_writel(DDRCAPB_BASE + (0x494 + 0xb0 * port), val);
	}

	/* ar/w qos: CPU 15; ISP 14; VPU 13 */
	if(gd->arch.gi->soc.xburst.PRJ007)
	{
		writel(0xee, QOS_BASE + 0x30); //ISP 14
		writel(0xffdd, QOS_BASE + 0x70); //CPU 15, VPU 13
	}

}

static void ddrc_dfi_init()
{
	unsigned int ddrc_reset = 0;
	unsigned int p[INDEX_EN] = {0}; //ddr parameter
	unsigned char gate_isp, gate_vpu, gate_ivdc, gate_tnpu;

	/* save gate status, 0=open, 1=close */
	gate_isp = READ_INNOPHY_REG2((IO_BASE + 0x20), 19, 19);
	gate_vpu = READ_INNOPHY_REG2((IO_BASE + 0x20), 28, 28);
	gate_ivdc = READ_INNOPHY_REG2((IO_BASE + 0x28), 03, 03);
	gate_tnpu = READ_INNOPHY_REG2((IO_BASE + 0x28), 11, 11);

	/* open closed gates for ddr init */
	if (gate_isp)
		SET_INNOPHY_REG2((IO_BASE + 0x20), 19, 19, 0); /* ISP */
	if (gate_vpu)
		SET_INNOPHY_REG2((IO_BASE + 0x20), 28, 28, 0); /* VPU */
	if (gate_ivdc)
		SET_INNOPHY_REG2((IO_BASE + 0x28), 03, 03, 0); /* IVDC */
	if (gate_tnpu)
		SET_INNOPHY_REG2((IO_BASE + 0x28), 11, 11, 0); /* TNPU */

	/* ddrc&p soft reset */
	ddrc_reset = readl(CPM_BASE + CPM_SRBC0);
	ddrc_reset |= 0x18; /* bit3/4 apb reset; ddrc & ddrp soft reset */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);

	udelay(500);
	ddrc_reset &= ~(0x8); /* apb reset ok */
	writel(ddrc_reset, CPM_BASE + CPM_SRBC0);
	udelay(500);

	/* Start ddr control initialization */
	ddrc_writel(SWCTLSTATIC, 0x1);
	ddrc_writel(SWCTL, 0x0);

	get_ddr_par(p, sizeof(p)); // ddr parameter in efuse
	ddrc_init(p[KGD_RTT_DIC]);
	sys_ddrc_dump();
	ddrp_init(ddrc_reset);
	/* ODT & skip training set */
	ddrp_set_drv_odt(p);
	ddrp_trining(p[KGD_RTT_DIC]);

	ddrc_set_port_priority();

	/* restore gate status */
	if (gate_isp)
		SET_INNOPHY_REG2((IO_BASE + 0x20), 19, 19, 1); /* ISP */
	if (gate_vpu)
		SET_INNOPHY_REG2((IO_BASE + 0x20), 28, 28, 1); /* VPU */
	if (gate_ivdc)
		SET_INNOPHY_REG2((IO_BASE + 0x28), 03, 03, 1); /* IVDC */
	if (gate_tnpu)
		SET_INNOPHY_REG2((IO_BASE + 0x28), 11, 11, 1); /* TNPU */

	ddrc_writel(SWCTLSTATIC, 0x0);
	ddrc_writel(SWCTL, 0x1);
	/* DDR controller initialization complete */
}

static void jz_init_ddr_info(void)
{
// match kgd
#define X(kgd_name, timing_version, efuse_ddrpar, ddrp_wrap, kgd_type, kgd_id) \
	case (kgd_name):                                                           \
		gd->arch.gi->ddr_config.ddr_par.ddr_timing_v = timing_version;         \
		gd->arch.gi->ddr_config.ddr_par.efuse_ddrpar_v = efuse_ddrpar;         \
		gd->arch.gi->ddr_config.ddr_par.ddrp_wrap_v = ddrp_wrap;               \
		break;

#define DEF_X(timing_version, efuse_ddrpar, ddrp_wrap)                         \
	default:                                                                   \
		gd->arch.gi->ddr_config.ddr_par.ddr_timing_v = timing_version;         \
		gd->arch.gi->ddr_config.ddr_par.efuse_ddrpar_v = efuse_ddrpar;         \
		gd->arch.gi->ddr_config.ddr_par.ddrp_wrap_v = ddrp_wrap;               \
		break;


	switch (gd->arch.gi->soc.xburst.kgd_type)
	{
#ifdef CONFIG_DDR_TYPE_DDR3
		case TYPE_DDR3:
			switch (gd->arch.gi->soc.kgd.info)
			{
				DDR3_CONFIG_LIST
				DEF_X(CONFIG_DDR3_DEF_TIMING, CONFIG_DDR3_DEF_DDRPAR, CONFIG_DDR3_DEF_DDRP_WRAP)
			}
			break;
#endif

#ifdef CONFIG_DDR_TYPE_DDR2
		case TYPE_DDR2:
			switch (gd->arch.gi->soc.kgd.info)
			{
				DDR2_CONFIG_LIST
				DEF_X(CONFIG_DDR2_DEF_TIMING, CONFIG_DDR2_DEF_DDRPAR, CONFIG_DDR2_DEF_DDRP_WRAP)
			}
			break;
#endif

#ifdef CONFIG_DDR_TYPE_LPDDR3
		case TYPE_LPDDR3:
			switch (gd->arch.gi->soc.kgd.info)
			{
				LPDDR3_CONFIG_LIST
				DEF_X(CONFIG_LPDDR3_DEF_TIMING, CONFIG_LPDDR3_DEF_DDRPAR, CONFIG_LPDDR3_DEF_DDRP_WRAP)
			}
			break;
#endif
		default:
			debug("Unknown DDR_TYPE[%x].\n", gd->arch.gi->soc.xburst.kgd_type);
			break;
	}
#undef X
#undef DEF_X

#if defined(CONFIG_DDR_GPIO_SELECT)
		jz_ddr_match();
#endif

#if defined(CONFIG_DDR_PARAMS_STRUCT)
	get_ddr_params_normal();
#else
	gd->arch.gi->ddr_config.ddr_par.ddr_timing_v = DDR_TIMING_V;
#endif

	gd->arch.gi->ddrfreq = (DDR_FREQ / 100000) / 2 * 100000; // PRJ ddrc/ddrp 和 ddr_kgd 频率是1:2关系
	debug("%s %x %x\n", DDR_NAME, gd->arch.gi->soc.d32, gd->arch.gi->ddr_config.d32);
}

static void jz_init_soc_info(void)
{
#ifndef CONFIG_DDR_ID
#define CONFIG_DDR_ID 0x0
#endif
#ifndef CONFIG_SOC_VERSION
#define CONFIG_SOC_VERSION 0x0
#endif

	gd->arch.gi->soc.d32 = 0;
	gd->arch.gi->ddr_config.d32 = 0;
	switch (CONFIG_PRJ_SOCID_INFO)
	{
		case CONFIG_SOCID_PRJ007:
			gd->arch.gi->soc.xburst.PRJ007 = 1;
			gd->arch.gi->soc.xburst.kgd_id = CONFIG_PRJ007_KGD_ID ? CONFIG_PRJ007_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = CONFIG_PRJ007_SOC_VERSION ? CONFIG_PRJ007_SOC_VERSION : CONFIG_SOC_VERSION;
			break;
		case CONFIG_SOCID_PRJ008:
			gd->arch.gi->soc.xburst.PRJ008 = 1;
			gd->arch.gi->soc.xburst.kgd_id = CONFIG_PRJ008_KGD_ID ? CONFIG_PRJ008_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = CONFIG_PRJ008_SOC_VERSION ? CONFIG_PRJ008_SOC_VERSION : CONFIG_SOC_VERSION;
			break;
		case CONFIG_SOCID_PRJ009:
			gd->arch.gi->soc.xburst.kgd_id = CONFIG_PRJ007_KGD_ID ? CONFIG_PRJ007_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = CONFIG_PRJ007_SOC_VERSION ? CONFIG_PRJ007_SOC_VERSION : CONFIG_SOC_VERSION;
#ifdef CONFIG_PRJ009
			gd->arch.gi->soc.xburst.PRJ009 = 1;
#elif defined(CONFIG_PRJ010)
			gd->arch.gi->soc.xburst.PRJ010 = 1;
#else
			if(gd->arch.gi->soc.xburst.soc_version && !(gd->arch.gi->soc.xburst.soc_version & 0xf0))
				gd->arch.gi->soc.xburst.PRJ010 = 1;
			else
				gd->arch.gi->soc.xburst.PRJ009 = 1;
#endif
			break;
		default:
			break;
	}

#if defined(CONFIG_DDR_PARAMS_STRUCT)
// match soc type/version
#define X(name, type, soc_id)    case soc_id: gd->arch.gi->soc.xburst.kgd_type = type; break;
	switch (gd->arch.gi->soc.xburst.soc_version)
	{
		SOC_CONFIG_LIST
		default:
			printf("Unknown SOC_VERSION[%x].\n", gd->arch.gi->soc.xburst.soc_version);
			gd->arch.gi->soc.xburst.kgd_type = TYPE_DDR2;
			break;
	}
#undef X
#else
	if(!gd->arch.gi->soc.xburst.kgd_type)
		gd->arch.gi->soc.xburst.kgd_type = DDR_TYPE;
#endif
}

/* DDR sdram init */
void sdram_init(void)
{
	unsigned int rate = gd->arch.gi->ddrfreq;
	int type;

	printf("sdram init start\n");
	get_ddr_type();
#ifndef CONFIG_FPGA
	clk_set_rate(DDR, gd->arch.gi->ddrfreq);
	rate = clk_get_rate(DDR);
#endif
	printf("%s\n", DDR_NAME);
	printf("DDR clk rate %d\n", rate * 2);

	ddrc_dfi_init();
	printf("sdram init Finished\n");
}

void jz_init_soc_ddr_info(void)
{
	jz_init_soc_info();
	jz_init_ddr_info();
}

phys_size_t initdram(int board_type)
{
	jz_init_soc_ddr_info();
	return DDR_SIZE;
}
