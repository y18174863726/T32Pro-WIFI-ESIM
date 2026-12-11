#ifndef __SOFT_PH_H__
#define __SOFT_PH_H__

#define HW2SW       0xeeeeeeee
#define SW_START    0x1e1e1e1e
#define HW2SW_HIGH  0xdddddddd

#if 0
/**
 * 检查白天夜视模式
 * 返回值: 0 白天模式 1 夜视模式 2 不处理,默认白天模式
 * mode : ircut or white led
 * vol : luma值
 * mode : 0查irmode状态  1查wl_mode状态
 *
 int check_is_day_or_night(int vinum,int vol,int mode)
 */
typedef int (*check_day_night_callback)(int ,int, int);
/**
 * 根据白天夜视模式设置红外灯和红外偏光片
 * unsigned int set_irled_and_ircut(int vinum, int is_night)
 */
typedef unsigned int (*set_irled_ircut_callback)(int, int);

/**
 * 获取ae table 参数
 * vinum 摄像头下标
 * luma: luma 采样数据
 * mode: 0 白天模式、1 夜晚模式
 int get_ae_table_value(int vinum, int luma, int mode)
 */
typedef int (*get_ae_table_value_callback)(int , int, int);
/**
 * 配置白光灯模式
   int set_white_led(int vinum, int is_night)
 **/
typedef int (*set_white_led_callback)(int, int);

typedef struct soft_ph_callback{
	check_day_night_callback check_is_day_or_night;
	set_irled_ircut_callback set_irled_and_ircut;
	get_ae_table_value_callback get_ae_table_value;
	set_white_led_callback set_white_led;
} soft_ph_callback_t;
#endif

int check_is_day_or_night(int vinum,int luma,int is_night);
unsigned int set_irled_and_ircut(int vinum, int is_night);
int set_white_led(int vinum, int is_night);
int get_ae_table_value(int vinum, int luma, int is_night, int soft_ph, int is_sec);
unsigned int set_ircut_idle(int vinum);

#endif
