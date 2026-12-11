/*
 * inno_mipi.c
 *
 * Copyright (C) 2012 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include "riscv.h"
#include "../sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "inno_mipi.h"
#define MIPI_PHY_GF22
#ifdef MIPI_PHY_GF22
#define i2c_addr    0x48
#else
#define i2c_addr    0x51
#endif

#ifdef MIPI_PHY_GF22
int inno_mipi_init(void)
{
	int ret;
	unsigned char v;

	printf_debug(">>>> probe: init inno mipi csi phy GF22 <<<<\n");
#if 1
	ret = actual_innophy_write(2, i2c_addr, 0x00, 0x7d);
	if(ret) {
		printf("inno_mipi_setting() error line : %d!\n",__LINE__);
		goto error;
	}
#endif
	v = actual_innophy_read(2, i2c_addr, 0x00);
	printf_debug(">>>> func :0x00 data is 0x%08x, line : %d <<<<\n", v, __LINE__);

#if 1
	ret = actual_innophy_write(2, i2c_addr, 0x4a, 0x3f);
	if(ret) {
		printf("inno_mipi_setting() error line : %d!\n",__LINE__);
		goto error;
	}
#endif
	v = actual_innophy_read(2, i2c_addr, 0x4a);
	printf_debug(">>>> func :0x4a data is 0x%08x, line : %d <<<<\n", v, __LINE__);

#if 1
	ret = actual_innophy_write(2, i2c_addr, 0x23, 0x80);
	if(ret) {
		printf("inno_mipi_setting() error line : %d!\n",__LINE__);
		goto error;
	}
#endif
	v = actual_innophy_read(2, i2c_addr, 0x23);
	printf_debug(">>>> func :0x0b data is 0x%08x, line : %d <<<<\n", v, __LINE__);

	printf_info("*****************************************\n");
	printf_info("***                                   ***\n");
	printf_info("*** inno mipi rx phy init GF22 >>> PASS !  ***\n");
	printf_info("***                                   ***\n");
	printf_info("*****************************************\n");

	return 0;

error:
	printf("******************************************\n");
	printf("***                                    ***\n");
	printf("*** inno mipi rx phy init GF22 >>> FAILED ! ***\n");
	printf("***                                    ***\n");
	printf("******************************************\n");
	return -1;
}
#else
int inno_mipi_init(void)
{
	int ret;
	/* unsigned char v; */

	printf_debug(">>>> probe: init inno mipi csi phy T22 <<<<\n");

	ret = actual_innophy_write(2, i2c_addr, 0x1d, 0x33);
	if(ret) {
		printf("inno_mipi_setting() error line : %d i2c addr is 0x%x!\n",__LINE__,i2c_addr);
		goto error;
	}

	ret = actual_innophy_write(2, i2c_addr, 0xff, 0x01);
	if(ret) {
		printf("inno_mipi_setting() error line : %d i2c addr is 0x%x!\n",__LINE__,i2c_addr);
		goto error;
	}

	ret = actual_innophy_write(2, i2c_addr, 0x0, 0x7d);
	if(ret) {
		printf("inno_mipi_setting() error line : %d i2c addr is 0x%x!\n",__LINE__,i2c_addr);
		goto error;
	}

	printf_info("*****************************************\n");
	printf_info("***                                   ***\n");
	printf_info("*** inno mipi rx phy init T22 >>> PASS !  ***\n");
	printf_info("***                                   ***\n");
	printf_info("*****************************************\n");

	return 0;

error:
	printf("******************************************\n");
	printf("***                                    ***\n");
	printf("*** inno mipi rx phy init T22 >>> FAILED ! ***\n");
	printf("***                                    ***\n");
	printf("******************************************\n");
	return -1;

}
#endif

void inno_mipi_start(void)
{
#ifdef MIPI_PHY_GF22
	*(volatile u32 *)0x1005400c = 0 << 0;
	*(volatile u32 *)0x1005400c = 1 << 0;
	*(volatile u32 *)0x1002300c = 0 << 0;
	*(volatile u32 *)0x1002300c = 1 << 0;
#else
	*(volatile u32 *)0x1005400c = 1 << 0;
	*(volatile u32 *)0x1002300c = 1 << 0;
#endif
}
