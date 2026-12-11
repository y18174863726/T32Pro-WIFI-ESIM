// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
 * Author: Keven <keven.ywhan@ingenic.com>
 */

#include <common.h>
#include <asm/arch/ddr_innophy.h>
#include <config.h>
#include <asm/global_data.h>
#ifdef CONFIG_DDRP_ODT_DQ_DRIVER_TEST
#include <serial.h>
#include <vsprintf.h>
#include <linux/ctype.h>
#endif
DECLARE_GLOBAL_DATA_PTR;

// #define HAM_DEBUG

#ifdef HAM_DEBUG
#define ham_debug(fmt, args...) \
	do                          \
{                           \
	printf(fmt, ##args);    \
} while (0)
#else
#define ham_debug(fmt, args...) \
	do                          \
{                           \
} while (0)
#endif

static int check_ParityBits(int dataBits)
{
	int m = 1;
	while ((1 << m) < (dataBits + m + 1))
	{
		m++;
	}
	return m;
}

static void get_index_ddr(int index, int data, u32 *efuse_ddr_datas)
{
	switch (index)
	{
	case 0x1:
		if(data & 0x40)
		{
			efuse_ddr_datas[ODT_PD] = efuse_ddr_datas[ODT_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_ODT_PD] = efuse_ddr_datas[INDEX_ODT_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[ODT_PU]    is %08x  get efuse_ddr_datas[ODT_PD]    is %08x\n",
					index, efuse_ddr_datas[ODT_PU], efuse_ddr_datas[ODT_PD]);
		}
		else
		{
			efuse_ddr_datas[ODT_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_ODT_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[ODT_PU]    is %08x\n", index, efuse_ddr_datas[ODT_PU]);
		}
		break;
	case 0x2:
		if(data & 0x40)
		{
			efuse_ddr_datas[ODT_PD] = efuse_ddr_datas[ODT_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_ODT_PD] = efuse_ddr_datas[INDEX_ODT_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[ODT_PU]    is %08x  get efuse_ddr_datas[ODT_PD]    is %08x\n",
					index, efuse_ddr_datas[ODT_PU], efuse_ddr_datas[ODT_PD]);
		}
		else
		{
			efuse_ddr_datas[ODT_PD] = data & 0x1f;
			efuse_ddr_datas[INDEX_ODT_PD] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[ODT_PD]    is %08x\n", index, efuse_ddr_datas[ODT_PD]);
		}
		break;
	case 0x3:
		if(data & 0x40)
		{
			efuse_ddr_datas[CMD_RC_PD] = efuse_ddr_datas[CMD_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CMD_PD] = efuse_ddr_datas[INDEX_CMD_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CMD_RC_PU] is %08x   get efuse_ddr_datas[CMD_RC_PD] is %08x\n",
					index, efuse_ddr_datas[CMD_RC_PU], efuse_ddr_datas[CMD_RC_PD]);
		}
		else
		{
			efuse_ddr_datas[CMD_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CMD_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CMD_RC_PU] is %08x\n", index, efuse_ddr_datas[CMD_RC_PU]);
		}
		break;
	case 0x4:
		if(data & 0x40)
		{
			efuse_ddr_datas[CMD_RC_PD] = efuse_ddr_datas[CMD_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CMD_PD] = efuse_ddr_datas[INDEX_CMD_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CMD_RC_PU] is %08x   get efuse_ddr_datas[CMD_RC_PD] is %08x\n",
					index, efuse_ddr_datas[CMD_RC_PU], efuse_ddr_datas[CMD_RC_PD]);
		}
		else
		{
			efuse_ddr_datas[CMD_RC_PD] = data & 0x1f;
			efuse_ddr_datas[INDEX_CMD_PD] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CMD_RC_PD] is %08x\n", index, efuse_ddr_datas[CMD_RC_PD]);
		}
		break;
	case 0x5:
		if(data & 0x40)
		{
			efuse_ddr_datas[CLK_RC_PD] = efuse_ddr_datas[CLK_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CLK_PD] = efuse_ddr_datas[INDEX_CLK_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CLK_RC_PU] is %08x   get efuse_ddr_datas[CLK_RC_PD] is %08x\n",
					index, efuse_ddr_datas[CLK_RC_PU], efuse_ddr_datas[CLK_RC_PD]);
		}
		else
		{
			efuse_ddr_datas[CLK_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CLK_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CLK_RC_PU] is %08x\n", index, efuse_ddr_datas[CLK_RC_PU]);
		}
		break;
	case 0x6:
		if(data & 0x40)
		{
			efuse_ddr_datas[CLK_RC_PD] = efuse_ddr_datas[CLK_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_CLK_PD] = efuse_ddr_datas[INDEX_CLK_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CLK_RC_PU] is %08x   get efuse_ddr_datas[CLK_RC_PD] is %08x\n",
					index, efuse_ddr_datas[CLK_RC_PU], efuse_ddr_datas[CLK_RC_PD]);
		}
		else
		{
			efuse_ddr_datas[CLK_RC_PD] = data & 0x1f;
			efuse_ddr_datas[INDEX_CLK_PD] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[CLK_RC_PD] is %08x\n", index, efuse_ddr_datas[CLK_RC_PD]);
		}
		break;
	case 0x7:
		if(data & 0x40)
		{
			efuse_ddr_datas[DQX_RC_PD] = efuse_ddr_datas[DQX_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_DQ_PD] = efuse_ddr_datas[INDEX_DQ_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[DQX_RC_PD] is %08x   get efuse_ddr_datas[DQX_RC_PU] is %08x\n",
					index, efuse_ddr_datas[DQX_RC_PD], efuse_ddr_datas[DQX_RC_PU]);
		}
		else
		{
			efuse_ddr_datas[DQX_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_DQ_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[DQX_RC_PU] is %08x\n", index, efuse_ddr_datas[DQX_RC_PU]);
		}
		break;
	case 0x8:
		if(data & 0x40)
		{
			efuse_ddr_datas[DQX_RC_PD] = efuse_ddr_datas[DQX_RC_PU] = data & 0x1f;
			efuse_ddr_datas[INDEX_DQ_PD] = efuse_ddr_datas[INDEX_DQ_PU] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[DQX_RC_PD] is %08x   get efuse_ddr_datas[DQX_RC_PU] is %08x\n",
					index, efuse_ddr_datas[DQX_RC_PD], efuse_ddr_datas[DQX_RC_PU]);
		}
		else
		{
			efuse_ddr_datas[DQX_RC_PD] = data & 0x1f;
			efuse_ddr_datas[INDEX_DQ_PD] = 1;
			ham_debug("index %08x: get efuse_ddr_datas[DQX_RC_PD] is %08x\n", index, efuse_ddr_datas[DQX_RC_PD]);
		}
		break;
	case 0x9:
		efuse_ddr_datas[KGD_ODT] = data & 0x7;
		efuse_ddr_datas[KGD_DS] = (data >> 3) & 0x3;
		efuse_ddr_datas[INDEX_KGD] = 1;
		ham_debug("index %08x: get efuse_ddr_datas[KGD_ODT]   is %08x, efuse_ddr_datas[KGD_DS]   is %08x\n",
				index, efuse_ddr_datas[KGD_ODT], efuse_ddr_datas[KGD_DS]);
		break;
	case 0xa:
		efuse_ddr_datas[VREF] = data << 1;
		efuse_ddr_datas[INDEX_VREF] = 1;
		ham_debug("index %08x: get efuse_ddr_datas[VREF]      is %08x\n", index, efuse_ddr_datas[VREF]);
		break;
	case 0xb:
		efuse_ddr_datas[SKEW_DQS1R] = efuse_ddr_datas[SKEW_DQS0R] = data;
		efuse_ddr_datas[INDEX_DQSR] = 1;
		efuse_ddr_datas[SKEW_TRX] |= 0x1;
		ham_debug("index %08x: get efuse_ddr_datas[SKEW_DQSR] is %08x\n", index, efuse_ddr_datas[SKEW_DQS0R]);
		break;
	case 0xc:
		efuse_ddr_datas[SKEW_DQS1T] = efuse_ddr_datas[SKEW_DQS0T] = data;
		efuse_ddr_datas[INDEX_DQST] = 1;
		efuse_ddr_datas[SKEW_TRX] |= 0x2;
		ham_debug("index %08x: get efuse_ddr_datas[SKEW_DQST] is %08x\n", index, efuse_ddr_datas[SKEW_DQS0T]);
		break;
	case 0xd:
		efuse_ddr_datas[SKEW_DQRX] = data;
		efuse_ddr_datas[INDEX_DQRX] = 1;
		efuse_ddr_datas[SKEW_TRX] |= 0x1;
		ham_debug("index %08x: get efuse_ddr_datas[SKEW_DQRX] is %08x\n", index, efuse_ddr_datas[SKEW_DQRX]);
		break;
	case 0xe:
		efuse_ddr_datas[SKEW_DQTX] = data;
		efuse_ddr_datas[INDEX_DQRX] = 1;
		efuse_ddr_datas[SKEW_TRX] |= 0x2;
		ham_debug("index %08x: get efuse_ddr_datas[SKEW_DQTX] is %08x\n", index, efuse_ddr_datas[SKEW_DQTX]);
		break;
	case 0xf:
		efuse_ddr_datas[SKEW_DQTX] = efuse_ddr_datas[SKEW_DQRX] = data;
		efuse_ddr_datas[INDEX_DQTX] = efuse_ddr_datas[INDEX_DQRX] = 1;
		efuse_ddr_datas[SKEW_TRX] |= 0x3;
		ham_debug("index %08x: get efuse_ddr_datas[SKEW_DQRX] is %08x   get efuse_ddr_datas[SKEW_DQTX] is %08x\n",
				index, efuse_ddr_datas[SKEW_DQRX], efuse_ddr_datas[SKEW_DQTX]);
		break;
	default:
		ham_debug("index not support!\n");
		break;
	}
}

static void get_efuse_ddr_data(int data[], int numBits, u32 *efuse_ddr_datas)
{
	int i = 0;
	int index_0 = 0, data_0 = 0;
	int index_1 = 0, data_1 = 0;
	int index_2 = 0, data_2 = 0;
	u32 j = 0;
	u32 get_ddr_datas[KGD_RTT_DIC] = {0};

	ham_debug("data is: ");
	for (i = numBits - 1; i >= 0; i--)
	{
		ham_debug("%d ", data[i]);
		if((i == 1 || i == 6 || i == 11 || i == 16 || i == 21 || i == 24 || i == 26) && 0 == data[0])
			ham_debug("| ");
		else if((i == 1 || i == 8 || i == 12 || i == 19 || i == 23 || i == 30 || i == 34 || i == 38 ) && 1 == data[0])
			ham_debug("| ");
	}
	ham_debug("\n");

	if (data[0])
	{
		ham_debug("          Index  |       DATA    |  Index  |     DATA      |  Index  |     DATA      | Index\n");
		efuse_ddr_datas[INDEX_EN] = 1;
		for (i = 1, j = 0; j < 7; i++, j++)
			data_0 |= (data[i] & 0x1) << j;
		for (i = 0, j = 0; j < 4; i++, j++)
			index_0 |= (data[i] & 0x1) << j;
		for (i = 0, j = 0; j < 7; i++, j++)
			data_1 |= (data[i] & 0x1) << j;
		for (i = 0, j = 0; j < 4; i++, j++)
			index_1 |= (data[i] & 0x1) << j;
		for (i = 0, j = 0; j < 7; i++, j++)
			data_2 |= (data[i] & 0x1) << j;
		for (i = 0, j = 0; j < 4; i++, j++)
			index_2 |= (data[i] & 0x1) << j;
		get_index_ddr(index_0, data_0, efuse_ddr_datas);
		get_index_ddr(index_1, data_1, efuse_ddr_datas);
		get_index_ddr(index_2, data_2, efuse_ddr_datas);
	}
	else
	{
		ham_debug("                VREF     |  DS |  RTT  |  DATA_RC  |   CK_RC   |   CMD_RC  |    ODT    | Index\n");
		efuse_ddr_datas[INDEX_EN] = 0;
		for (i = 1, j = 0; j < (sizeof(((hanming_ddr_data *)0)->odt) / 4); j++, i++)
			get_ddr_datas[ODT_PD] = get_ddr_datas[ODT_PU] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->cmd_rc) / 4); j++, i++)
			get_ddr_datas[CMD_RC_PD] = get_ddr_datas[CMD_RC_PU] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->ck_rc) / 4); j++, i++)
			get_ddr_datas[CLK_RC_PD] = get_ddr_datas[CLK_RC_PU] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->dq_rc) / 4); j++, i++)
			get_ddr_datas[DQX_RC_PD] = get_ddr_datas[DQX_RC_PU] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->kgd_odt) / 4); j++, i++)
			get_ddr_datas[KGD_ODT] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->kgd_ds) / 4); j++, i++)
			get_ddr_datas[KGD_DS] |= (data[i] & 0x1) << j;

		for (i = 0, j = 0; j < (sizeof(((hanming_ddr_data *)0)->vref) / 4); j++, i++)
			get_ddr_datas[VREF] |= (data[i] & 0x1) << j;

		memcpy(efuse_ddr_datas, get_ddr_datas, sizeof(get_ddr_datas));
	}
}

static int check_HammingCode(int hammingCode[], int numBits, u32 *efuse_ddr_datas)
{
	int numParityBits = check_ParityBits(numBits);
	u32 zero_parity = 0;
	int position = 0;
	int bitMask = 0;
	int parity = 0;
	int i, j;
	int decodedData = 0;
	int dataBits[numBits];
	int dataIndex = 0;

	for (i = 0; i < numParityBits; i++)
	{
		position = (1 << i);
		bitMask = position;
		parity = 0;

		for (j = position; j <= numBits + numParityBits; j++)
		{
			if (j & bitMask)
			{
				/* 0 ^ 0 = 0; 1 ^ 0 = 1*/
				parity ^= hammingCode[j - 1];
			}
		}
		zero_parity |= parity << i;
	}

	if (zero_parity != 0)
	{
		ham_debug("efuse data Err!!!\n");
		return 0;
	}
	else
	{
		ham_debug("data is right\n");
	}

	for (i = 0, j = 0; i < numBits + numParityBits; i++)
	{
		if ((i + 1) == (1 << j))
		{
			j++;
		}
		else
		{
			dataBits[dataIndex++] = hammingCode[i];
		}
	}

	for (i = 0; i < numBits; i++)
	{
		decodedData |= dataBits[i] << i;
	}
	get_efuse_ddr_data(dataBits, numBits, efuse_ddr_datas);
	return decodedData;
}

static void ddr_par_init(u32 *ddr_drv_config)
{
    static const unsigned int init_ddr_par[EFUSE_DDRPAR_NUM][INDEX_EN] = {
#define X(suffix, ...) [EFUSE_DDRPAR_##suffix] = __VA_ARGS__,
        DDRPAR_CONFIG_LIST
#undef X
    };

    memcpy(ddr_drv_config, init_ddr_par[gd->arch.gi->ddr_config.ddr_par.efuse_ddrpar_v], sizeof(init_ddr_par[0]));
}

#ifdef CONFIG_DDRP_ODT_DQ_DRIVER_TEST
static int ddr_parse_hex_u32(const char *s, char **end, unsigned int *out)
{
    const char *q = s;
    char *ep;
    unsigned long val;
    int digits = 0;

    if (q[0] == '0' && (q[1] == 'x' || q[1] == 'X'))
        q += 2;
    while (isxdigit((unsigned char)q[digits]))
        digits++;
    if (digits == 0 || digits > 8)
        return -1;

    val = simple_strtoul(s, &ep, 16);
    if (ep == s)
        return -1;

    *out = (unsigned int)val;
    *end = ep;
    return 0;
}

static void ddr_odt_dq_driver_input(u32 *ddr_drv_config)
{
    unsigned int v[6] = {0};
    char buf[128];
    char *p = buf;
    char *end;
    int i = 0, n = 0, c;

    printf("input: <odt> <cmd> <clk> <dq> <rtt> <dic>\n");
    while (i < (int)sizeof(buf) - 1) {
        c = serial_getc();
        if (c < 0)
            continue;
        serial_putc(c);
        if (c == '\r' || c == '\n')
            break;
        buf[i++] = c;
    }
    buf[i] = '\0';
    while (n < 6 && *p) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (!*p)
            break;
        if (ddr_parse_hex_u32(p, &end, &v[n]) != 0)
            break;
        p = end;
        n++;
    }
    if (n != 6) {
        printf("\n invalid input, keep default\n");
        return;
    }
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p != '\0' ||
        v[0] > 0x1f || v[1] > 0x1f || v[2] > 0x1f || v[3] > 0x1f ||
        v[4] > 0x7 || v[5] > 0x3) {
        printf("\n invalid input, keep default\n");
        return;
    }

    ddr_drv_config[ODT_PD]    = ddr_drv_config[ODT_PU] = v[0];
    ddr_drv_config[CMD_RC_PD] = ddr_drv_config[CMD_RC_PU] = v[1];
    ddr_drv_config[CLK_RC_PD] = ddr_drv_config[CLK_RC_PU] = v[2];
    ddr_drv_config[DQX_RC_PD] = ddr_drv_config[DQX_RC_PU] = v[3];
    ddr_drv_config[KGD_ODT] = v[4];
    ddr_drv_config[KGD_DS] = v[5];
    printf("\n odt&driver set success!\n");
    printf("ODT %x\n", v[0]);
    printf("CMD %x\n", v[1]);
    printf("CLK %x\n", v[2]);
    printf("DQX %x\n", v[3]);
    printf("rtt %x\n", v[4]);
    printf("dic %x\n", v[5]);
}
#endif

static void set_ddr_par(u32 *efuse_ddr_data, u32 *ddr_drv_config, int par_size)
{
	u32 kgd_dic = efuse_ddr_data[KGD_DS];

#ifdef CONFIG_DDR_TYPE_DDR3 // D.I.C: bit 1 5        RTT:2 6 9
	u32 kgd_rtt = efuse_ddr_data[KGD_ODT];
	efuse_ddr_data[KGD_RTT_DIC]  = ((kgd_rtt & 0x1) << 2) | ((kgd_rtt & 0x2) << 5) | ((kgd_rtt & 0x4) << 7);
	efuse_ddr_data[KGD_RTT_DIC] |= ((kgd_dic & 0x1) << 1) | ((kgd_dic & 0x2) << 4);

#elif defined(CONFIG_DDR_TYPE_DDR2) // D.I.C: bit 1      RTT: 2 6
	u32 kgd_rtt = efuse_ddr_data[KGD_ODT];
	efuse_ddr_data[KGD_RTT_DIC]  = ((kgd_rtt & 0x1) << 2) | ((kgd_rtt & 0x2) << 5);
	efuse_ddr_data[KGD_RTT_DIC] |= ((kgd_dic & 0x1) << 1);

#else // LPDDR2/3
	efuse_ddr_data[KGD_RTT_DIC]  = (kgd_dic & 0x3);
#endif

	memcpy(ddr_drv_config, efuse_ddr_data, par_size);
}

void dump_ddr_par(u32 *ddr_drv_config)
{
	ham_debug("---------------------------------------------------\n");
	ham_debug("efuse_test ODT_PU       %08x\n", ddr_drv_config[ODT_PU]);
	ham_debug("efuse_test ODT_PD       %08x\n", ddr_drv_config[ODT_PD]);
	ham_debug("efuse_test CMD_RC_PU    %08x\n", ddr_drv_config[CMD_RC_PU]);
	ham_debug("efuse_test CMD_RC_PD    %08x\n", ddr_drv_config[CMD_RC_PD]);
	ham_debug("efuse_test CLK_RC_PU    %08x\n", ddr_drv_config[CLK_RC_PU]);
	ham_debug("efuse_test CLK_RC_PD    %08x\n", ddr_drv_config[CLK_RC_PD]);
	ham_debug("efuse_test DQX_RC_PU    %08x\n", ddr_drv_config[DQX_RC_PU]);
	ham_debug("efuse_test DQX_RC_PD    %08x\n", ddr_drv_config[DQX_RC_PD]);
	ham_debug("efuse_test KGD_ODT      %08x\n", ddr_drv_config[KGD_ODT]);
	ham_debug("efuse_test KGD_DS       %08x\n", ddr_drv_config[KGD_DS]);
	ham_debug("efuse_test KGD_RTT_DIC  %08x\n", ddr_drv_config[KGD_RTT_DIC]);
	ham_debug("efuse_test SKEW_DQS0R   %08x\n", ddr_drv_config[SKEW_DQS0R]);
	ham_debug("efuse_test SKEW_DQS1R   %08x\n", ddr_drv_config[SKEW_DQS1R]);
	ham_debug("efuse_test SKEW_DQRX    %08x\n", ddr_drv_config[SKEW_DQRX]);
	ham_debug("efuse_test SKEW_DQS0T   %08x\n", ddr_drv_config[SKEW_DQS0T]);
	ham_debug("efuse_test SKEW_DQS1T   %08x\n", ddr_drv_config[SKEW_DQS1T]);
	ham_debug("efuse_test SKEW_DQTX    %08x\n", ddr_drv_config[SKEW_DQTX]);
	ham_debug("efuse_test VREF         %08x\n", ddr_drv_config[VREF]);
	ham_debug("efuse_test SKEW_TRX     %08x\n", ddr_drv_config[SKEW_TRX]);
	ham_debug("efuse_test INDEX_EN     %08x\n", ddr_drv_config[INDEX_EN]);
	ham_debug("efuse_test INDEX_ODT_PU %08x\n", ddr_drv_config[INDEX_ODT_PU]);
	ham_debug("efuse_test INDEX_ODT_PD %08x\n", ddr_drv_config[INDEX_ODT_PD]);
	ham_debug("efuse_test INDEX_CMD_PU %08x\n", ddr_drv_config[INDEX_CMD_PU]);
	ham_debug("efuse_test INDEX_CMD_PD %08x\n", ddr_drv_config[INDEX_CMD_PD]);
	ham_debug("efuse_test INDEX_CLK_PU %08x\n", ddr_drv_config[INDEX_CLK_PU]);
	ham_debug("efuse_test INDEX_CLK_PD %08x\n", ddr_drv_config[INDEX_CLK_PD]);
	ham_debug("efuse_test INDEX_DQ_PU  %08x\n", ddr_drv_config[INDEX_DQ_PU]);
	ham_debug("efuse_test INDEX_DQ_PD  %08x\n", ddr_drv_config[INDEX_DQ_PD]);
	ham_debug("efuse_test INDEX_KGD    %08x\n", ddr_drv_config[INDEX_KGD]);
	ham_debug("---------------------------------------------------\n");

}

void get_ddr_par(u32 *ddr_drv_config, int par_size)
{
	int i = 0;
	u32 efuse_ddr_data[DDR_PAR_NUM] = {0};
	int decodedData = 0, hamming_data0 = 0, hamming_data1 = 0;
	int dataBits = sizeof(hanming_ddr_data) / 4 + 1;
	int numParityBits = check_ParityBits(dataBits);
	int hammingCode[dataBits + numParityBits + 1];

	ddr_par_init(efuse_ddr_data);

	hamming_data0 = *((volatile u32 *)(0xb3540220)) & 0xffffff00;;
	hamming_data1 = *((volatile u32 *)(0xb3540224)) & 0xffff;

	hamming_data0 = ((hamming_data0 >> 8) & 0xffffff) | (((hamming_data1 & 0xff) << 24) & 0xff000000);
	hamming_data1 = (hamming_data1 >> 8) & 0xff;
	// printf("%p %08x %08x\n", &hamming_data0, hamming_data0, hamming_data1);
    printf("%08x %08x %p %08x %08x\n", gd->arch.gi->soc.d32, gd->arch.gi->ddr_config.d32, &hamming_data0, hamming_data0, hamming_data1);

	if(0 == hamming_data0 && 0 == hamming_data1)
	{
		ham_debug("The data inside the eFuse is empty.\n");
		goto set_ddrp_par;
	}

	ham_debug("hamming_data is %08x %08x, data is: \n", hamming_data0, hamming_data1);

	for (i = 0; i < (dataBits + numParityBits + 1); i++)
	{
		if(i < 32)
		{
			hammingCode[i] = (hamming_data0 >> i) & 0x1;
			ham_debug("%d ", hammingCode[i]);
		}
		else{
			hammingCode[i] = (hamming_data1 >> i) & 0x1;
			ham_debug("%d ", hammingCode[i]);
		}

	}
	ham_debug("\ndataBits is %d\n", dataBits);
	decodedData = check_HammingCode(hammingCode, dataBits, efuse_ddr_data);
	ham_debug("Decoded Data: %08x\n", decodedData);

set_ddrp_par:

#ifdef CONFIG_DDRP_ODT_DQ_DRIVER_TEST
	ddr_odt_dq_driver_input(efuse_ddr_data);
#endif
	set_ddr_par(efuse_ddr_data, ddr_drv_config, par_size);

}
