#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<fcntl.h>
#include<string.h>
#include<riscv.h>
#include<adc.h>

#define ADC_BASE 0x10070000

#define ADC_ENA   0x00 //
#define ADC_CFG   0x04 //
#define ADC_CTRL  0x08 //
#define ADC_STATE 0x0C //
#define ADC_DATA0 0x10 //
#define ADC_DATA1 0x14 //
#define ADC_CLK   0x20 //
#define ADC_STB   0x24 //
#define ADC_RETM  0x28 //

#define REFER_VOL 1800 // mV
#define AUXCONST  4096

#define DEFAULT_CHN	0

#define ADC_READY_TIMEOUT	1000 // us
static void adc_init(void)
{
	unsigned int adc_reg;

	cpm_out0(CPM_CLKGR_SADC);

	writel(0, ADC_BASE + ADC_ENA);
	riscv_mdelay(3);
	writel(1 << 8 | 1 << 9 | 1 << 10, ADC_BASE + ADC_ENA);
	writel(5, ADC_BASE + ADC_STB);
	writel(2, ADC_BASE + ADC_RETM);

	adc_reg = (50 << 24) | (25 << 16) | (2 << 8) | 10;
	writel(adc_reg, ADC_BASE + ADC_CLK);
	// writel(0xff, ADC_BASE + ADC_CTRL);
}

static void adc_deinit(void)
{
	writel(1 << 15, ADC_BASE + ADC_ENA);
}

static void adc_enable(void)
{
	unsigned int adc_reg;
	adc_reg = readl(ADC_BASE + ADC_ENA);
	adc_reg |= (1 << DEFAULT_CHN);
	writel(adc_reg, ADC_BASE + ADC_ENA);
	riscv_mdelay(1);
}

static void adc_disable()
{
	unsigned int adc_reg;
	adc_reg = readl(ADC_BASE + ADC_ENA);
	adc_reg = adc_reg & ~(1 << DEFAULT_CHN);
	writel(adc_reg, ADC_BASE + ADC_ENA);
}

// mV
unsigned int get_adc_voltage()
{
	unsigned int voltage, value, polls = ADC_READY_TIMEOUT;

	do
	{
		value = readl(ADC_BASE + ADC_STATE);
		if (value & (1 << DEFAULT_CHN))
			break;
		riscv_udelay(1);
	} while (--polls);
	if (!polls) {
		printf_info("[adc] chn%d not ready\n", DEFAULT_CHN);
		return 0;
	}

	value = 0xFFF & readl(ADC_BASE + ADC_DATA0);

	voltage = value * REFER_VOL / AUXCONST;
	return voltage;
}

unsigned int adc_sample(int count)
{
	int i = 0;
	unsigned int voltage_avg = 0;
	if(count <= 0)
		return 0;
	adc_init();
	adc_enable();
	for(i = 0;i < count;i++){
		voltage_avg += get_adc_voltage();
	}
	adc_disable();
	adc_deinit();
	return voltage_avg/count;
}

