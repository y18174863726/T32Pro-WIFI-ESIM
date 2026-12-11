/*
 * T40 ddr definitions
 *
 * Copyright (c) 2013 Ingenic Semiconductor Co.,Ltd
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

#ifndef __DDR_H__
#define __DDR_H__

#include <asm/arch/base.h>

extern unsigned int __ps_per_tck;

#define DDR_SELECT_MAX__tCK_ps(tck, ps)						\
({										\
	unsigned int value;							\
	value = (tck * __ps_per_tck > ps) ? (tck * __ps_per_tck) : ps;   	\
	value;									\
})

#define DDR_SELECT_MIN__tCK_ps(tck, ps)						\
({										\
	unsigned int value;							\
	value = (tck * __ps_per_tck < ps) ? (tck * __ps_per_tck) : ps;   	\
	value;									\
})

#define DDR__ns(ns)   (ns * 1000)
#define DDR__ps(ps)   (ps)
#define DDR__tck(tck) (tck * __ps_per_tck)


struct ddr_reg_header {
	unsigned char name[32];
	unsigned int tim_v; /* KGD timing version */
	unsigned int type;  /* DDR type */
	unsigned int freq;  /* DDR freqency. */
	unsigned int size;  /* DDR size. */
};


/**
 * DDRP Map Configuration
 *
 * enum DDRP_CMD_MAP: DDR命令/地址线映射枚举
 *   - A0-A15: 地址线
 *   - WEB/CASB/RASB: 写使能/列地址选通/行地址选通控制信号
 *   - BA0-BA2: Bank地址线
 *
 * enum DDRP_L_DQ_MAP: 低字节数据线映射枚举
 *   - DQ0-DQ7: 数据线bit[7:0]
 *   - DM0: 低字节数据掩码
 *
 * enum DDRP_H_DQ_MAP: 高字节数据线映射枚举
 *   - DQ8-DQ15: 数据线bit[15:8]
 *   - DM1: 高字节数据掩码
 */
typedef enum {
	DDRP_A0,
	DDRP_A1,
	DDRP_A2,
	DDRP_A3,
	DDRP_A4,
	DDRP_A5,
	DDRP_A6,
	DDRP_A7,
	DDRP_A8,
	DDRP_A9,
	DDRP_A10,
	DDRP_A11,
	DDRP_A12,
	DDRP_A13,
	DDRP_A14,
	DDRP_A15,
	DDRP_WEB,
	DDRP_CASB,
	DDRP_RASB,
	DDRP_BA0,
	DDRP_BA1,
	DDRP_BA2
} DDRP_CMD_MAP;

typedef enum {
	DDRP_DQ0,
	DDRP_DQ1,
	DDRP_DQ2,
	DDRP_DQ3,
	DDRP_DQ4,
	DDRP_DQ5,
	DDRP_DQ6,
	DDRP_DQ7,
	DDRP_DM0,
} DDRP_L_DQ_MAP;

typedef enum {
	DDRP_DQ8,
	DDRP_DQ9,
	DDRP_DQ10,
	DDRP_DQ11,
	DDRP_DQ12,
	DDRP_DQ13,
	DDRP_DQ14,
	DDRP_DQ15,
	DDRP_DM1,
} DDRP_H_DQ_MAP;

typedef enum {
	DDRPWRAP_V1,
	DDRPWRAP_V2,
	DDRPWRAP_V3,
	DDRPWRAP_NUM,
	DDRPWRAP_V0,  // ddr phy default config；V0代表无需使用ddrpmap
} DDRPWRAP_VERSION;

/**
 * DDRPWRAP_VERSION: DDR PHY wrap版本枚举
 *   - DDRPWRAP_V1/V2/V3: 不同版本的DDR PHY引脚映射
 *
 * DDRPWRAP_CONFIG_Vx: DDR PHY引脚映射配置宏
 *   定义了各版本下CMD/DQ信号到物理引脚的映射顺序
 */
#define DDRPWRAP_CONFIG_V1 {                                         \
    DDRP_BA0, DDRP_A4, DDRP_A2, DDRP_BA2, DDRP_A1, DDRP_A5,          \
    DDRP_A9, DDRP_A11, DDRP_A8, DDRP_A6, DDRP_CASB, DDRP_A7,         \
    DDRP_A0, DDRP_A13, DDRP_WEB, DDRP_A10, DDRP_RASB, DDRP_BA1,      \
    DDRP_A12, DDRP_A3, DDRP_DQ0, DDRP_DQ2, DDRP_DQ1, DDRP_DM0,       \
    DDRP_DQ3, DDRP_DQ4, DDRP_DQ5, DDRP_DQ6, DDRP_DQ7, DDRP_DQ8,      \
    DDRP_DM1, DDRP_DQ9, DDRP_DQ10, DDRP_DQ11, DDRP_DQ12, DDRP_DQ13,  \
    DDRP_DQ15, DDRP_DQ14                                             \
}

#define DDRPWRAP_CONFIG_V2 {                                         \
    DDRP_A3, DDRP_A4, DDRP_A2, DDRP_A0, DDRP_A1, DDRP_A5,            \
    DDRP_A11, DDRP_A9, DDRP_A8, DDRP_A7, DDRP_A10, DDRP_A6,          \
    DDRP_A12, DDRP_A13, DDRP_WEB, DDRP_CASB, DDRP_RASB, DDRP_BA0,    \
    DDRP_BA1, DDRP_BA2, DDRP_DM0, DDRP_DQ0, DDRP_DQ1, DDRP_DQ2,      \
    DDRP_DQ3, DDRP_DQ4, DDRP_DQ5, DDRP_DQ6, DDRP_DQ7, DDRP_DM1,      \
    DDRP_DQ8, DDRP_DQ9, DDRP_DQ10, DDRP_DQ11, DDRP_DQ12, DDRP_DQ13,  \
    DDRP_DQ14, DDRP_DQ15                                             \
}

#define DDRPWRAP_CONFIG_V3 {                                         \
    DDRP_A10, DDRP_A3, DDRP_A6, DDRP_A1, DDRP_A5, DDRP_A4,           \
    DDRP_A11, DDRP_A9, DDRP_A12, DDRP_A7, DDRP_BA0, DDRP_A8,         \
    DDRP_A2, DDRP_A13, DDRP_BA1, DDRP_RASB, DDRP_WEB, DDRP_CASB,     \
    DDRP_A0, DDRP_BA2, DDRP_DM0, DDRP_DQ6, DDRP_DQ3, DDRP_DQ1,       \
    DDRP_DQ4, DDRP_DQ2, DDRP_DQ7, DDRP_DQ5, DDRP_DQ0, DDRP_DQ13,     \
    DDRP_DQ10, DDRP_DQ12, DDRP_DQ8, DDRP_DQ15, DDRP_DQ14, DDRP_DQ11, \
    DDRP_DQ9, DDRP_DM1                                               \
}
/* DDRP Map Configuration END */


/**
 * KGD_TYPE: DDR颗粒类型枚举
 *   - UNKOWN: 未知类型
 *   - TYPE_DDR2: DDR2颗粒 (0x11)
 *   - TYPE_DDR3: DDR3颗粒 (0x22)
 *   - TYPE_LPDDR2: LPDDR2颗粒 (0x33)
 *   - TYPE_LPDDR3: LPDDR3颗粒 (0x44)
 */
typedef enum {
	UNKOWN = 0x0,
	TYPE_DDR2 = 0x11,
	TYPE_DDR3 = 0x22,
	TYPE_LPDDR2 = 0x33,
	TYPE_LPDDR3 = 0x44,
} KGD_TYPE;

/**
 * SOC版本配置列表及枚举定义
 * 使用X宏技巧定义SOC版本、DDR类型、SOC ID的映射关系
 * 每项格式: X(SOC版本名, DDR类型, SOC_ID)
 */
#define SOC_CONFIG_LIST \
    X(CONFIG_SOC_VERSION_DL,  TYPE_DDR2,   0x11) \
    X(CONFIG_SOC_VERSION_XQ,  TYPE_DDR3,   0x22) \
    X(CONFIG_SOC_VERSION_NQH, TYPE_DDR3,   0x33) \
    X(CONFIG_SOC_VERSION_A,   TYPE_DDR3,   0x44) \
    X(CONFIG_SOC_VERSION_ZL,  TYPE_DDR2,   0x55) \
    X(CONFIG_SOC_VERSION_ZX,  TYPE_DDR3,   0x66) \
    X(CONFIG_SOC_VERSION_ZN,  TYPE_DDR3,   0x77) \
    X(CONFIG_SOC_VERSION_ZK,  TYPE_DDR2,   0x88) \
    X(CONFIG_SOC_VERSION_L,   TYPE_DDR2,   0X99) \
    X(CONFIG_SOC_VERSION_N,   TYPE_DDR3,   0xaa) \
    X(CONFIG_SOC_VERSION_VNP, TYPE_LPDDR3, 0xbb) \
    X(CONFIG_SOC_VERSION_VL,  TYPE_DDR2,   0xcc) \
    X(CONFIG_SOC_VERSION_VN,  TYPE_DDR3,   0xdd) \
    X(CONFIG_SOC_VERSION_VX,  TYPE_DDR3,   0xff) \
    X(CONFIG_SOC_VERSION_SN,  TYPE_DDR3,   0x01)
/**
 * SOC版本枚举类型
 * 枚举值为对应的SOC ID
 */
typedef enum {
#define X(name, ddr_type, soc_id) name = (soc_id),
    SOC_CONFIG_LIST
#undef X
} SOC_VERSION;


typedef enum
{
	KGD_DDR2_512_667  = 0x11,
	KGD_DDR3_1G_1066  = 0x22,
	KGD_DDR3_2G_933   = 0x33,
	KGD_LPDDR3_1G_933 = 0x44,
	KGD_DDR3_4G_933   = 0x55,
	KGD_DDR3_8G_933   = 0x66,
	KGD_DDR3_1G_933   = 0x77,
	KGD_DDR3_1G_800   = 0x88,
	KGD_LPDDR3_1G_800 = 0x99,
	KGD_DDR3_2G_800   = 0xaa,
	KGD_DDR3_2G_1066  = 0xbb,
	KGD_DDR2_256_667  = 0xcc,
	KGD_LPDDR3_1G_1066 = 0xdd,

	TIM_DDR3_512M_X8_800   = 0x01,
	TIM_DDR3_512M_X8_1066  = 0x02,
	TIM_DDR3_512M_X8_1333  = 0x03,
	TIM_DDR3_512M_X8_1600  = 0x04,
	TIM_DDR3_512M_X8_1866  = 0x05,
	TIM_DDR3_512M_X8_2133  = 0x06,

	TIM_DDR3_1G_X8_800     = 0x07,
	TIM_DDR3_1G_X8_1066    = 0x08,
	TIM_DDR3_1G_X8_1333    = 0x09,
	TIM_DDR3_1G_X8_1600    = 0x0a,
	TIM_DDR3_1G_X8_1866    = 0x0b,
	TIM_DDR3_1G_X8_2133    = 0x0c,

	TIM_DDR3_512M_X16_800  = 0x0d,
	TIM_DDR3_512M_X16_1066 = 0x0e,
	TIM_DDR3_512M_X16_1333 = 0x0f,
	TIM_DDR3_512M_X16_1600 = 0x10,
	TIM_DDR3_512M_X16_1866 = 0x12,
	TIM_DDR3_512M_X16_2133 = 0x13,

	TIM_DDR3_1G_X16_800    = 0x14,
	TIM_DDR3_1G_X16_1066   = 0x15,
	TIM_DDR3_1G_X16_1333   = 0x16,
	TIM_DDR3_1G_X16_1600   = 0x17,
	TIM_DDR3_1G_X16_1866   = 0x18,
	TIM_DDR3_1G_X16_2133   = 0x19,

	TIM_DDR3_2G_X16_800    = 0x1a,
	TIM_DDR3_2G_X16_1066   = 0x1b,
	TIM_DDR3_2G_X16_1333   = 0x1c,
	TIM_DDR3_2G_X16_1600   = 0x1d,
	TIM_DDR3_2G_X16_1866   = 0x1e,
	TIM_DDR3_2G_X16_2133   = 0x1f,

	/* 双 x8 拼 x16 的 DUAL 枚举，追加到 0x20 起空闲区（避开 SIP 段占用的 0x22） */
	TIM_DDR3_512M_X8_800_DUAL  = 0x20,
	TIM_DDR3_512M_X8_1066_DUAL = 0x21,
	TIM_DDR3_512M_X8_1333_DUAL = 0x23,
	TIM_DDR3_512M_X8_1600_DUAL = 0x24,
	TIM_DDR3_512M_X8_1866_DUAL = 0x25,
	TIM_DDR3_512M_X8_2133_DUAL = 0x26,

	TIM_DDR3_1G_X8_800_DUAL    = 0x27,
	TIM_DDR3_1G_X8_1066_DUAL   = 0x28,
	TIM_DDR3_1G_X8_1333_DUAL   = 0x29,
	TIM_DDR3_1G_X8_1600_DUAL   = 0x2a,
	TIM_DDR3_1G_X8_1866_DUAL   = 0x2b,
	TIM_DDR3_1G_X8_2133_DUAL   = 0x2c,

	TIM_DDR3_2G_X8_800         = 0x2d,
	TIM_DDR3_2G_X8_1066        = 0x2e,
	TIM_DDR3_2G_X8_1333        = 0x2f,
	TIM_DDR3_2G_X8_1600        = 0x30,
	TIM_DDR3_2G_X8_1866        = 0x31,
	TIM_DDR3_2G_X8_2133        = 0x32,

	TIM_DDR3_2G_X8_800_DUAL    = 0x34,
	TIM_DDR3_2G_X8_1066_DUAL   = 0x35,
	TIM_DDR3_2G_X8_1333_DUAL   = 0x36,
	TIM_DDR3_2G_X8_1600_DUAL   = 0x37,
	TIM_DDR3_2G_X8_1866_DUAL   = 0x38,
	TIM_DDR3_2G_X8_2133_DUAL   = 0x39,
} DDR_TIMING_VERSION;


        // ODT_D ODT_U CMD_D CMD_U CLK_D CLK_U DQX_D DQX_U VREF K_RTT KGD_DS RTT&DIC DQS0R DQS1R DQRX  DQS0T DQS1T DQTX  S_TRX
#define DDRPAR_CONFIG_LIST \
    X(V1, {0x00, 0x00, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x70, 0x00, 0x00, 0x00,  0x55, 0x55, 0x40, 0x7a, 0x7a, 0x80, 0x00}) \
    X(V2, {0x00, 0x00, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x70, 0x00, 0x00, 0x00,  0x55, 0x55, 0x40, 0x7a, 0x7a, 0x80, 0x00}) \
    X(V3, {0x05, 0x05, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x70, 0x00, 0x00, 0x00,  0x55, 0x55, 0x40, 0x7a, 0x7a, 0x80, 0x00}) \
    X(V4, {0x05, 0x05, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x70, 0x01, 0x00, 0x00,  0x55, 0x55, 0x40, 0x7a, 0x7a, 0x80, 0x00}) \
    X(V5, {0x00, 0x00, 0x0e, 0x0e, 0x08, 0x08, 0x08, 0x08, 0x70, 0x00, 0x00, 0x00,  0x55, 0x55, 0x40, 0x7a, 0x7a, 0x80, 0x00})

typedef enum {
#define X(suffix, ...) EFUSE_DDRPAR_##suffix,
	DDRPAR_CONFIG_LIST
#undef X
	EFUSE_DDRPAR_NUM,
} EFUSE_DDRPAR_VERSION;

/**
 * DDR配置列表
 * 使用X宏定义各KGD型号的配置参数
 * 格式: X(KGD型号名, 时序版本, 模拟参数版本, KGD封装版本, DDR类型, KGD_ID)
 */
    // kgd_name                timing_version    efuse_ddrpar     ddrp_wrap    ddr_id
#define DDR2_CONFIG_LIST \
    X(ESMT_25NM_256_D2,        KGD_DDR2_256_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0x03) \
    X(ESMT_25NM_512_D2_2G,     KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0xAA) \
    X(ESMT_25NM_512_D2,        KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0xBB) \
    X(ETRON_25NM_512_D2,       KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0xCC) \
    X(ESMT_25NM_512_D2_S2,     KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0xDD) \
    X(WINBOND_25NM_512_D2,     KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0x88) \
    X(UNIIC_25NM_512_D2,       KGD_DDR2_512_667, EFUSE_DDRPAR_V2, DDRPWRAP_V3, TYPE_DDR2, 0xEE)
#define DDR3_CONFIG_LIST \
    X(NTC_20NM_1G_D3,          KGD_DDR3_1G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V2, TYPE_DDR3, 0x33) \
    X(ESMT_21NM_1G_D3,         KGD_DDR3_1G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V2, TYPE_DDR3, 0x44) \
    X(ETRON_25NM_1G_D3,        KGD_DDR3_1G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V0, TYPE_DDR3, 0x55) \
    X(WINBOND_20NM_1G_D3_1066, KGD_DDR3_1G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V1, TYPE_DDR3, 0xff) \
    X(NTC_20NM_2G_D3_1066,     KGD_DDR3_2G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V0, TYPE_DDR3, 0x99) \
    X(WINBOND_20NM_2G_D3_1066, KGD_DDR3_2G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V0, TYPE_DDR3, 0xaa)

#define LPDDR3_CONFIG_LIST \
    X(ESMT_25NM_1G_LPD3_1066_RDL, KGD_LPDDR3_1G_1066, EFUSE_DDRPAR_V1, DDRPWRAP_V0, TYPE_LPDDR3, 0x66)

/**
 * DDR版本枚举
 * 枚举值编码规则: (kgd_type | kgd_id << 8)
 * 低8位为DDR类型，高8位为KGD ID
 */
typedef enum {
#define X(name, timing_version, efuse_ddrpar_version, ddrp_wrap_v, kgd_type, kgd_id) name = kgd_type | kgd_id  << 8,
    DDR2_CONFIG_LIST
    DDR3_CONFIG_LIST
    LPDDR3_CONFIG_LIST
#undef X
} DDR_VERSION;



enum
{
    /* par */
    ODT_PD, // 0
    ODT_PU,
    CMD_RC_PD,
    CMD_RC_PU,
    CLK_RC_PD,
    CLK_RC_PU,
    DQX_RC_PD,
    DQX_RC_PU,
    VREF,
    KGD_ODT,
    KGD_DS,
    KGD_RTT_DIC,
    SKEW_DQS0R,
    SKEW_DQS1R,
    SKEW_DQRX,
    SKEW_DQS0T,
    SKEW_DQS1T,
    SKEW_DQTX,
    SKEW_TRX,
    /* flag */
    INDEX_EN,
    INDEX_ODT_PU,
    INDEX_ODT_PD,
    INDEX_CMD_PU,
    INDEX_CMD_PD,
    INDEX_CLK_PU,
    INDEX_CLK_PD,
    INDEX_DQ_PU,
    INDEX_DQ_PD,
    INDEX_VREF,
    INDEX_KGD,
    INDEX_DQSR,
    INDEX_DQST,
    INDEX_DQRX,
    INDEX_DQTX,
    DDR_PAR_NUM,
};

typedef struct
{
    int odt[5];
    int cmd_rc[5];
    int ck_rc[5];
    int dq_rc[5];
    int kgd_odt[3];
    int kgd_ds[2];
    int vref[8];
} hanming_ddr_data;

extern struct ddr_reg_value *g_ddr_param;

#ifdef CONFIG_DWC_DEBUG
#define dwc_debug(fmt, args...)  printf(fmt, ##args)
#define sys_ddrc(fmt, addr)      dwc_debug("%s addr(0x%x) 0x%x\n", fmt, addr, ddrc_readl(addr))
#define PRINT_DDRP(var)          printf("%d\t%s\t\t\t\t\t0x%x\n", __LINE__, #var, READ_INNOPHY_REG2(var))
#else
#define dwc_debug(fmt, args...)
#define sys_ddrc(fmt, addr)
#define PRINT_DDRP(var)
#endif
#endif /* __DDR_H__ */
