#ifndef __RISCV_ISP_H__
#define __RISCV_ISP_H__

struct vol_start_value_table {
	unsigned int vol0;
	unsigned int value;
};
#define VOL_START_TABLE_SIZE	sizeof(struct vol_start_value_table)

/**
 * IRLED
 * -1: 不受控制
 * 0: 高电平亮灯, 低电平灭灯
 * 1: 高电平灭灯, 低电平亮灯
 */
#define LED_MODE_IGNORE -1
#define LED_MODE_HIGH_ON 0
#define LED_MODE_LOW_ON  1

/**
 * IRCUT
 * -1: 不受控制
 * 0: 电平触发方式 P 高电平 N 低电平 切夜视
 * 1: 电平触发方式 N 高电平 P 低电平 切夜视
 * 2: 沿触发方式 上升沿触发 切夜视
 * 3: 沿触发方式 下降沿触发 切夜视
 */
#define IRCUT_MODE_IGNORE -1
#define IRCUT_MODE_LEVEL_TRIGGER_HIGH 0
#define IRCUT_MODE_LEVEL_TRIGGER_LOW  1
#define IRCUT_MODE_EDGE_TRIGGER_RISING  2
#define IRCUT_MODE_EDGE_TRIGGER_FALLING 3

/**
 * 光敏ADC阈值方向
 * 0: 小于阈值为夜视 1:大于阈值为夜视
 */
#define ADC_DIRECTION_0 0
#define ADC_DIRECTION_1 1
/*IR_PWM_CONTROL: PWM控制gpio_led
  WL_PWM_CONTROL：PWM控制gpio_white_led
  IR_WL_PWM_CONTROL：PWM控制gpio_led也控制PWM控制gpio_white_led
  OR_PWM_CONTROL：PWM控制pwm_gpio输出
  */
#define IR_PWM_CONTROL      1
#define WL_PWM_CONTROL      2
#define IR_WL_PWM_CONTROL   3
#define OR_PWM_CONTROL      4

typedef enum pwm_spec{
	PWM_IRLED = 0,
	PWM_WLED
} PWM_SPEC;


#endif
