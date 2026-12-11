#ifndef  __RISCV_PWM_H
#define  __RISCV_PWM_H

#include <tag.h>
#define PWM_CHN_NUM 4

#define PORT_PA (0)
#define PORT_PB (1)
#define PORT_PC (2)
#define PORT_PD (3)

#define PWM_CHN0 0
#define PWM_CHN1 1
#define PWM_CHN2 2
#define PWM_CHN3 3

#define IR_PWM_CONTROL      1
#define WL_PWM_CONTROL      2
#define NM_PWM_CONTROL      4

#define PWM_SOUCE_CLOCK 48000000
#define PWM_DEBUG    0
void gpio_output_pwm_set(struct pwm_config *pwmc);
void gpio_output_pwm(struct pwm_config *pwmc);
void set_tag_normal_pwm_output(int vinum);//从tag中配置普通pwm使用此函数
int riscv_pwm_enable(unsigned int channel);
int riscv_pwm_disable(unsigned int channel);
int spl_pwm_init(unsigned int clk_rate);
int spl_pwm_config(unsigned int channel, int duty_ns, int period_ns);
int spl_pwm_set_polarity(unsigned int channel, unsigned char polarity);
//struct pwm_config * riscv_pwm_sample();
#endif/*CONFIG_JZ_SPL_PWM*/

