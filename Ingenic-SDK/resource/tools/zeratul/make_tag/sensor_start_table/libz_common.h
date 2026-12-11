#ifndef __LIBZ_TABLE_COMMON_H__
#define __LIBZ_TABLE_COMMON_H__
#include "../include/tag_common.h"
/*Hardware photosensitivity to software brightness differentiation point*/
#define HW2SW       0xeeeeeeee
#define SW_START    0x1e1e1e1e

#define PORT_PA (0)
#define PORT_PB (1)
#define PORT_PC (2)
#define PORT_PD (3)


#define GPIO_PA(n) (0*32 + n)
#define GPIO_PB(n) (1*32 + n)
#define GPIO_PC(n) (2*32 + n)
#define GPIO_PD(n) (3*32 + n)

/**
 * IRLED
 * = -1: Uncontrolled
 * = 0: High level: light on, low level: light off
 * = 1: High level: light off, low level: light on
 */
#define LED_MODE_IGNORE -1
#define LED_MODE_HIGH_ON 0
#define LED_MODE_LOW_ON  1

/**
 * gpio_ircut_mode:
 * = -1: not control
 * = 0: Voltage level trigger mode, gpio_ircut_p high level gpio_ircut_n low level, switch to night vision.
 * = 1: Voltage level trigger mode, gpio_ircut_p high level gpio_ircut_n low level, switch to night vision.
 * = 2: Edge trigger mode, gpio_ircut_edge rising edge trigger to switch to night vision
 * = 3: Edge trigger mode, gpio_ircut_edge falling edge trigger to switch to night vision
 */
#define IRCUT_MODE_IGNORE -1
#define IRCUT_MODE_LEVEL_TRIGGER_HIGH 0
#define IRCUT_MODE_LEVEL_TRIGGER_LOW  1
#define IRCUT_MODE_EDGE_TRIGGER_RISING  2
#define IRCUT_MODE_EDGE_TRIGGER_FALLING 3

/*
 * 0: night vision when below threshold.
 * 1: night vision when above threshold.
 * */
#define ADC_DIRECTION_0 0
#define ADC_DIRECTION_1 1

/**
 *  gpio control
 * */
#define INPUT           2
#define OUTPUT_HIGH     1
#define OUTPUT_LOW      0

/*
 * IR_PWM_CONTROL: Enable PWM control for IRLED
 * WL_PWM_CONTROL: Enable PWM control for LED
 * NM_PWM_CONTROL: Enable PWM normal output
 */
#define IR_PWM_CONTROL      1
#define WL_PWM_CONTROL      2
#define NM_PWM_CONTROL      4
/*pll source*/
#define APLL    0
#define MPLL    1
#define VPLL    2
/*pwm chn*/
enum{
	PWM_CHN0 =0,
	PWM_CHN1,
	PWM_CHN2,
	PWM_CHN3,
	PWM_CHN4,	/*<PRJ007 not support*/
	PWM_CHN5,	/*<PRJ007 not support*/
	PWM_CHN6,	/*<PRJ007 not support*/
	PWM_CHN7,	/*<PRJ007 not support*/
};
/*pwm gpio function*/
enum gpio_function {
	GPIO_FUNC_0 = 0x00,  /*<0000, GPIO as function 0 / device 0*/
	GPIO_FUNC_1 = 0x01,  /*<0001, GPIO as function 1 / device 1*/
	GPIO_FUNC_2 = 0x02,  /*<0010, GPIO as function 2 / device 2*/
	GPIO_FUNC_3 = 0x03,  /*<0011, GPIO as function 3 / device 3*/
	GPIO_INPUT  = 0x06,  /*<0110, GPIO as input*/
};
#endif /*__LIBZ_TABLE_COMMON_H__*/
