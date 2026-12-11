#include "riscv.h"
#include "riscv_cpm.h"
#include "isp_csi.h"
#include "riscv_hw_i2c.h"
#include "riscv_common.h"
#include "tx-isp-common.h"
#include "../sensor_common.h"

#define MIPI_CSI0_BASE   0x10054000
#define MIPI_CSI1_BASE  0x10023000

#define MIPI_PHY_BASE   0x10022000

uint32_t g_csiBase[2] = {MIPI_CSI0_BASE, MIPI_CSI1_BASE};

/* csi host regs, base addr should be defined in board cfg */
#define VERSION                                         0x000
#define N_LANES                                         0x004
#define PHY_SHUTDOWNZ                                   0x008
#define DPHY_RSTZ                                       0x00C
#define CSI2_RESETN                                     0x010
#define PHY_STATE                                       0x014
#define DATA_IDS_1                                      0x018
#define DATA_IDS_2                                      0x01C
#define ERR1                                            0x020
#define ERR2                                            0x024
#define MASK1                                           0x028
#define MASK2                                           0x02C
#define PHY_TST_CTRL0                   0x030
#define PHY_TST_CTRL1                   0x034
#define CTRL_DUAL_ENABLE                        0x080
#define RXVALID_MASK                            0x100
#define RESERVE_REG0                            0x110
#define RESERVE_REG1                            0x114
#define RESERVE_REG2                            0x118
#define RESERVE_REG3                            0x11c

#define PHY_ENB                                 0x000
#define PHY_DUAL_CLK_ENB                        0x080
#define PHY_CK0_CONTI                           0x128
#define PHY_CK0_SETTLE                          0x160
#define PHY_DATA0_CONTI                         0x1A8
#define PHY_DATA0_SETTLE                        0x1E0
#define PHY_DATA1_CONTI                         0x228
#define PHY_DATA1_SETTLE            0x260
#define PHY_DATA2_CONTI                         0x2A8
#define PHY_DATA2_SETTLE            0x2E0
#define PHY_DATA3_CONTI                         0x328
#define PHY_DATA3_SETTLE            0x360
#define PHY_CK1_CONTI                           0x3A8
#define PHY_CK1_SETTLE                          0x3E0

#define CSI_WRITE(index,addr,val)     WRITE_ADDR(g_csiBase[index]+addr,val)
#define CSI_READ(index,addr)          READ_ADDR(g_csiBase[index]+addr)

#define CSI_PHY_WRITE(addr,val)     WRITE_ADDR((MIPI_PHY_BASE + addr),val)
#define CSI_PHY_READ(addr)      READ_ADDR(MIPI_PHY_BASE + addr)

int settle_time_cal(int clk)
{
    unsigned int settle_time = 0;

    if(clk >= 80 && clk < 110)
        settle_time = 0x0;
    else if(clk >= 110 && clk < 150)
        settle_time = 0x1;
    else if(clk >= 150 && clk < 200)
        settle_time = 0x2;
    else if(clk >= 200 && clk < 250)
        settle_time = 0x3;
    else if(clk >= 250 && clk < 300)
        settle_time = 0x4;
    else if(clk >= 300 && clk < 400)
        settle_time = 0x5;
    else if(clk >= 400 && clk < 500)
        settle_time = 0x6;
    else if(clk >= 500 && clk < 600)
        settle_time = 0x7;
    else if(clk >= 600 && clk < 700)
        settle_time = 0x8 ;
    else if(clk >= 700 && clk < 800)
        settle_time = 0x9 ;
    else if(clk >= 800 && clk < 1000)
        settle_time = 0xa ;
    else
        settle_time = 0xb;

    return settle_time;
}

void mipi_csi_init(int32_t sensor_num)
{
#ifdef CONFIG_FPGA_ISP_V10
#ifdef MIPI_PHY_GF22
	*(volatile u32 *)0x1005400c = 0 << 0;
	*(volatile u32 *)0x1005400c = 1 << 0;
	*(volatile u32 *)0x1002300c = 0 << 0;
	*(volatile u32 *)0x1002300c = 1 << 0;
#else
	*(volatile u32 *)0x1005400c = 1 << 0;
	*(volatile u32 *)0x1002300c = 1 << 0;
#endif
#endif /* CONFIG_FPGA_ISP_V10 */
	/* *(volatile unsigned int*)(0x10000020) &= ~(1<<19); //isp */
	/* 冗余操作：SPL 已使能 MIPI 时钟门控。保留的前提是执行早于大核，不可移至交接之后 */
	*(volatile unsigned int*)(CPM_BASE+CPM_CLKGR0) &= (~CPM_CLKGR_MIPI_CSI); //mipi_csi 打开mipi clk gate
	/* *(volatile unsigned int*)(CPM_BASE+CPM_CLKGR0) &= (~CPM_CLKGR_ISP); //isp 打开isp gate */
	/* cpm_out0(CPM_CLKGR_MIPI_CSI); */
	uint32_t mipi_lans0=0,mipi_lans1=0,mipi_clk0=0,mipi_clk1=0;
	uint32_t settle_time[2] = {0};
	uint32_t index = get_sensor_mipi_index(0);
	/* uint32_t dbus_type = get_sensor_dbus_type(0); */
	mipi_lans0 = get_sensor_lanes(0);
	mipi_clk0 = get_sensor_mipi_clk(0);
	if(sensor_num > 1){
		mipi_lans1 = get_sensor_lanes(1);
		mipi_clk1 = get_sensor_mipi_clk(1);
	}
	/* printf("clk_gate0=0x%x\n", *(volatile unsigned int*)(CPM_BASE+CPM_CLKGR0)); */
	/* printf("vinum :%d mipi_index=%d mipi_lanes=%d dbus_type=%d\n", vinum,index, mipi_lans, dbus_type); */
	/* printf("csi_version=0x%x\n", CSI_READ(index, VERSION)); */
	if(sensor_num == 1){
#ifndef MIPI_PHY_GF22
		CSI_WRITE(0, DPHY_RSTZ, 0x0);
		riscv_mdelay(1);
		CSI_WRITE(0, DPHY_RSTZ, 0x1);
#else
		riscv_mdelay(1);
#endif
		CSI_WRITE(index, N_LANES, mipi_lans0 - 1);
		if(mipi_lans0 == 4)
			CSI_WRITE(index, RXVALID_MASK, 0xf);
		else
			CSI_WRITE(index, RXVALID_MASK, 0x3);

		CSI_WRITE(index, PHY_SHUTDOWNZ, 0x0);
		CSI_WRITE(index, CSI2_RESETN, 0x0);
		CSI_WRITE(index, CSI2_RESETN, 0x1);

		CSI_WRITE(index, MASK1, 0xffffffff);
		CSI_WRITE(index, MASK2, 0xffffffff);
		CSI_PHY_WRITE(PHY_ENB, 0x7d);

		if(index == 1){
			CSI_WRITE(0, CTRL_DUAL_ENABLE, 0x1);
			CSI_PHY_WRITE(PHY_DUAL_CLK_ENB, 0x5f);
		} else {
			CSI_WRITE(0, CTRL_DUAL_ENABLE, 0x0);
			CSI_PHY_WRITE(PHY_DUAL_CLK_ENB, 0x1f);
		}

		if(index == 0)	{
			CSI_PHY_WRITE(PHY_CK0_CONTI, 0x3f);
			CSI_PHY_WRITE(PHY_DATA0_CONTI, 0x3f);
			CSI_PHY_WRITE(PHY_DATA1_CONTI, 0x3f);
			CSI_PHY_WRITE(PHY_DATA2_CONTI, 0x3f);
			CSI_PHY_WRITE(PHY_DATA3_CONTI, 0x3f);
			CSI_PHY_WRITE(PHY_CK1_CONTI, 0x3f);
		} else {
			CSI_PHY_WRITE(PHY_CK0_CONTI, 0x0f);
			CSI_PHY_WRITE(PHY_DATA0_CONTI, 0x0f);
			CSI_PHY_WRITE(PHY_DATA1_CONTI, 0x0f);
			CSI_PHY_WRITE(PHY_DATA2_CONTI, 0x0f);
			CSI_PHY_WRITE(PHY_DATA3_CONTI, 0x0f);
			CSI_PHY_WRITE(PHY_CK1_CONTI, 0x0f);
		}
		{
			int clk = mipi_clk0;
			settle_time[0] = 115 * clk / 4000 - 3;
			settle_time[0] = settle_time[0] < 0 ? 0 : settle_time[0];
			settle_time[0] = settle_time[0] > 255 ? 255 : settle_time[0];
		}

		CSI_PHY_WRITE(PHY_CK0_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA0_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA1_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA2_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA3_SETTLE, settle_time[0]);
	}else if(sensor_num > 1){
#ifndef MIPI_PHY_GF22
		CSI_WRITE(0, DPHY_RSTZ, 0x0);
		riscv_mdelay(1);
		CSI_WRITE(0, DPHY_RSTZ, 0x1);
#else
		riscv_mdelay(1);
#endif
		CSI_WRITE(0, N_LANES, mipi_lans0 - 1);
		CSI_WRITE(1, N_LANES, mipi_lans1 - 1);

		CSI_WRITE(0, RXVALID_MASK, 0x3);
		CSI_WRITE(1, RXVALID_MASK, 0x3);

		CSI_WRITE(0, PHY_SHUTDOWNZ, 0x0);
		CSI_WRITE(1, PHY_SHUTDOWNZ, 0x0);
		CSI_WRITE(0, CSI2_RESETN, 0x0);
		CSI_WRITE(1, CSI2_RESETN, 0x0);
		CSI_WRITE(0, CSI2_RESETN, 0x1);
		CSI_WRITE(1, CSI2_RESETN, 0x1);
		CSI_WRITE(0, MASK1, 0xffffffff);
		CSI_WRITE(1, MASK1, 0xffffffff);
		CSI_WRITE(0, MASK2, 0xffffffff);
		CSI_WRITE(1, MASK2, 0xffffffff);
		CSI_PHY_WRITE(PHY_ENB, 0x7d);
		CSI_WRITE(0, CTRL_DUAL_ENABLE, 0x1);
		CSI_PHY_WRITE(PHY_DUAL_CLK_ENB, 0xdf);

		CSI_PHY_WRITE(PHY_CK0_CONTI, 0x0f);
		CSI_PHY_WRITE(PHY_DATA0_CONTI, 0x0f);
		CSI_PHY_WRITE(PHY_DATA1_CONTI, 0x0f);
		CSI_PHY_WRITE(PHY_DATA2_CONTI, 0x0f);
		CSI_PHY_WRITE(PHY_DATA3_CONTI, 0x0f);
		CSI_PHY_WRITE(PHY_CK1_CONTI, 0x0f);

		{
			int clk = mipi_clk0;
			int clk1 = mipi_clk1;
			settle_time[0] = 115 * clk / 4000 - 3;
			settle_time[0] = settle_time[0] < 0 ? 0 : settle_time[0];
			settle_time[0] = settle_time[0] > 255 ? 255 : settle_time[0];
			settle_time[1] = 115 * clk1 / 4000 - 3;
			settle_time[1] = settle_time[1] < 0 ? 0 : settle_time[1];
			settle_time[1] = settle_time[1] > 255 ? 255 : settle_time[1];
		}

		CSI_PHY_WRITE(PHY_CK0_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA0_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA1_SETTLE, settle_time[0]);
		CSI_PHY_WRITE(PHY_DATA2_SETTLE, settle_time[1]);
		CSI_PHY_WRITE(PHY_DATA3_SETTLE, settle_time[1]);
	}else{
		printf("csi init sensor num error %d\n", sensor_num);
	}
}
