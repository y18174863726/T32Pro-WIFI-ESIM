/*
 * DDR Eye Diagram - 统一的 DDR 眼图显示模块 (size-optimized)
 *
 * 根据 DDR 类型自动选择:
 *   DDR3/LPDDR3 (硬件 training): 从 PHY 寄存器读取 min/max 绘制
 *   DDR2/LPDDR2 (软件 training): 固定 DQ bypass，遍历 DQS，按 bit 扫描绘制
 *
 * 仅在 CONFIG_DDR_EYE_DIAGRAM 打开时编译。
 */
#include <config.h>
#include <common.h>
#include <ddr/ddr_common.h>
#include <ddr/ddrc.h>
#include <generated/ddr_reg_values.h>

#include <asm/io.h>
#include <asm/arch/clk.h>
#include <asm/arch/cpm.h>

DECLARE_GLOBAL_DATA_PTR;

/* ================================================================
 *  公共绘图工具
 * ================================================================ */
#define EYE_LEN 128

/* PHY 寄存器位域描述 */
struct phy_bf {
	unsigned int addr;
	unsigned char hi;
	unsigned char lo;
};

static inline unsigned int read_bf(const struct phy_bf *f)
{
	return (*(volatile unsigned int *)f->addr >> f->lo) &
	       ((1u << (f->hi - f->lo + 1)) - 1);
}

/*
 * star: 画 '*' 的位置 (绝对值)。-1 表示用 (min+max)/2 (DDR3 硬件 training)。
 *       DDR2 read 方向传 0x40，write 方向传 0x80。
 */
static void eye_draw_line(int idx, int min, int max, int offset, int star)
{
	char buf[EYE_LEN + 1];
	int i, left, right, mid;

	left  = min - offset;
	right = max - offset;
	mid   = (star < 0 ? (min + max) / 2 : star) - offset;

	for (i = 0; i < EYE_LEN; i++) {
		if (i == mid)
			buf[i] = '*';
		else if (i >= left && i <= right)
			buf[i] = '#';
		else
			buf[i] = '.';
	}
	buf[EYE_LEN] = '\0';
	if (idx < 10)
		printf("  DQ%d \t|%s| W=%d [%d~%d] @%d\n",
		       idx, buf, max - min, min, max, (min + max) / 2);
	else
		printf("  DQ%d\t|%s| W=%d [%d~%d] @%d\n",
		       idx, buf, max - min, min, max, (min + max) / 2);
}

static int eye_calc_offset(const int *mn, const int *mx, int count)
{
	int i, gmin = mn[0], gmax = mx[0];
	for (i = 1; i < count; i++) {
		if (mn[i] < gmin) gmin = mn[i];
		if (mx[i] > gmax) gmax = mx[i];
	}
	int offset = (gmin + gmax) / 2 - EYE_LEN / 2;
	if (offset < 0) offset = 0;
	if (offset + EYE_LEN > 511) offset = 511 - EYE_LEN;
	return offset;
}

/* 绘制一组 8-bit 眼图, star: -1=窗口中心, >=0=固定位置 */
static void eye_draw_byte(const char *title, int dq_base,
			   int *mn, int *mx, int use_offset, int star)
{
	int i, offset = 0;
	if (use_offset)
		offset = eye_calc_offset(mn, mx, 8);
	printf("\n===== %s Eye Diagram ===== (offset=%d)\n", title, offset);
	for (i = 0; i < 8; i++)
		eye_draw_line(dq_base + i, mn[i], mx[i], offset, star);
}

/* ================================================================
 *  DDR3/LPDDR3 硬件 training 眼图 (从 PHY 寄存器读 min/max)
 * ================================================================ */
#if defined(CONFIG_DDR_HARDWARE_TRAIN)

#define BF(reg) { reg }

static const struct phy_bf rd_min_l[] = {
	BF(reg_a_l_train_min_for_rd_dq0), BF(reg_a_l_train_min_for_rd_dq1),
	BF(reg_a_l_train_min_for_rd_dq2), BF(reg_a_l_train_min_for_rd_dq3),
	BF(reg_a_l_train_min_for_rd_dq4), BF(reg_a_l_train_min_for_rd_dq5),
	BF(reg_a_l_train_min_for_rd_dq6), BF(reg_a_l_train_min_for_rd_dq7),
};
static const struct phy_bf rd_max_l[] = {
	BF(reg_a_l_train_max_for_rd_dq0), BF(reg_a_l_train_max_for_rd_dq1),
	BF(reg_a_l_train_max_for_rd_dq2), BF(reg_a_l_train_max_for_rd_dq3),
	BF(reg_a_l_train_max_for_rd_dq4), BF(reg_a_l_train_max_for_rd_dq5),
	BF(reg_a_l_train_max_for_rd_dq6), BF(reg_a_l_train_max_for_rd_dq7),
};
static const struct phy_bf rd_min_h[] = {
	BF(reg_a_h_train_min_for_rd_dq0), BF(reg_a_h_train_min_for_rd_dq1),
	BF(reg_a_h_train_min_for_rd_dq2), BF(reg_a_h_train_min_for_rd_dq3),
	BF(reg_a_h_train_min_for_rd_dq4), BF(reg_a_h_train_min_for_rd_dq5),
	BF(reg_a_h_train_min_for_rd_dq6), BF(reg_a_h_train_min_for_rd_dq7),
};
static const struct phy_bf rd_max_h[] = {
	BF(reg_a_h_train_max_for_rd_dq0), BF(reg_a_h_train_max_for_rd_dq1),
	BF(reg_a_h_train_max_for_rd_dq2), BF(reg_a_h_train_max_for_rd_dq3),
	BF(reg_a_h_train_max_for_rd_dq4), BF(reg_a_h_train_max_for_rd_dq5),
	BF(reg_a_h_train_max_for_rd_dq6), BF(reg_a_h_train_max_for_rd_dq7),
};
static const struct phy_bf wr_min_l[] = {
	BF(reg_a_l_train_min_for_dq0), BF(reg_a_l_train_min_for_dq1),
	BF(reg_a_l_train_min_for_dq2), BF(reg_a_l_train_min_for_dq3),
	BF(reg_a_l_train_min_for_dq4), BF(reg_a_l_train_min_for_dq5),
	BF(reg_a_l_train_min_for_dq6), BF(reg_a_l_train_min_for_dq7),
};
static const struct phy_bf wr_max_l[] = {
	BF(reg_a_l_train_max_for_dq0), BF(reg_a_l_train_max_for_dq1),
	BF(reg_a_l_train_max_for_dq2), BF(reg_a_l_train_max_for_dq3),
	BF(reg_a_l_train_max_for_dq4), BF(reg_a_l_train_max_for_dq5),
	BF(reg_a_l_train_max_for_dq6), BF(reg_a_l_train_max_for_dq7),
};
static const struct phy_bf wr_min_h[] = {
	BF(reg_a_h_train_min_for_dq0), BF(reg_a_h_train_min_for_dq1),
	BF(reg_a_h_train_min_for_dq2), BF(reg_a_h_train_min_for_dq3),
	BF(reg_a_h_train_min_for_dq4), BF(reg_a_h_train_min_for_dq5),
	BF(reg_a_h_train_min_for_dq6), BF(reg_a_h_train_min_for_dq7),
};
static const struct phy_bf wr_max_h[] = {
	BF(reg_a_h_train_max_for_dq0), BF(reg_a_h_train_max_for_dq1),
	BF(reg_a_h_train_max_for_dq2), BF(reg_a_h_train_max_for_dq3),
	BF(reg_a_h_train_max_for_dq4), BF(reg_a_h_train_max_for_dq5),
	BF(reg_a_h_train_max_for_dq6), BF(reg_a_h_train_max_for_dq7),
};

static void read_bf_array(const struct phy_bf *tbl, int *out, int n)
{
	int i;
	for (i = 0; i < n; i++)
		out[i] = read_bf(&tbl[i]);
}

static void ddr3_show_read_eye(void)
{
	int mn[8], mx[8];

	printf("\n  RD Low Byte DQS: base=%d\n",
		READ_INNOPHY_REG(reg_a_l_train_result_for_rd_base_dqs));
	read_bf_array(rd_min_l, mn, 8);
	read_bf_array(rd_max_l, mx, 8);
	eye_draw_byte("RD Low Byte", 0, mn, mx, 0, -1);

	printf("\n  RD High Byte DQS: base=%d\n",
		READ_INNOPHY_REG(reg_a_h_train_result_for_rd_base_dqs));
	read_bf_array(rd_min_h, mn, 8);
	read_bf_array(rd_max_h, mx, 8);
	eye_draw_byte("RD High Byte", 8, mn, mx, 0, -1);
}

static void ddr3_show_write_eye(void)
{
	int mn[8], mx[8];

	printf("\n  WR Low Byte DQS: %d\n",
		READ_INNOPHY_REG(reg_a_l_tdqs_invdelaysel0));
	read_bf_array(wr_min_l, mn, 8);
	read_bf_array(wr_max_l, mx, 8);
	eye_draw_byte("WR Low Byte", 0, mn, mx, 1, -1);

	printf("\n  WR High Byte DQS: %d\n",
		READ_INNOPHY_REG(reg_a_h_tdqs_invdelaysel0));
	read_bf_array(wr_min_h, mn, 8);
	read_bf_array(wr_max_h, mx, 8);
	eye_draw_byte("WR High Byte", 8, mn, mx, 1, -1);
}

#endif /* CONFIG_DDR_HARDWARE_TRAIN */

/* ================================================================
 *  DDR2/LPDDR2 软件 training 眼图 (遍历 DQS，按 bit 扫描)
 * ================================================================ */
#if defined(CONFIG_DDR_SOFT_TRAIN)

struct eye_pattern {
	unsigned int val[2];
	unsigned char stride;
};

static const struct eye_pattern ddr2_eye_pats[] = {
	{ {0x00000000, 0xffffffff}, 0 },
	{ {0x00000000, 0xffff0000}, 0 },
	{ {0x00000000, 0x0000ffff}, 0 },
	{ {0x00000000, 0x000000ff}, 0 },
	{ {0x00000000, 0x0000ff00}, 0 },
	{ {0xffff0000, 0xffff0000}, 0 },
	{ {0x0000ffff, 0x0000ffff}, 0 },
	{ {0x5a5a5a5a, 0xa5a5a5a5}, 0 },
	{ {0xffff0000, 0x0000ffff}, 0 },
	{ {0xffffffff, 0x00000000}, 2 },
};

#define EYE_PAT_NUM (sizeof(ddr2_eye_pats) / sizeof(ddr2_eye_pats[0]))
#define EYE_DATA_NUM 16

static int ddr2_mem_pattern_bit(int bit)
{
	int i, j, ret = 0;
	unsigned int addr = 0xa0000000;
	unsigned int data, rd;
	const struct eye_pattern *p;

	for (i = 0; i < EYE_PAT_NUM; i++) {
		p = &ddr2_eye_pats[i];
		for (j = 0; j < EYE_DATA_NUM; j++) {
			data = p->stride ? p->val[(j >> p->stride) & 1]
					 : p->val[j & 1];
			*(volatile u32 *)(addr + j * 4) = data;
		}
		for (j = 0; j < EYE_DATA_NUM; j++) {
			data = p->stride ? p->val[(j >> p->stride) & 1]
					 : p->val[j & 1];
			rd = *(volatile u32 *)(addr + j * 4);
			if (((data ^ rd) & (1 << bit)) ||
			    ((data ^ rd) & (1 << (bit + 16))))
				ret++;
		}
	}
	return ret;
}

static void ddr2_eye_set_rx_dq_bypass(unsigned int dq)
{
	SET_INNOPHY_REG(reg_train_reg_update_en, 1);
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
	SET_INNOPHY_REG(reg_rd_train_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);
}

static void ddr2_eye_set_tx_dq_bypass(unsigned int dq)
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
}

static void ddr2_eye_scan(int *mn, int *mx, int dqs_max, int is_write)
{
	int dq_bit, dqs;

	for (dq_bit = 0; dq_bit < 16; dq_bit++) {
		mn[dq_bit] = -1;
		mx[dq_bit] = -1;
	}

	if (is_write)
		SET_INNOPHY_REG(reg_wl_bypass, 1);

	for (dqs = 0; dqs <= dqs_max; dqs++) {
		SET_INNOPHY_REG(reg_train_reg_update_en, 1);
		if (is_write) {
			SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel, dqs);
			SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelaysel, dqs);
			SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel, dqs);
			SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelaysel, dqs);
			SET_INNOPHY_REG(reg_wl_freq_update, 1);
			udelay(1);
			SET_INNOPHY_REG(reg_wl_freq_update, 0);
		} else {
			SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, dqs);
			SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, dqs);
			SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, dqs);
			SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, dqs);
			SET_INNOPHY_REG(reg_rd_train_freq_update, 1);
			udelay(1);
			SET_INNOPHY_REG(reg_rd_train_freq_update, 0);
		}
		SET_INNOPHY_REG(reg_train_reg_update_en, 0);

		for (dq_bit = 0; dq_bit < 16; dq_bit++) {
			if (!ddr2_mem_pattern_bit(dq_bit)) {
				if (mn[dq_bit] < 0)
					mn[dq_bit] = dqs;
				mx[dq_bit] = dqs;
			}
		}
	}
}

static void ddr2_eye_show(const char *rd_wr, int *mn, int *mx,
			   unsigned int save0, unsigned int save1,
			   int use_offset, int star)
{
	int dq_bit;

	printf("\n  %s Low Byte DQS trained: 0x%x\n", rd_wr, save0);
	for (dq_bit = 0; dq_bit < 8; dq_bit++) {
		if (mn[dq_bit] < 0) { mn[dq_bit] = 0; mx[dq_bit] = 0; }
	}
	eye_draw_byte(rd_wr, 0, mn, mx, use_offset, star);

	printf("\n  %s High Byte DQS trained: 0x%x\n", rd_wr, save1);
	for (dq_bit = 8; dq_bit < 16; dq_bit++) {
		if (mn[dq_bit] < 0) { mn[dq_bit] = 0; mx[dq_bit] = 0; }
	}
	eye_draw_byte(rd_wr, 8, &mn[8], &mx[8], use_offset, star);
}

static void ddr2_show_read_eye(void)
{
	int mn[16], mx[16];
	unsigned int save_dqs0, save_dqs1;

	save_dqs0 = READ_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx);
	save_dqs1 = READ_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx);

	ddr2_eye_set_rx_dq_bypass(0x40);
	ddr2_eye_scan(mn, mx, 0x7f, 0);

	SET_INNOPHY_REG(reg_train_reg_update_en, 1);
	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelayselrx, save_dqs0);
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelayselrx, save_dqs0);
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelayselrx, save_dqs1);
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelayselrx, save_dqs1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_rd_train_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);

	ddr2_eye_show("DDR2 RD", mn, mx, save_dqs0, save_dqs1, 0, -1);
}

static void ddr2_show_write_eye(void)
{
	int mn[16], mx[16];
	unsigned int save_dqs0, save_dqs1;

	save_dqs0 = READ_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel);
	save_dqs1 = READ_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel);

	ddr2_eye_set_tx_dq_bypass(0x80);
	ddr2_eye_scan(mn, mx, 0xff, 1);

	SET_INNOPHY_REG(reg_train_reg_update_en, 1);
	SET_INNOPHY_REG(reg_a_l_cs0_dqs_invdelaysel, save_dqs0);
	SET_INNOPHY_REG(reg_a_l_cs0_dqsb_invdelaysel, save_dqs0);
	SET_INNOPHY_REG(reg_a_h_cs0_dqs_invdelaysel, save_dqs1);
	SET_INNOPHY_REG(reg_a_h_cs0_dqsb_invdelaysel, save_dqs1);
	SET_INNOPHY_REG(reg_wl_freq_update, 1);
	udelay(1);
	SET_INNOPHY_REG(reg_wl_freq_update, 0);
	SET_INNOPHY_REG(reg_train_reg_update_en, 0);

	ddr2_eye_show("DDR2 WR", mn, mx, save_dqs0, save_dqs1, 1, -1);
}

#endif /* CONFIG_DDR_SOFT_TRAIN */

/* ================================================================
 *  统一入口: 根据 DDR 类型自动选择眼图方式
 * ================================================================ */
void ddr_show_eye_diagram(void)
{
#if defined(CONFIG_DDR_HARDWARE_TRAIN)
	if ((DDR_TYPE == TYPE_DDR3) || (DDR_TYPE == TYPE_LPDDR3)) {
		printf("\n====== DDR3/LPDDR3 HW Eye Diagram ======\n");
		ddr3_show_read_eye();
		ddr3_show_write_eye();
		printf("\n====== DDR3/LPDDR3 HW Eye Done ======\n");
	}
#endif
#if defined(CONFIG_DDR_SOFT_TRAIN)
	if ((DDR_TYPE == TYPE_DDR2) || (DDR_TYPE == TYPE_LPDDR2)) {
		printf("\n====== DDR2/LPDDR2 Soft Eye Diagram ======\n");
		ddr2_show_read_eye();
		ddr2_show_write_eye();
		printf("\n====== DDR2/LPDDR2 Soft Eye Done ======\n");
	}
#endif
}
