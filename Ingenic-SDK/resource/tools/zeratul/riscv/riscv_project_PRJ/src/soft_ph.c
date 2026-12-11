#include <riscv.h>
#include "log.h"
#include <tag.h>
#include <riscv_isp.h>
#include <riscv_gpio.h>
#include <soft_ph.h>
#include <libz_sensor.h>
#include<riscv_pwm.h>

static int soft_ph_is_hw2sw(unsigned int vol)
{
	return vol == HW2SW || vol == HW2SW_HIGH;
}

static int soft_ph_find_split(struct vol_start_value_table *table, int len, int start)
{
	int i;

	for (i = start; i < len; i++) {
		if (soft_ph_is_hw2sw(table[i].vol0)) {
			return i;
		}
	}

	return -1;
}

static int soft_ph_lookup_table(struct vol_start_value_table *table, int len, int luma, int skip_hw_table)
{
	int i = 0;
	int end = len;
	int split = -1;

	if (table == NULL || len <= 0) {
		return 0;
	}

	split = soft_ph_find_split(table, len, 0);
	if (skip_hw_table && split >= 0) {
		i = split + 1;
		split = soft_ph_find_split(table, len, i);
	}
	if (split >= 0) {
		end = split;
	}
	if (i >= end) {
		return 0;
	}

	for (; i < end; i++) {
		if (luma < table[i].vol0) {
			return table[i].value;
		}
	}

	return table[end - 1].value;
}

/* 0: 白天，1: 夜视。 */
int check_is_day_or_night(int vinum,int luma,int mode)
{
	int is_night = 0;
	char *p = NULL;
	char *ir_index = NULL;
	char *wl_index = NULL;
	switch(vinum){
	case 0:
		ir_index = "ir_mode_s0=";
		wl_index = "wl_mode_s0=";
		break;
	case 1:
		ir_index = "ir_mode_s1=";
		wl_index = "wl_mode_s1=";
		break;
	case 2:
		ir_index = "ir_mode_s2=";
		wl_index = "wl_mode_s2=";
		break;
	case 3:
		ir_index = "ir_mode_s3=";
		wl_index = "wl_mode_s3=";
		break;
	default:
		printf("set sensor index error\n");
		return 0;
	}
	struct vol_start_value_table_info *info;
	GET_STARTTABLE_INFO(info, vinum);

	if(mode == 0){
		/* 检查 ir_mode 配置。 */
		if(g_envP != NULL) {
			p = strstr(g_envP, ir_index);
			if(p != NULL) {
				if(strncmp((p+strlen(ir_index)), "off", 3) == 0) {
					printf_info("irmode off\n");
					return 0;
				}else if(strncmp((p+strlen(ir_index)), "on", 2) == 0) {
					printf_info("irmode on\n");
					return 1;
				}
			}
		}
	}else if(mode == 1){
		if(info->gpio_white_led < 0 || info->gpio_white_led_trigger < 0)
			return -1;
		/* 检查 wl_mode 配置。 */
		if(g_envP != NULL) {
			p = strstr(g_envP, wl_index);
			if(p != NULL) {
				if(strncmp((p+strlen(wl_index)), "off", 3) == 0) {
					printf_info("wlmode off\n");
					return 0;
				}else if(strncmp((p+strlen(wl_index)), "on", 2) == 0) {
					printf_info("wlmode on\n");
					return 1;
				}
			}
		}
	}

	/* 自动模式根据光敏值判断昼夜。 */
	if(info->adc_value < 0)
		return 0;

	if(info->adc_direction == 0) {
		if(luma > info->adc_value) {
			is_night = 0;
		} else {
			is_night = 1;
		}
	} else {
		if(luma > info->adc_value) {
			is_night = 1;
		} else {
			is_night = 0;
		}
	}

	printf_debug("vinum:%d adc_value:%d adc_direction:%d luma_or_adc:%d is_night:%d\n", vinum, info->adc_value, info->adc_direction, luma, is_night);
	return is_night;
}
static void pwm_led_off(struct pwm_config *pwmc, int led_mode, int off_level)
{
	int i;

	for (i = 0; i < PWM_CHN_NUM; i++) {
		if (pwmc->gpio[i].enable && (pwmc->gpio[i].chn_mode & led_mode)) {
			riscv_pwm_disable(i);
			gpio_port_direction_output(pwmc->gpio[i].port, pwmc->gpio[i].pins, off_level);
		}
	}
}

static void pwm_led_on(struct pwm_config *pwmc, int led_mode, int polarity)
{
	int i;

	spl_pwm_init(pwmc->pwm_clk_source_rate);
	for (i = 0; i < PWM_CHN_NUM; i++) {
		if (pwmc->gpio[i].enable && (pwmc->gpio[i].chn_mode & led_mode)) {
			spl_pwm_set_polarity(i, polarity);
			spl_pwm_config(i, pwmc->duty_ns[i], pwmc->period_ns[i]);
			riscv_pwm_enable(i);
			gpio_set_func(pwmc->gpio[i].port, pwmc->gpio[i].func, 1 << pwmc->gpio[i].pins);
		}
	}
}

/* 配置白光灯模式。 */
int set_white_led(int vinum, int is_night)
{
	struct vol_start_value_table_info *info;
	GET_STARTTABLE_INFO(info, vinum);
	struct pwm_config *pwmc;
	GET_STARTTABLE_PWM(pwmc, vinum);

	if(info->gpio_white_led < 0 || info->gpio_white_led_trigger < 0)
		return -1;

	if (info->gpio_white_led_trigger == LED_MODE_LOW_ON) {
		if(is_night == 0){
			if(pwmc->pwm_enable & WL_PWM_CONTROL){
				pwm_led_off(pwmc, WL_PWM_CONTROL, 1);
			}else{
				gpio_direction_output(info->gpio_white_led,1); /* 白天关闭白光灯。 */
			}
		}
		else if(is_night == 1){
			if(pwmc->pwm_enable & WL_PWM_CONTROL){
				pwm_led_on(pwmc, WL_PWM_CONTROL, 0);
			}else{
				gpio_direction_output(info->gpio_white_led, 0); /* 夜晚打开白光灯。 */
			}
		}
	}else if(info->gpio_white_led_trigger == LED_MODE_HIGH_ON){
		if(is_night == 0) {
			if(pwmc->pwm_enable & WL_PWM_CONTROL){
				pwm_led_off(pwmc, WL_PWM_CONTROL, 0);
			}else{
				gpio_direction_output(info->gpio_white_led, 0); /* 白天关闭白光灯。 */
			}
		}else {
			if(pwmc->pwm_enable & WL_PWM_CONTROL){
				pwm_led_on(pwmc, WL_PWM_CONTROL, 1);
			}else{
				gpio_direction_output(info->gpio_white_led, 1); /* 夜晚打开白光灯。 */
			}
		}
	}
	return 0;
}



/**
 * 根据白天夜视模式设置红外灯和红外偏光片
 */
unsigned int set_irled_and_ircut(int vinum, int is_night)
{
	struct vol_start_value_table_info *info;
	GET_STARTTABLE_INFO(info, vinum);
	struct pwm_config *pwmc;
	GET_STARTTABLE_PWM(pwmc, vinum);

	printf_debug("set_irled_and_ircut vinum:%d led mode:%d led gpio:%d\n", vinum, info->gpio_led_mode, info->gpio_led);
	// 红外灯处理
	if((info->gpio_led_mode == LED_MODE_HIGH_ON)) {
		if(is_night) {
			if(info->gpio_led >= 0) {
				if(pwmc->pwm_enable & IR_PWM_CONTROL){
					pwm_led_on(pwmc, IR_PWM_CONTROL, 1);
					printf_debug("pwm on irled\n");
				}else{
					gpio_direction_output(info->gpio_led, 1);
					printf_debug("hign on gpio %d up\n", info->gpio_led);
				}
			}
		} else {
			if(info->gpio_led >= 0) {
				if(pwmc->pwm_enable & IR_PWM_CONTROL){
					pwm_led_off(pwmc, IR_PWM_CONTROL, 0);
				}else{
					gpio_direction_output(info->gpio_led, 0);
				}
			}
		}
	} else if(info->gpio_led_mode == LED_MODE_LOW_ON){
		if(is_night) {
			if(info->gpio_led >= 0) {
				if(pwmc->pwm_enable & IR_PWM_CONTROL){
					pwm_led_on(pwmc, IR_PWM_CONTROL, 0);
					printf_debug("pwm on irled\n");
				}else{
					gpio_direction_output(info->gpio_led, 0);
					printf_debug("low on gpio %d down\n", info->gpio_led);
				}
			}
		} else {
			if(info->gpio_led >= 0) {
				if(pwmc->pwm_enable & IR_PWM_CONTROL){
					pwm_led_off(pwmc, IR_PWM_CONTROL, 1);
				}else{
					gpio_direction_output(info->gpio_led, 1);
				}
			}
		}
	}

	printf_debug("set_irled_and_ircut vinum:%d ircut mode:%d ircut p:%d ircut n:%d\n", vinum, info->gpio_ircut_mode,
																			info->gpio_ircut_p, info->gpio_ircut_n);
	// IRCUT
	switch(info->gpio_ircut_mode) {
	case IRCUT_MODE_LEVEL_TRIGGER_HIGH:
		{
			if(info->gpio_ircut_p >= 0 && info->gpio_ircut_n >= 0) {
				if(is_night) {
					gpio_direction_output(info->gpio_ircut_p, 1);
					gpio_direction_output(info->gpio_ircut_n, 0);
				} else {
					gpio_direction_output(info->gpio_ircut_p, 0);
					gpio_direction_output(info->gpio_ircut_n, 1);
				}
			}
		}
		break;
	case IRCUT_MODE_LEVEL_TRIGGER_LOW:
		{
			if(info->gpio_ircut_p >= 0 && info->gpio_ircut_n >= 0) {
				if(is_night) {
					gpio_direction_output(info->gpio_ircut_p, 0);
					gpio_direction_output(info->gpio_ircut_n, 1);
				} else {
					gpio_direction_output(info->gpio_ircut_p, 1);
					gpio_direction_output(info->gpio_ircut_n, 0);
				}
			}
		}
		break;
	case IRCUT_MODE_EDGE_TRIGGER_RISING:
		{
			if(info->gpio_ircut_edge >= 0) {
				if (is_night) {
					gpio_direction_output(info->gpio_ircut_edge, 0);
					riscv_mdelay(1);
					gpio_direction_output(info->gpio_ircut_edge, 1);
				}
			}
		}
		break;
	case IRCUT_MODE_EDGE_TRIGGER_FALLING:
		{
			if(info->gpio_ircut_edge >= 0) {
				if (is_night) {
					gpio_direction_output(info->gpio_ircut_edge, 1);
					riscv_mdelay(1);
					gpio_direction_output(info->gpio_ircut_edge, 0);
				}
			}
		}
		break;
	default:
		break;
	}
	return 0;
}

int get_ae_table_value(int vinum, int luma, int is_night, int soft_ph, int is_sec)
{
	int table_value = 0;
	int table_day_sec_len = 0;
	int table_night_sec_len = 0;
	struct vol_start_value_table_info *addr = NULL;
	struct vol_start_value_table *table_day = NULL;
	struct vol_start_value_table *table_night = NULL;
	if(is_sec == 1){ /* 首次查表。 */
		GET_STARTTABLE_INFO(addr, vinum);
		table_day = g_startAeTableData[vinum];
		table_night = g_startAeTableData[vinum] + addr->len_day_table;
	}else{ /* 软光敏二次查表。 */
		if(vinum == 0){
			if(is_night == 0){
				table_day_sec_len   = sizeof(sensor0_table_day_sec) / sizeof(struct vol_start_value_table);
				table_day = (struct vol_start_value_table *)sensor0_table_day_sec;
			}else{
				table_night_sec_len = sizeof(sensor0_table_night_sec) / sizeof(struct vol_start_value_table);
				table_night = (struct vol_start_value_table *)sensor0_table_night_sec;
			}
		}
#if SENSOR_NUM > 1
		else if(vinum == 1){
			if(is_night == 0){
				table_day_sec_len   = sizeof(sensor1_table_day_sec) / sizeof(struct vol_start_value_table);
				table_day = (struct vol_start_value_table *)sensor1_table_day_sec;
			}else{
				table_night_sec_len = sizeof(sensor1_table_night_sec) / sizeof(struct vol_start_value_table);
				table_night = (struct vol_start_value_table *)sensor1_table_night_sec;
			}
		}
#endif
#if SENSOR_NUM > 2
		else if(vinum == 2){
			if(is_night == 0){
				table_day_sec_len   = sizeof(sensor2_table_day_sec) / sizeof(struct vol_start_value_table);
				table_day = (struct vol_start_value_table *)sensor2_table_day_sec;
			}else{
				table_night_sec_len = sizeof(sensor2_table_night_sec) / sizeof(struct vol_start_value_table);
				table_night = (struct vol_start_value_table *)sensor2_table_night_sec;
			}
		}
#endif
#if SENSOR_NUM > 3
		else if(vinum == 3){
			if(is_night == 0){
				table_day_sec_len   = sizeof(sensor3_table_day_sec) / sizeof(struct vol_start_value_table);
				table_day = (struct vol_start_value_table *)sensor3_table_day_sec;
			}else{
				table_night_sec_len = sizeof(sensor3_table_night_sec) / sizeof(struct vol_start_value_table);
				table_night = (struct vol_start_value_table *)sensor3_table_night_sec;
			}
		}
#endif
		else{
			printf("get_ae_table_value vinum error\n");
		}
	}

	if(is_sec == 1){
		if(is_night == 0) {
			table_value = soft_ph_lookup_table(table_day, addr->len_day_table, luma, soft_ph);
		} else {
			table_value = soft_ph_lookup_table(table_night, addr->len_night_table, luma, soft_ph);
		}
	}else{
		if(is_night == 0) {
			table_value = soft_ph_lookup_table(table_day, table_day_sec_len, luma, 0);
		} else {
			table_value = soft_ph_lookup_table(table_night, table_night_sec_len, luma, 0);
		}
	}
	if(soft_ph){
		printf_debug("vinum:%d soft ph luma:%d aetable_ev:%d is_sec:%d\n", vinum, luma, table_value, is_sec);
	}else{
		printf_debug("vinum:%d adc:%d aetable_ev:%d\n", vinum, luma, table_value);
	}
	return table_value;
}

unsigned int set_ircut_idle(int vinum)
{
	struct vol_start_value_table_info *info;
	GET_STARTTABLE_INFO(info, vinum);
	// IRCUT
	if(info->gpio_ircut_p >= 0) {
		gpio_direction_output(info->gpio_ircut_p, 0);
	}
	if(info->gpio_ircut_n >= 0) {
		gpio_direction_output(info->gpio_ircut_n, 0);
	}

	return 0;
}
