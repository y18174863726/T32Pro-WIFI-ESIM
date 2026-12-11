/*
 *
 * Copyright (C) 2012 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#define DEBUG

#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/clk.h>
#include <linux/proc_fs.h>
#include <soc/gpio.h>

extern int jzmmc_manual_detect(int index, int on);
static __init int init_mmc_detect(void)
{
	jzmmc_manual_detect(1, 1);
	return 0;
}

static __exit void exit_mmc_detect(void)
{
	jzmmc_manual_detect(1, 0);
	return 0;
}

module_init(init_mmc_detect);
module_exit(exit_mmc_detect);

MODULE_DESCRIPTION("test");
MODULE_LICENSE("GPL");
