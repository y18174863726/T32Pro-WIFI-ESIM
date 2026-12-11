#include <syslog.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>

#include "libz_common.h"
#include "libz_config.h"

int main(int argc, char *argv[])
{
	if (argc == 1) {
		printf("usage: start_ae <output file name>");
	}

	char *file_path = argv[1];
	int fd = open(file_path, O_CREAT | O_RDWR | O_TRUNC, 0644);
	if (fd < 0) {
		printf("create %s failed: %s\n", file_path, strerror(errno));
		return -1;
	}
	struct libz_attr_group grp;
	memset(&grp, 0, sizeof(grp));
	struct pwm_config pwmc;
	memset(&pwmc, 0 ,sizeof(struct pwm_config));
	struct gpio_user_config gpioc;
	memset(&gpioc, 0 ,sizeof(struct gpio_user_config));

	struct vol_start_value_table_info info = {
		.head = 0,
		.version = START_TABLE_VERSION,
		.crc = 0,
		.table_offset	= sizeof(struct libz_attr_group),
		.len_day_table	= sizeof(table_day) / sizeof(struct vol_start_value_table),
		.len_night_table = sizeof(table_night) / sizeof(struct vol_start_value_table),
		.len_res1_table = 0,
		.len_res2_table = 0,
		.gpio_led_mode = g_gpio_led_mode,
		.gpio_led = g_gpio_led,
		.gpio_ircut_mode = g_gpio_ircut_mode,
		.gpio_ircut_p = g_gpio_ircut_p,
		.gpio_ircut_n = g_gpio_ircut_n,
		.gpio_ircut_edge = g_gpio_ircut_edge,
		.adc_value = g_adc_value,
		.adc_direction = g_adc_direction,
		.adc_ref = g_adc_reference,
		.gpio_white_led_trigger = g_gpio_white_led_status,
		.gpio_white_led = g_gpio_white_led,
		.recovery_gpio = g_recovery_gpio,
		.recovery_trigger_level = g_recovery_trigger,
	};

	if(g_pwm_chn_enable){
		if(g_pwm_chn_mode <= 0){
			return -1;
		}

		pwmc.version = PWM_CFG_VERSION;
		pwmc.pwm_clk_source_rate = 48000000;
		pwmc.pwm_enable = g_pwm_chn_mode;
		pwmc.period_ns[g_pwm_chn_num] = g_pwm_period_ns;
		pwmc.duty_ns[g_pwm_chn_num] = g_pwm_duty_ns;
		pwmc.gpio[g_pwm_chn_num].enable = g_pwm_chn_enable;
		pwmc.gpio[g_pwm_chn_num].chn_mode = g_pwm_chn_mode;
		pwmc.gpio[g_pwm_chn_num].port = g_pwm_port;
		pwmc.gpio[g_pwm_chn_num].func = g_pwm_func;
		pwmc.gpio[g_pwm_chn_num].pins = g_pwm_pin;
	}
#if 0
	//GPIO_PA 19 output high and pullup
	gpioc.gpio[0].pin_mask = GPIO_PA(19);
	gpioc.gpio[0].output = 1;
	gpioc.gpio[0].pullup = 1;
	gpioc.gpio[0].enable = 1;
	//GPIO_PA 20 output high and pullup
	gpioc.gpio[1].pin_mask = GPIO_PA(20);
	gpioc.gpio[1].output = 1;
	gpioc.gpio[1].pullup = 1;
	gpioc.gpio[1].enable = 1;
#endif

	memcpy(&grp.attr.info, &info,  sizeof(info));
	memcpy(&grp.attr.pwmc, &pwmc,  sizeof(pwmc));
	memcpy(&grp.attr.gpioc, &gpioc, sizeof(gpioc));

	int len;
	len = write(fd, &grp, sizeof(grp));
	len += write(fd, &table_day, sizeof(table_day));
	len += write(fd, &table_night, sizeof(table_night));
	//len += write(fd, &table_day, sizeof(table_day));
	//len += write(fd, &table_night, sizeof(table_night));

	close(fd);
	if (len < 0 || len > 4096) {
		printf("write error:%s\n", strerror(errno));
		return -1;
	}
	if((ACTIVE_LIBZ_SIZE > LBZ_MAX_ATTR)||
	   (ACTIVE_GPIO_SIZE > GPIO_CFG_MAX)||
	   (ACTIVE_PWM_SIZE > PWM_CFG_MAX)||
	   (ACTIVE_TAB_SIZE > TABLE_CFG_MAX)) {
		printf("libz oversize\n");
		return -1;
	}
	int g;
	for(g=0; g<8; g++){
		if(gpioc.gpio[g].enable){
			printf("GPIO request:\n  pinmask(%#x)= output%d ,pullup is %d, pulldown %d \n",
			       gpioc.gpio[g].pin_mask, gpioc.gpio[g].output, gpioc.gpio[g].pullup, gpioc.gpio[g].pulldown);
		}
	}
	printf("generate ae table file [%s] len=%d table_day_len=%d table_night_len=%d\n", file_path, len,
		info.len_day_table, info.len_night_table);

	return 0;
}
