#include <stdint.h>
#include <riscv.h>
#include "log.h"
#include <riscv_gpio.h>

// gpio: GPIO_P*()
// lev: 0:2mA, 1:4mA, 2:8mA, 3:12mA
void gpio_set_driver_strength(unsigned gpio, unsigned lev)
{
	unsigned port = gpio / 32;
	unsigned pin = gpio % 32;
	unsigned pin_offs = (pin % 16) * 2;

	if (lev > 3)
		lev = 3;
#if 1
	else if (lev < 1)
		lev = 1;
#endif

	if (pin > 15)
	{
		if (lev & 0x01)
			writel(1 << pin_offs, GPIO_PXDSHS(port));
		else
			writel(1 << pin_offs, GPIO_PXDSHC(port));

		if (lev & 0x02)
			writel(1 << (pin_offs+1), GPIO_PXDSHS(port));
		else
			writel(1 << (pin_offs+1), GPIO_PXDSHC(port));
	}
	else
	{
		if (lev & 0x01)
			writel(1 << pin_offs, GPIO_PXDSLS(port));
		else
			writel(1 << pin_offs, GPIO_PXDSLC(port));

		if (lev & 0x02)
			writel(1 << (pin_offs+1), GPIO_PXDSLS(port));
		else
			writel(1 << (pin_offs+1), GPIO_PXDSLC(port));
	}
}

void gpio_set_pull(unsigned gpio, enum gpio_pull pull)
{
	unsigned port = gpio / 32;
	unsigned pin = gpio % 32;
	if (pull == GPIO_PULL_UP){
		writel(1 << pin, GPIO_PXPUENS(port));
		writel(1 << pin, GPIO_PXPDENC(port));
	}
	else if (pull == GPIO_PULL_DOWN){
		writel(1 << pin, GPIO_PXPUENC(port));
		writel(1 << pin, GPIO_PXPDENS(port));
	}
	else if (pull == GPIO_DISABLE_PULL){
		writel(1 << pin, GPIO_PXPUENC(port));
		writel(1 << pin, GPIO_PXPDENC(port));
	}
}

void dump_gpio_func( unsigned int gpio)
{
	unsigned group = gpio / 32;
	unsigned pin = gpio % 32;
	int d = 0;
	unsigned int base = GPIO_BASE + 0x1000 * group;
	d = d | ((readl(base + PXINT) >> pin) & 1) << 3;
	d = d | ((readl(base + PXMSK) >> pin) & 1) << 2;
	d = d | ((readl(base + PXPAT1) >> pin) & 1) << 1;
	d = d | ((readl(base + PXPAT0) >> pin) & 1) << 0;
    printf_debug("gpio[%d] fun %x\n",gpio,d);
}

uint32_t riscv_read_gpio(uint8_t pin)
{
    uint32_t lev;
	uint32_t gpio_base;
	uint32_t step = 0x1000;
	uint32_t gpio_index = pin/32;
	uint32_t gpio_pin = pin%32;

	gpio_base = GPIO_BASE + step * gpio_index;
    *(volatile uint32_t *)(gpio_base+PXPAT1S)= (1U<<gpio_pin);

    lev =   ( *(volatile uint32_t*)(gpio_base+PXPIN) )&(1<<gpio_pin);
    return  lev>>pin;
}

/* void gpio_output_pwm(struct pwm_config *pwmc) */
/* { */
/* 	int i = 0; */
/* 	for(i = 0;i < PWM_CHN_NUM; i++) { */
/* 		if(pwmc->gpio[i].enable) { */
/* 			if(pwmc->gpio[i].chn_mode){ */
/* 				riscv_pwm_enable(i); */
/* 				gpio_set_func(pwmc->gpio[i].port, pwmc->gpio[i].func, 1 << (pwmc->gpio[i].pins)); */
/* 			} */
/* 		} */
/* 	} */
/* } */

#define writel(b, addr) (*(volatile unsigned int *)(addr)) = (b)

static inline int is_gpio_from_chip(int gpio_num)
{
	return gpio_num < (GPIO_NR_PORTS * 32) ? 1 : 0;
}

void gpio_set_func(enum gpio_port n, enum gpio_function func, uint32_t pins)
{
	unsigned int step = 0x1000;
	unsigned int base = GPIO_BASE + step * n;

	writel(func & 0x8? pins : 0, base + PXINTS);
	writel(func & 0x4? pins : 0, base + PXMSKS);
	writel(func & 0x2? pins : 0, base + PXPAT1S);
	writel(func & 0x1? pins : 0, base + PXPAT0S);

	writel(func & 0x8? 0 : pins, base + PXINTC);
	writel(func & 0x4? 0 : pins, base + PXMSKC);
	writel(func & 0x2? 0 : pins, base + PXPAT1C);
	writel(func & 0x1? 0 : pins, base + PXPAT0C);

	writel(func & 0x10? 0 : pins, base + PXPUENC);
	writel(func & 0x10? pins : 0, base + PXPUENS);

	writel(func & 0x20? 0 : pins, base + PXPDENC);
	writel(func & 0x20? pins : 0, base + PXPDENS);
}

void riscv_gpio_set_func(unsigned gpio, enum gpio_function func)
{
    unsigned port = gpio / 32;
    unsigned pin = gpio % 32;
	gpio_set_func(port, func, 1<<pin);
}

void gpio_port_set_value(int port, int pin, int value)
{
    if (value)
        writel(1 << pin, GPIO_PXPAT0S(port));
    else
        writel(1 << pin, GPIO_PXPAT0C(port));
}

void gpio_port_direction_input(int port, int pin)
{
    writel(1 << pin, GPIO_PXINTC(port));
    writel(1 << pin, GPIO_PXMSKS(port));
    writel(1 << pin, GPIO_PXPAT1S(port));
}

void gpio_port_direction_output(int port, int pin, int value)
{
    writel(1 << pin, GPIO_PXINTC(port));
    writel(1 << pin, GPIO_PXMSKS(port));
    writel(1 << pin, GPIO_PXPAT1C(port));

    gpio_port_set_value(port, pin, value);
}

int gpio_direction_input(unsigned gpio)
{
    unsigned port = gpio / 32;
    unsigned pin = gpio % 32;
    if(is_gpio_from_chip(gpio)) {
        gpio_port_direction_input(port, pin);
    }

    return 0;
}

int gpio_direction_output(unsigned gpio, int value)
{
    unsigned port = gpio / 32;
    unsigned pin = gpio % 32;
    if(is_gpio_from_chip(gpio)) {
        gpio_port_direction_output(port, pin, value);
    }

    return 0;
}
