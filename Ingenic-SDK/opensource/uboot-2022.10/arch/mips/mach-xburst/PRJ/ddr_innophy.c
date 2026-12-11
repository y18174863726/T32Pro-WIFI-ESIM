// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
 * Author: Keven <keven.ywhan@ingenic.com>
 */

#include <config.h>
#include <common.h>
#include <linux/delay.h>
#include <ddr/ddr_common.h>
#include <ddr/ddrc.h>
#include <asm/io.h>
#include <asm/arch/clk.h>
#include <asm/arch/cpm.h>
#include "ddr_config.h"
#include <generated/ddr_reg_values.h>

DECLARE_GLOBAL_DATA_PTR;

/* ginfo 定义于 spl.c(.data), SPL 与 proper 共用同一份 */
extern struct global_info ginfo;

extern const unsigned char *efuse_ddrpmap_get(void);

static void sys_ddrc_dump(void)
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

#ifdef CONFIG_DDR_SOFT_TRAIN
static void ddrp_training_read_calib_bypass(void)
{

	SET_INNOPHY_REG(reg_train_reg_update_en, 0x1);

	SET_INNOPHY_REG(reg_a_l_rxmen0_delay_bp, READ_INNOPHY_REG(reg_a_l_cycsel));
	SET_INNOPHY_REG(reg_a_l_rxmen0_ophsel_bp, READ_INNOPHY_REG(reg_a_l_ophsel));
	SET_INNOPHY_REG(reg_a_l_rxmen0_sdlltap_bp, READ_INNOPHY_REG(reg_a_l_dllsel));
	SET_INNOPHY_REG(reg_a_h_rxmen0_delay_bp, READ_INNOPHY_REG(reg_a_h_cycsel));
	SET_INNOPHY_REG(reg_a_h_rxmen0_ophsel_bp, READ_INNOPHY_REG(reg_a_h_ophsel));
	SET_INNOPHY_REG(reg_a_h_rxmen0_sdlltap_bp, READ_INNOPHY_REG(reg_a_h_dllsel));

	SET_INNOPHY_REG(reg_calib_freq_update, 0x1);
	udelay(1);
	SET_INNOPHY_REG(reg_calib_freq_update, 0x0);
	SET_INNOPHY_REG(reg_calib_bypass, 0x1);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);

}

static void ddrp_training_read_train_bypass(u32 dqs0, u32 dqs1, u32 dq)
{
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x1);

	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, dqs0);
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, dqs0);

	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, dqs1);
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, dqs1);

	SET_INNOPHY_REG(reg_a_l_cs0_dm_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq0_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq1_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq2_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq3_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq4_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq5_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq6_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq7_invdelayselrx, dq);

	SET_INNOPHY_REG(reg_a_h_cs0_dm_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq0_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq1_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq2_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq3_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq4_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq5_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq6_invdelayselrx, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq7_invdelayselrx, dq);

	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x1);
	udelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0x0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0x0);

	dwc_debug("================ Rx bypass ===================\n");
	PRINT_DDRP(reg_a_l_cs0_dqs_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dqs_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dm_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq0_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq1_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq2_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq3_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq4_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq5_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq6_invdelayselrx);
	PRINT_DDRP(reg_a_l_cs0_dq7_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dm_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq0_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq1_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq2_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq3_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq4_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq5_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq6_invdelayselrx);
	PRINT_DDRP(reg_a_h_cs0_dq7_invdelayselrx);
}

#if 0
static void ddrp_training_write_train_bypass_dqs(u32 dqs0, u32 dqs1)
{
	SET_INNOPHY_REG(reg_train_reg_update_en, 1);

	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel, dqs0);  // rx dqs0
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelaysel, dqs0); // rx dqsb0
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel, dqs1);  // rx dqs1
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelaysel, dqs1); // rx dqsb1

	SET_INNOPHY_REG(reg_wl_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_wl_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);

	dwc_debug("================ Tx bypass ===================\n");
	PRINT_DDRP(reg_a_l_cs0_dqs_invdelaysel);
	PRINT_DDRP(reg_a_h_cs0_dqs_invdelaysel);
}
#endif

static void ddrp_training_write_train_bypass_dq(u32 dq)
{
	SET_INNOPHY_REG(reg_train_reg_update_en, 1);

	SET_INNOPHY_REG(reg_a_l_cs0_dm_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq0_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq1_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq2_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq3_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq4_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq5_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq6_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_l_cs0_dq7_invdelaysel, dq);

	SET_INNOPHY_REG(reg_a_h_cs0_dm_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq0_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq1_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq2_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq3_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq4_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq5_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq6_invdelaysel, dq);
	SET_INNOPHY_REG(reg_a_h_cs0_dq7_invdelaysel, dq);

	SET_INNOPHY_REG(reg_wl_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_wl_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);

	PRINT_DDRP(reg_a_l_cs0_dm_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq0_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq1_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq2_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq3_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq4_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq5_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq6_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq7_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dm_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq0_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq1_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq2_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq3_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq4_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq5_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq6_invdelaysel);
	PRINT_DDRP(reg_a_l_cs0_dq7_invdelaysel);
	dwc_debug("==============================================\n");
}
#endif

#ifdef CONFIG_DDR_HARDWARE_TRAIN
static void ddrp_training_write_leveling(void)
{
	dwc_debug("=============== Write Leveling ===============\n");
	/* write_leveling */
	SET_INNOPHY_REG(reg_wlcs_sel, 0x2);
#ifdef CONFIG_DDR_TYPE_DDR3
	// For DDR3/4, bit[13:0] should keep the same value with MR1[13:0],and this register[15:14] should be set to 2’b01.
	SET_INNOPHY_REG(reg_wl_loadmode, ((DDRC_INIT3 & 0x3fff) | (1 << 14)));
#elif defined(CONFIG_DDR_TYPE_LPDDR3)
	// For LPDDR3/4(X), bit[7:0] should keep the same value with the MR2[7:0],bit[15:8] should be set to 8’h0.
	SET_INNOPHY_REG(reg_wl_loadmode, (DDRC_INIT3 & 0xff));
#endif

	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
	SET_INNOPHY_REG(reg_wl_enable, 0x1);
	dwc_debug("wait_write_leveling_done:\n");
	BNE_INNOPHY_REG(wl_done_byte, 0x3);
	dwc_debug("wait_write_leveling2_done:\n");
	BNE_INNOPHY_REG(reg_wl_end, 0x1);
	SET_INNOPHY_REG(reg_wl_enable, 0x0);
	SET_INNOPHY_REG(reg_wlcs_sel, 0x0);

	PRINT_DDRP(reg_a_l_tdqs_invdelaysel0);
	PRINT_DDRP(reg_a_h_tdqs_invdelaysel0);
}

static void ddrp_training_read_training(void)
{
	dwc_debug("=============== Read Training ================\n");
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
	SET_INNOPHY_REG(reg_rdtrain_cs_sel, 0x2);
	SET_INNOPHY_REG(reg_a_l_rd_train_dqs_default, 0x1f);
	SET_INNOPHY_REG(reg_a_h_rd_train_dqs_default, 0x1f);
	SET_INNOPHY_REG(reg_dq_rd_train_en, 0x1);
	dwc_debug("wait_read_training_done:   \n");
	BNE_INNOPHY_REG(train_true_done, 0x1);

	PRINT_DDRP(reg_train_error_for_rd_byte);

	SET_INNOPHY_REG(reg_dq_rd_train_en, 0x0);
	SET_INNOPHY_REG(reg_rd_train_dqs_range_bypass, 0x0);
	SET_INNOPHY_REG(reg_rdtrain_cs_sel, 0x0);
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);

	PRINT_DDRP(reg_a_l_train_min_for_rd_dqs);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq0);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq1);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq2);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq3);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq4);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq5);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq6);
	PRINT_DDRP(reg_a_l_train_min_for_rd_dq7);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dqs);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq0);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq1);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq2);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq3);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq4);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq5);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq6);
	PRINT_DDRP(reg_a_h_train_min_for_rd_dq7);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dqs);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq0);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq1);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq2);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq3);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq4);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq5);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq6);
	PRINT_DDRP(reg_a_l_train_max_for_rd_dq7);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dqs);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq0);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq1);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq2);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq3);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq4);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq5);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq6);
	PRINT_DDRP(reg_a_h_train_max_for_rd_dq7);
}

static void ddrp_training_write_training(void)
{
	dwc_debug("=============== Write Training ===============\n");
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
	SET_INNOPHY_REG(reg_dq_wr_train_auto, 0x0); // must set to 0 after write training
	SET_INNOPHY_REG(reg_wr_train_dqs_default_bypass, 0x0);
	SET_INNOPHY_REG(reg_wrtrain_cs_sel, 0x0);
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);

	PRINT_DDRP(train_step1_error);
	PRINT_DDRP(train_step2_error);
	PRINT_DDRP(train_step2_error);
	PRINT_DDRP(reg_wr_train_error_byte);

	PRINT_DDRP(reg_a_l_train_min_for_dqs);
	PRINT_DDRP(reg_a_l_train_min_for_dq0);
	PRINT_DDRP(reg_a_l_train_min_for_dq1);
	PRINT_DDRP(reg_a_l_train_min_for_dq2);
	PRINT_DDRP(reg_a_l_train_min_for_dq3);
	PRINT_DDRP(reg_a_l_train_min_for_dq4);
	PRINT_DDRP(reg_a_l_train_min_for_dq5);
	PRINT_DDRP(reg_a_l_train_min_for_dq6);
	PRINT_DDRP(reg_a_l_train_min_for_dq7);
	PRINT_DDRP(reg_a_h_train_min_for_dqs);
	PRINT_DDRP(reg_a_h_train_min_for_dq0);
	PRINT_DDRP(reg_a_h_train_min_for_dq1);
	PRINT_DDRP(reg_a_h_train_min_for_dq2);
	PRINT_DDRP(reg_a_h_train_min_for_dq3);
	PRINT_DDRP(reg_a_h_train_min_for_dq4);
	PRINT_DDRP(reg_a_h_train_min_for_dq5);
	PRINT_DDRP(reg_a_h_train_min_for_dq6);
	PRINT_DDRP(reg_a_h_train_min_for_dq7);
	PRINT_DDRP(reg_a_l_train_max_for_dqs);
	PRINT_DDRP(reg_a_l_train_max_for_dq0);
	PRINT_DDRP(reg_a_l_train_max_for_dq1);
	PRINT_DDRP(reg_a_l_train_max_for_dq2);
	PRINT_DDRP(reg_a_l_train_max_for_dq3);
	PRINT_DDRP(reg_a_l_train_max_for_dq4);
	PRINT_DDRP(reg_a_l_train_max_for_dq5);
	PRINT_DDRP(reg_a_l_train_max_for_dq6);
	PRINT_DDRP(reg_a_l_train_max_for_dq7);
	PRINT_DDRP(reg_a_h_train_max_for_dqs);
	PRINT_DDRP(reg_a_h_train_max_for_dq0);
	PRINT_DDRP(reg_a_h_train_max_for_dq1);
	PRINT_DDRP(reg_a_h_train_max_for_dq2);
	PRINT_DDRP(reg_a_h_train_max_for_dq3);
	PRINT_DDRP(reg_a_h_train_max_for_dq4);
	PRINT_DDRP(reg_a_h_train_max_for_dq5);
	PRINT_DDRP(reg_a_h_train_max_for_dq6);
	PRINT_DDRP(reg_a_h_train_max_for_dq7);
}
#endif

static void ddrp_dqs_calibration(void)
{
	dwc_debug("=============== Calibration ==================\n");
	// The related registers hold default value
	/* dqs_gating（calibration） */
	SET_INNOPHY_REG(reg_phy_refresh_en, 0x1);
	SET_INNOPHY_REG(reg_calcs_sel, 0x2); // choose rank0
	SET_INNOPHY_REG(reg_start_calib, 0x1);

	dwc_debug("wait_dqs_gating_done1:\n");
	BNE_INNOPHY_REG(calib_end, 0x1);

	dwc_debug("wait_dqs_gating_done2:\n");
	BNE_INNOPHY_REG(calib_done_byte, 0x3);
	PRINT_DDRP(calib_error);

	SET_INNOPHY_REG(reg_phy_refresh_en, 0x0);
	SET_INNOPHY_REG(reg_start_calib, 0x0);
	SET_INNOPHY_REG(reg_calcs_sel, 0x0);
	PRINT_DDRP(reg_a_l_cycsel);
	PRINT_DDRP(reg_a_l_ophsel);
	PRINT_DDRP(reg_a_l_dllsel);
	PRINT_DDRP(reg_a_h_cycsel);
	PRINT_DDRP(reg_a_h_ophsel);
	PRINT_DDRP(reg_a_h_dllsel);
}

#ifdef CONFIG_DDR_SOFT_TRAIN
static int ddr_mem_pattern(void)
{
	volatile u32 tmp = 0;
	u32 tmp_data = 0, ret = 0;
	u32 td = 0xa0000080;

	for (tmp = 0xa0000000; tmp < 0xa0000020; tmp += 0x4)
	{
		td = tmp;
		*(u32 *)tmp = td;

		tmp_data = *(u32 *)tmp;
		if (tmp_data != td)
		{
			return -1;
		}
	}

	return ret;
}

static void ddrp_training_soft_read_train(u32 dq)
{
	u32 min = 0xff, max = 0, med = 0x55, width = 0;
	u32 dqs = 0;

	ddrp_training_read_train_bypass(dqs, dqs, dq);

	for (dqs = 0; dqs <= 0x7f; dqs++)
	{
		SET_INNOPHY_REG(reg_train_reg_update_en, 1);
		SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, dqs);  // rx dqs0
		SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, dqs); // rx dqsb0
		SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, dqs);  // rx dqs1
		SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, dqs); // rx dqsb1
		SET_INNOPHY_REG(reg_rd_train_freq_update, 1);
		udelay(1);
		SET_INNOPHY_REG(reg_rd_train_freq_update, 0);
		SET_INNOPHY_REG(reg_train_reg_update_en, 0);

		if (!ddr_mem_pattern())
		{
			width++;
			max = dqs;
			if (0xff == min)
				min = dqs;
		}
	}
	if (0xff == min)
		min = 0;
	med = min + width / 2;

	dwc_debug("read soft training 0x%x  min %x  max %x\n", med, min, max);

	SET_INNOPHY_REG(reg_train_reg_update_en, 1);
	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, med);  // rx dqs0
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, med); // rx dqsb0
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, med);  // rx dqs1
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, med); // rx dqsb1
	SET_INNOPHY_REG(reg_rd_train_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);
}

static void ddrp_training_soft_write_train(void)
{
	u32 min = 0xff, max = 0, med = 0x7, width = 0;
	u32 dqs = 0;

	SET_INNOPHY_REG(reg_wl_bypass, 1);
	for (dqs = 0; dqs <= 0xff; dqs++)
	{
		SET_INNOPHY_REG(reg_train_reg_update_en, 1);

		SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel, dqs);	// rx dqs0
		SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelaysel, dqs); // rx dqsb0
		SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel, dqs);	// rx dqs1
		SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelaysel, dqs); // rx dqsb1

		SET_INNOPHY_REG(reg_wl_freq_update, 1);
		udelay(1);
		SET_INNOPHY_REG(reg_wl_freq_update, 0);
		SET_INNOPHY_REG(reg_train_reg_update_en, 0);

		if (!ddr_mem_pattern())
		{
			width++;
			max = dqs;
			if (0xff == min)
				min = dqs;
		}
	}
	if (0xff == min)
		min = 0;
	med = min + width / 2;
	dwc_debug("write soft training 0x%x  min %x  max %x\n", med, min, max);

	SET_INNOPHY_REG(reg_train_reg_update_en, 1);

	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel, med);	// tx dqs0
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelaysel, med); // tx dqsb0
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel, med);	// tx dqs1
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelaysel, med); // tx dqsb1

	SET_INNOPHY_REG(reg_wl_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_wl_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);
}
#endif

static void ddrp_training(u32 *p)
{
	u32 stat = 0;

	ddrc_writel(PCTRL0, 0x1);
	ddrc_writel(PCTRL1, 0x1);
	ddrc_writel(PCTRL2, 0x1);
	ddrc_writel(PCTRL3, 0x1);
	ddrc_writel(PCTRL4, 0x1);
	ddrc_writel(PCTRL5, 0x1);
	ddrc_writel(PCTRL6, 0x1);

	SET_INNOPHY_REG(reg_dq_wr_train_auto, 0x0);

	stat = ddrc_readl(STAT);
	while (!(stat & 0x1))
	{
		stat = ddrc_readl(STAT);
	}

	if ((DDR_TYPE == TYPE_DDR3) || (DDR_TYPE == TYPE_LPDDR3))
		ddrp_training_write_leveling();

	ddrp_dqs_calibration();

	if ((DDR_TYPE == TYPE_DDR3) || (DDR_TYPE == TYPE_LPDDR3))
	{
		ddrp_training_read_training();
		ddrp_training_write_training();
	}
	else if ((DDR_TYPE == TYPE_DDR2) || (DDR_TYPE == TYPE_LPDDR2))
	{
		printf("DDR soft training ...\n");
		ddrp_training_read_calib_bypass();
		ddrp_training_soft_read_train(0x40);
		ddrp_training_write_train_bypass_dq(0x80);
		ddrp_training_soft_write_train();
	}
	dwc_debug("==============================================\n");
}

static void ddrc_init(u32 kgd_rtt_dic)
{
	u32 data = 0;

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

	if ((DDR_TYPE == TYPE_DDR2) || (DDR_TYPE == TYPE_LPDDR2))
		ddrc_writel(ODTCFG, DDRC_ODTCFG);

	data = ddrc_readl(SCHED);
	data &= (~(1 << 2));
	ddrc_writel(SCHED, data);
}

static const unsigned char ddrp_wrap[DDRPWRAP_NUM][38] = {
	DDRPWRAP_CONFIG_V1,
	DDRPWRAP_CONFIG_V2,
	DDRPWRAP_CONFIG_V3,
};

static inline const unsigned char *get_ddrp_map(unsigned char ddrp_wrap_v)
{
	return (DDRPWRAP_V0 == ddrp_wrap_v) ? NULL : ddrp_wrap[ddrp_wrap_v];
}

#define EN_EFUSE_DDRPMAP_V0 ((REG32(0xb3540274) >> 30) & 0x1)
static void ddrp_map_set(void)
{
	const unsigned char *ddrp_map;

	ddrp_map = efuse_ddrpmap_get();

	if(NULL == ddrp_map) // 为空代表使用 DDR Phy Default Config
	{
		if(EN_EFUSE_DDRPMAP_V0)
			return ;
		ddrp_map = get_ddrp_map(gd->arch.gi->ddr_config.ddr_par.ddrp_wrap_v);
		if(NULL == ddrp_map) // 为空代表使用 DDR Phy Default Config
			return ;
	}
	else
		printf("efuse success\n");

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

static void ddrp_init(u32 ddrc_reset)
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

	if (gd->arch.gi->soc.xburst.PRJ008 || gd->arch.gi->soc.xburst.PRJ009)
		ddrp_map_set();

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

static void ddrp_set_drv_odt(u32 *p)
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

static void ddrc_set_port_priority(void)
{
	u32 port = 0, val = 0;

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

	if(gd->arch.gi->soc.xburst.PRJ007)
	{
		/* ar/w qos: CPU 15; ISP 14; VPU 13 */
		writel(0xee, (void __iomem *)(QOS_BASE + 0x30)); //ISP 14
		writel(0xffdd, (void __iomem *)(QOS_BASE + 0x70)); //CPU 15, VPU 13
	}
}

static void ddrc_dfi_init(void)
{
	u32 ddrc_reset = 0;
	u32 p[INDEX_EN] = {0}; //ddr parameter
	u8 gate_isp, gate_vpu, gate_ivdc, gate_tnpu;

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
	ddrp_training(p);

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

/* DDR sdram init */
void sdram_init(void)
{
	u32 rate = 0;

	printf("sdram init start\n");

	get_ddr_type();
#ifndef CONFIG_FPGA
	_clk_set_rate(DDR, gd->arch.gi->ddrfreq);
	rate = _clk_get_rate(DDR);
#endif
	printf("DDR clk rate %d\n", rate * 2);
	
	ddrc_dfi_init();
	printf("sdram init Finished\n");
}

static void get_ddr_params_normal(void)
{
	unsigned int size = 0;
	unsigned int found = 0;
	unsigned int i = 0;
	unsigned int timing_version = gd->arch.gi->ddr_config.ddr_par.ddr_timing_v;

	size = ARRAY_SIZE(supported_ddr_reg_values);

	if (size == 1)
	{
		found = 1;
		global_reg_value = &supported_ddr_reg_values[0];
	}
	else
	{
		for (i = 0; i < size; i++)
		{
			global_reg_value = &supported_ddr_reg_values[i];
			if (timing_version == DDR_TIMING_V) // 根据timing_version匹配对应频率参数
			{
				found = 1;
				// printf("kgd name is %s\n", global_reg_value->h.name);
				break;
			}
		}
		if (!found)
		{
			printf("unknown kgd info %x\n", timing_version);
			while(1); //在 CONFIG_DDR_PARAMS_STRUCT模式下如果 unknown kgd info 直接停机
		}
	}
	// printf("global_reg_value %s\n", global_reg_value->h.name);
	// printf("use ddr freq %d\n", DDR_FREQ);
}


phys_size_t initdram(int board_type)
{
#ifndef CONFIG_DDR_ID
#define CONFIG_DDR_ID 0x0
#endif
#ifndef CONFIG_SOC_VERSION
#define CONFIG_SOC_VERSION 0x0
#endif

/* SoC ID */
#define JZ_DDRID_PRJ007         0xb3540230
#define JZ_DDRID_PRJ008         0xb354021c
#define JZ_SOCID_ADDRESS        0xb300002c
#define JZ_SOCID_PRJ007         0x10032004
#define JZ_SOCID_PRJ008         0x10033004
#define JZ_SOCID_PRJ009         0x10032005

#define JZ_PRJ_SOCID_INFO       REG32(JZ_SOCID_ADDRESS)

#define JZ_PRJ008_KGD_ID        ((REG32(JZ_DDRID_PRJ008) >> 16) & 0xff)
#define JZ_PRJ008_SOC_VERSION   ((REG32(JZ_DDRID_PRJ008) >> 24) & 0xff)

#define JZ_PRJ007_KGD_ID        (REG32(JZ_DDRID_PRJ007) & 0xff)
#define JZ_PRJ007_KGD_TYPE      (REG32(JZ_DDRID_PRJ007 + 0x8) & 0xff)
#define JZ_PRJ007_SOC_VERSION   ((REG32(JZ_DDRID_PRJ007 + 0x8) >> 24) & 0xff)

#define JZ_PRJ009_KGD_ID        JZ_PRJ007_KGD_ID
#define JZ_PRJ009_KGD_TYPE      JZ_PRJ007_KGD_TYPE
#define JZ_PRJ009_SOC_VERSION   JZ_PRJ007_SOC_VERSION


	gd->arch.gi->soc.d32 = 0;
	gd->arch.gi->ddr_config.d32 = 0;
	switch (JZ_PRJ_SOCID_INFO)
	{
		case JZ_SOCID_PRJ007:
			gd->arch.gi->soc.xburst.PRJ007 = 1;
			gd->arch.gi->soc.xburst.kgd_id = JZ_PRJ007_KGD_ID ? JZ_PRJ007_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = JZ_PRJ007_SOC_VERSION ? JZ_PRJ007_SOC_VERSION : CONFIG_SOC_VERSION;
			break;
		case JZ_SOCID_PRJ008:
			gd->arch.gi->soc.xburst.PRJ008 = 1;
			gd->arch.gi->soc.xburst.kgd_id = JZ_PRJ008_KGD_ID ? JZ_PRJ008_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = JZ_PRJ008_SOC_VERSION ? JZ_PRJ008_SOC_VERSION : CONFIG_SOC_VERSION;
			break;
		case JZ_SOCID_PRJ009:
			gd->arch.gi->soc.xburst.PRJ009 = 1;
			gd->arch.gi->soc.xburst.kgd_id = JZ_PRJ009_KGD_ID ? JZ_PRJ009_KGD_ID : CONFIG_DDR_ID;
			gd->arch.gi->soc.xburst.soc_version = JZ_PRJ009_SOC_VERSION ? JZ_PRJ009_SOC_VERSION : CONFIG_SOC_VERSION;
			break;
		default:
			break;
	}

// #if defined(JZ_DDR_PARAMS_STRUCT)
#if 1
// match soc type/version
#define X(name, type, soc_id)    case soc_id: gd->arch.gi->soc.xburst.kgd_type = type; break;
	switch (gd->arch.gi->soc.xburst.soc_version)
	{
		SOC_CONFIG_LIST
		default:
#ifndef CONFIG_PRJ_A
			printf("Unknown SOC_VERSION[%x].\n", gd->arch.gi->soc.xburst.soc_version);
#endif
			gd->arch.gi->soc.xburst.kgd_type = DDR_TYPE;
			break;
	}
#undef X
#else
	if(!gd->arch.gi->soc.xburst.kgd_type)
		gd->arch.gi->soc.xburst.kgd_type = DDR_TYPE;
#endif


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
				DEF_X(CFG_DDR3_DEF_TIMING, CFG_DDR3_DEF_DDRPAR, CFG_DDR3_DEF_DDRP_WRAP)
			}
			break;
#endif

#ifdef CONFIG_DDR_TYPE_DDR2
		case TYPE_DDR2:
			switch (gd->arch.gi->soc.kgd.info)
			{
				DDR2_CONFIG_LIST
				DEF_X(CFG_DDR2_DEF_TIMING, CFG_DDR2_DEF_DDRPAR, CFG_DDR2_DEF_DDRP_WRAP)
			}
			break;
#endif

#ifdef CONFIG_DDR_TYPE_LPDDR3
		case TYPE_LPDDR3:
			switch (gd->arch.gi->soc.kgd.info)
			{
				LPDDR3_CONFIG_LIST
				DEF_X(CFG_LPDDR3_DEF_TIMING, CFG_LPDDR3_DEF_DDRPAR, CFG_LPDDR3_DEF_DDRP_WRAP)
			}
			break;
#endif
		default:
			printf("Unknown KGD_TYPE[%x].\n", gd->arch.gi->soc.xburst.kgd_type);
	}

#undef X
#undef DEF_X

	get_ddr_params_normal();

	gd->arch.gi->ddrfreq = (DDR_FREQ / 100000) / 2 * 100000; // PRJ ddrc/ddrp 和 ddr_kgd 频率是1:2关系
	debug("%s %x %x\n", DDR_NAME, gd->arch.gi->soc.d32, gd->arch.gi->ddr_config.d32);

	return DDR_SIZE;
}

ulong board_get_usable_ram_top(ulong total_size)
{
	unsigned long top = CFG_SYS_SDRAM_BASE + CFG_SDRAM_MAX_SIZE;

	return (gd->ram_top > top) ? top : gd->ram_top;
}

int dram_init(void)
{
	/* proper 阶段绑定 gi 指针, 避免 initdram 通过野指针写 gd->arch.gi->soc */
	gd->arch.gi = &ginfo;
	gd->ram_size = initdram(0);
	return 0;
}

