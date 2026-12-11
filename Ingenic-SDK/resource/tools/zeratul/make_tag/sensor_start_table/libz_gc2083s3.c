#include "libz_common.h"
/*define irled and ircut*/
int g_gpio_led_mode = LED_MODE_HIGH_ON;
int g_gpio_led = -1;
int g_gpio_ircut_mode = IRCUT_MODE_IGNORE;
int g_gpio_ircut_p = -1;
int g_gpio_ircut_n = -1;
int g_gpio_ircut_edge = 0;
/*define adc*/
int g_adc_value = 10;
int g_adc_direction = ADC_DIRECTION_0;
int g_adc_reference = -1;
/*define white led */
int g_gpio_white_led = -1;
int g_gpio_white_led_status = -1;
/*define pwm*/
int g_pwm_port = PORT_PB;//PORT_PA,PORT_PB,PORT_PC
int g_pwm_pin = 30;//0~31
int g_pwm_func = GPIO_FUNC_2;//GPIO_FUNC_0 ~ GPIO_FUNC_2
int g_pwm_chn_num = 0;//0~3
int g_pwm_chn_mode = NM_PWM_CONTROL;//IR_PWM_CONTROL,WL_PWM_CONTROL,NM_PWM_CONTROL
int g_pwm_period_ns = 10000;
int g_pwm_duty_ns = 5000;
int g_pwm_chn_enable = 0;
/*define key enter recovery*/
int g_recovery_gpio = -1;
int g_recovery_trigger = -1;

/*ae table*/
struct vol_start_value_table table_day[] = {
	{0,  12755},
	{50,  1951},
	{100,  1650},
	{150,  1402},
	{200,  1361},
	{250,  1284},
	{300,  1208},
	{350,  1165},
	{400,  1108},
	{450,  1087},
	{500,  1025},
	{550,  963},
	{600,  900},
	{650,  878},
	{700,  831},
	{750,  765},
	{800,  713},
	{850,  676},
	{900,  629},
	{950,  588},
	{1000,  512},
	{1050,  459},
	{1100,  408},
	{1150,  369},
	{1200,  310},
	{1250,  265},
	{1300,  210},
	{1350,  198},
	{1400,  163},
	{1500,  148},
	{1550,  125},
	{1600,  112},
	{1650,  92},
	{1700,  57},
	{1800,  38},
	{1900,  38},
	{2000,  38},
	{HW2SW,SW_START},
	{0,  10000},
	{10,  5000},
	{20,  2000},
	{30,  1000},
	{40,  500},
	{50,  300},
	{100,  150},
	{150,  100},
	{200,  60},
	{300,  30},
};

struct vol_start_value_table table_night[] = {
	{0,  12755},
	{100,  1650},
	{200,  1361},
	{250,  1284},
	{300,  1208},
	{400,  1108},
	{450,  1087},
	{500,  1025},
	{550,  963},
	{600,  900},
	{650,  878},
	{700,  831},
	{750,  765},
	{800,  713},
	{850,  676},
	{900,  629},
	{950,  588},
	{HW2SW,SW_START},
};
