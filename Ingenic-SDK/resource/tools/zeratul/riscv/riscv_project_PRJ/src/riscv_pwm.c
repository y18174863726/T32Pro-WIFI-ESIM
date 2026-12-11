/*
 * Copyright (C) 2013 Ingenic Semiconductor Inc.
 * Author: Huddy <hyli@ingenic.cn>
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

#include <stdint.h>
#include <riscv.h>
#include "log.h"
#include <riscv_gpio.h>
#include <riscv_pwm.h>
#include <riscv_clk.h>


#define PWM_BASE 0x13450000
#define PWMCCFG0  0x000
#define PWMCCFG1  0x004
#define PWMENS    0x010
#define PWMENC    0x014
#define PWMEN     0x018
#define PWMUPDATE 0x020
#define PWMBUSYR  0x024
#define PWMLVL    0x030
#define PWMWCFG   0x0B0
#define PWMDES    0x100
#define PWMDEC    0x104
#define PWMDE     0x108
#define PWMDCR0   0x110
#define PWMDCR1   0x114
#define PWMDTRIG  0x120
#define PWMDFER   0x124
#define PWMDFSM   0x128
#define PWMDSR    0x130
#define PWMDSCR   0x134
#define PWMDINTC  0x138
#define PWMnDAR   0x140
#define PWMnDTLR  0x190
#define PWMOEN    0x300

#define CLK_1 0
#define CLK_2 1
#define CLK_4 2
#define CLK_8 3
#define CLK_16 4
#define CLK_32 5
#define CLK_64 6
#define CLK_128 7
#define CLK_n CLK_1

#define PWM_CLK_RATE 50000000
										

struct ingenic_pwm_chip
{
	unsigned char pwm_init_en;
	unsigned int clk100k;
	unsigned int period_ns_max;
	unsigned int period_ns_min;
};
static struct ingenic_pwm_chip ingenic_pwm = {
	.pwm_init_en = 0,
};


struct pwm_chn_config
{
	unsigned int period_ns;
	unsigned int duty_ns;
	unsigned char polarity;
	unsigned char pwm_chn_en;
};
struct pwm_chn_config g_pwmConf[PWM_CHN_NUM];


int spl_pwm_config(unsigned int channel, int duty_ns, int period_ns);
int spl_pwm_init(unsigned int clk_rate)
{
	WRITE_ADDR(CPM_BASE + CPM_CLKGR1, READ_ADDR(CPM_BASE + CPM_CLKGR1) & (~CPM_CLKGR1_PWM));//
	int n;
	if(ingenic_pwm.pwm_init_en){
		return -1;
	}
	ingenic_pwm.clk100k =(clk_rate > 0 ? clk_rate : PWM_CLK_RATE) / (1 << CLK_n) / 100000; // unit:100KHz
	ingenic_pwm.period_ns_max = 10000 * 0xffff / ingenic_pwm.clk100k;
	ingenic_pwm.period_ns_min = 10000 * 2 / ingenic_pwm.clk100k + 1;
	/* printf("clk100k=%d period_ns:max=%d,min=%d\n", ingenic_pwm.clk100k, ingenic_pwm.period_ns_max, ingenic_pwm.period_ns_min); */
	for (n = 0; n < PWM_CHN_NUM; ++n)
	{
		g_pwmConf[n].pwm_chn_en = 0;
		g_pwmConf[n].polarity = 1;
		g_pwmConf[n].period_ns = ingenic_pwm.period_ns_max;
		g_pwmConf[n].duty_ns=0;
	}

	clk_set_rate(PWM, (clk_rate > 0 ? clk_rate:PWM_CLK_RATE ));

	writel(0, PWM_BASE + PWMDCR0);
	writel(0, PWM_BASE + PWMDINTC);
	ingenic_pwm.pwm_init_en = 1;
	return 0;
}

int spl_pwm_deinit(void)
{
	ingenic_pwm.pwm_init_en = 0;
	return 0;
}

//channel: 0-4
int riscv_pwm_enable(unsigned int channel)
{
	unsigned int pwm_reg;
	if (channel > PWM_CHN_NUM-1)
		return -1;
	if(g_pwmConf[channel].pwm_chn_en){
		return -1;
	}
	pwm_reg = readl(PWM_BASE + PWMCCFG0);
	pwm_reg = pwm_reg & (~(0x0f << 4 * channel));
	pwm_reg = pwm_reg | (CLK_n << 4 * channel);
	writel(pwm_reg, PWM_BASE + PWMCCFG0);
	spl_pwm_config(channel, g_pwmConf[channel].duty_ns, g_pwmConf[channel].period_ns);
	writel(1 << channel, PWM_BASE + PWMENS);
	pwm_reg = readl(PWM_BASE + PWMOEN);
	pwm_reg |= (1 << channel);
	writel(pwm_reg, PWM_BASE + PWMOEN);
	g_pwmConf[channel].pwm_chn_en = 1;
	return 0;
}

int riscv_pwm_disable(unsigned int channel)
{
	unsigned int pwm_reg;
	if (channel > PWM_CHN_NUM - 1)
		return -1;
	if(!g_pwmConf[channel].pwm_chn_en){
		return -1;
	}
	g_pwmConf[channel].pwm_chn_en = 0;

	writel(1 << channel, PWM_BASE + PWMENC);
	pwm_reg = readl(PWM_BASE + PWMOEN);
	pwm_reg &= ~(1 << channel);
	writel(pwm_reg, PWM_BASE + PWMOEN);

	return 0;
}


int spl_pwm_config(unsigned int channel, int duty_ns, int period_ns)
{
	unsigned int high, low, period, pwm_reg;
	if (channel > PWM_CHN_NUM - 1)
		return -1;
	if (period_ns > ingenic_pwm.period_ns_max || period_ns < ingenic_pwm.period_ns_min || duty_ns > period_ns)
	{
		printf("%s:Invalid argument\n",__func__);
		return -1;
	}
	g_pwmConf[channel].period_ns = period_ns;
	g_pwmConf[channel].duty_ns = duty_ns;

	period = (ingenic_pwm.clk100k * period_ns + 5000) / 10000;
	if(g_pwmConf[channel].polarity)
	{
		high = (ingenic_pwm.clk100k * duty_ns + 5000) / 10000;
		low = period - high;
	}
	else
	{
		low = (ingenic_pwm.clk100k * duty_ns + 5000) / 10000;
		high = period - low;
	}
	if (high == 0)
	{
		pwm_reg = readl(PWM_BASE + PWMLVL);
		pwm_reg &= ~(1 << channel);
		writel(pwm_reg, PWM_BASE + PWMLVL);
	}
	else if (low == 0)
	{
		pwm_reg = readl(PWM_BASE + PWMLVL);
		pwm_reg |= (1 << channel);
		writel(pwm_reg, PWM_BASE + PWMLVL);
	}
	if (g_pwmConf[channel].pwm_chn_en)
	{
		while (readl(PWM_BASE + PWMBUSYR) & (1 << channel));
	}
	writel((high << 16) | low, PWM_BASE + PWMWCFG + 4 * channel);
	if (g_pwmConf[channel].pwm_chn_en)
		writel(1 << channel, PWM_BASE + PWMUPDATE);
	return 0;
}

int spl_pwm_set_polarity(unsigned int channel, unsigned char polarity)
{
	if (channel > PWM_CHN_NUM - 1)
		return -1;
	g_pwmConf[channel].polarity = !!polarity;
	return 0;
}

void gpio_output_pwm_set(struct pwm_config *pwmc)
{
	int i = 0;
	#if PWM_DEBUG
	printf_debug("version:%x\n",pwmc->version);
	printf_debug("CSR:%x\n",pwmc->pwm_clk_source_rate);
	printf_debug("CM:%x\n",pwmc->pwm_enable);
	#endif
	if(pwmc->pwm_enable > 0){
		spl_pwm_init(pwmc->pwm_clk_source_rate);
		for(i = 0;i < PWM_CHN_NUM; i++) {
			#if PWM_DEBUG
			printf_debug("pn:%x\n",pwmc->period_ns[i]);
			printf_debug("dn:%x\n",pwmc->duty_ns[i]);
			printf_debug("gpio:%d,%d,%d,%d,%d\n",pwmc->gpio[i].enable, pwmc->gpio[i].chn_mode, pwmc->gpio[i].port,
				pwmc->gpio[i].func, pwmc->gpio[i].pins);
			#endif
			if(pwmc->gpio[i].enable) {
				spl_pwm_config(i, pwmc->duty_ns[i], pwmc->period_ns[i]);
				if(!pwmc->gpio[i].chn_mode){
					riscv_pwm_enable(i);
					gpio_set_func(pwmc->gpio[i].port, pwmc->gpio[i].func, 1 << (pwmc->gpio[i].pins));
				}
			}
		}
	}
}
void gpio_output_pwm(struct pwm_config *pwmc)
{
	int i = 0;
	spl_pwm_init(pwmc->pwm_clk_source_rate);
	for(i = 0;i < PWM_CHN_NUM; i++) {
		if(pwmc->gpio[i].enable) {
			spl_pwm_config(i, pwmc->duty_ns[i], pwmc->period_ns[i]);
			if(pwmc->gpio[i].chn_mode){
				riscv_pwm_enable(i);
				gpio_set_func(pwmc->gpio[i].port, pwmc->gpio[i].func, 1 << (pwmc->gpio[i].pins));
			}
		}
	}
}
void set_tag_normal_pwm_output(int vinum)
{
	struct pwm_config *pwmc;
	GET_STARTTABLE_PWM(pwmc, vinum);
	gpio_output_pwm_set(pwmc);
}
