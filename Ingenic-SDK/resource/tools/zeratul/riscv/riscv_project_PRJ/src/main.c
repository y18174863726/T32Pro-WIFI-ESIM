#include <riscv.h>
#include "log.h"
#include <stdbool.h>
#include <stdio.h>

#include "riscv_ccu.h"
#include "riscv_common.h"
#include "riscv_gpio.h"
/* #include "riscv_soft_i2c.h" */
#include "riscv_hw_i2c.h"
/* #include <riscv_cpm.h> */
#include "riscv_sensor.h"
#include "riscv_tisp.h"
#include "riscv_uart.h"
#include "riscv_intp.h"
#include <rthw.h>
#include "config.h"
#include "riscv_timer.h"
#include "isp_csi.h"
#include "inno_mipi.h"
#include <tx-isp-common.h>
#include <tx-isp-core.h>
#include <system_sensor_drv.h>
#include <tag.h>
#include <adc.h>
#include <soft_ph.h>
#include <riscv_pwm.h>
#include <riscv_clk.h>
#if CONFIG_RISCV_SDIO
#include "riscv_sdio.h"
#endif
#include "lib_tisp.h"
#include "lib_tisp_api.h"
#if GET_TIME_FROM_WIFI
#include "riscv_get_utc.h"
#endif
#include <stddef.h>
#if defined(RPMSG_ENABLE) && (RPMSG_ENABLE == 1)
#include "rpmsg_zrt.h"
#endif

#include "sensor_common.h"

#include "standby.h"
#include "debug.h"

#define RISCV_RESET_SENSOR 0
#define WAIT_SENSOR_SETTING_TIMEOUT 1000 /* 1s */
#define ISP_STOP_TIMEOUT_MS 1200

uint8_t g_stopFlag = false;
unsigned int g_switchSetting = SWITCH_ENABLE;
int g_sensorNum = SENSOR_NUM;
int g_singleSensorMode = SINGLE_SENSOR_MODE;

/*  #define ISP_DEBUG  */
/* 主 CPU 与 RISC-V 的参数区。 */
volatile struct _mips_para *mips_para_t[4] = {
	(volatile struct _mips_para *)MIPS_PARA_ADDR,
	(volatile struct _mips_para *)(MIPS_PARA_ADDR + MIPS_PARA_SIZE),
	(volatile struct _mips_para *)(MIPS_PARA_ADDR + 2 * MIPS_PARA_SIZE),
	(volatile struct _mips_para
		 *)(MIPS_PARA_ADDR +
		    3 * MIPS_PARA_SIZE)}; // 62.75 * 1024 *1024    MIPS_PARAM_SIZE=172Bytes
volatile struct _riscv_param *riscv_param_t[4] = {
	(volatile struct _riscv_param *)RISCV_PARA_ADDR,
	(volatile struct _riscv_param *)(RISCV_PARA_ADDR + sizeof(struct _riscv_param)),
	(volatile struct _riscv_param *)(RISCV_PARA_ADDR + 2 * sizeof(struct _riscv_param)),
	(volatile struct _riscv_param *)(RISCV_PARA_ADDR + 3 * sizeof(struct _riscv_param))};
volatile struct _riscv_fast_control_para *g_riscvFastControlPara =
	(volatile struct _riscv_fast_control_para *)RISCV_FAST_CONTROL_PARA_ADDR;
uint32_t g_logReadAddr = (0x03FF0000); // 0x03EC0000 + 0x40000(256K); SIZE=512K;   end at 0x3840000

void config_mailbox()
{
	riscv_ccu_from_host_clear(~0U);

	/* 两条门铃线共用一个 handler。 */
	rt_hw_interrupt_install(RISCV_IRQ_MSIP, ccu_mailbox_isr, RT_NULL, "mailbox");
	rt_hw_interrupt_install(RISCV_IRQ_MFIP_0, ccu_mailbox_isr, RT_NULL, "mailbox");
}

void mips_para_set_head(void)
{
	uint8_t vinum;

	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		mips_para_t[vinum]->head = 0x55aaaa55;
		mips_para_t[vinum]->num = 0;
	}
	riscv_ccu_to_host_set(RISCV_TO_HOST_PARA_MSG);
	/* mips_para_t[0]->is_night = riscv_param_t[0]->tuning_mode; */
	/* mips_para_t->sensor_type = get_sensor_type(); */
	char riscv_version[8];
	strcpy(riscv_version, RISCV_VERSION);
}


unsigned int g_awbCount[4] = {0};

/* RT-Thread 版本 banner，需在 log_write_reset() 后调用。 */
void rt_show_version(void);

int main(void)
{
	int ret = 0;

	ret = load_tag((char *)riscv_param_t[0]->tag_addr);
	if (!riscv_param_t[0]->isp_addr ||
	    !log_write_reset(riscv_param_t[0]->isp_addr))
		log_write_reset(g_rmemStart + g_rmemSize - (32 * 1024));
	printf_info("====>riscv_bss_done\n");
#if SOC_PRJ009
	tx_isp_cpm_reset();
#endif

	uint8_t vinum = 0;
	int32_t default_boot = 0;
	int32_t timeout = 0;
	int32_t vi_interface0 = TISP_SENSOR_VI_MIPI_CSI0;
	int32_t vi_interface1 = TISP_SENSOR_VI_MIPI_CSI1;
	int32_t vi_interface2 = TISP_SENSOR_VI_MIPI_CSI0;
	int32_t vi_interface3 = TISP_SENSOR_VI_MIPI_CSI1;
	/* int32_t isp_fps = 0; */

	tisp_init_par_t stTispInitPar[4] = {0};
	struct tx_isp_video_in *video_in[4] = {0};

	_Static_assert(sizeof(struct _mips_para) <= MIPS_PARA_SIZE,
		       "mips_para exceeds one MIPS_PARA_SIZE Max Size (0x4000)");

#if UART_DEBUG_EN
	config_uart();
#endif
	tprintf("====>riscv_start1\n");
	config_mailbox();
	riscv_intp_enable();
	// switch_to_usermode();
	/* clkutils_delay_ms(10); */
	rt_show_version();

	if (ret < 0) {
		printf("load tag error\n");
		goto fail;
	}
	if (GET_TAG_BLOCK_NUMS > 0 && g_sensorNum > GET_TAG_BLOCK_NUMS) {
		g_sensorNum = GET_TAG_BLOCK_NUMS;
	}

	/* printf("[rt] log ring 0x%08x\n", g_logReadAddr); */
	/* tprintf_ms("RISC-v compiler time: %s %s\n", __DATE__, __TIME__); */
	/*  tx_isp_cpm_reset();  */

	mips_para_set_head();
	dump_clk_tree();
	check_clk("isp", ISP_CLK_MHZ);
	check_clk("ispa", ISP_CLK_MHZ);

	riscv_clk_init();
	g_riscvFastControlPara->head = RISCV_FAST_CONTROL_PARA_HEAD;
	g_riscvFastControlPara->version = RISCV_FAST_CONTROL_PARA_VERSION;

	ret = riscv_tag_init();
	if (ret < 0) {
		printf("tag init error\n");
		goto fail;
	}

	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		set_tag_normal_pwm_output(vinum);
	}

#if !SOFT_PH_ENABLE
	int adc = 0, is_night = 0, vin = 0, wl_mode = 0;
	/*  printf("[rv] before adc init\n");  */
	adc = adc_sample(5);
	/* adc = 1800; */
	printf_info("[adc] adc=%d\n", adc);
	is_night = check_is_day_or_night(vin, adc, 0); // get now is day or night
	/* is_night = 1; */
	wl_mode = check_is_day_or_night(
		vin, adc, 1); // Judge whether to turn on the white light according to the ADC value
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		riscv_param_t[vinum]->ev =
			get_ae_table_value(vinum, adc, is_night, 0, 1); // get now ev value
		/* riscv_param_t[vinum]->ev = 27000; */
		set_irled_and_ircut(vinum, is_night); // set ircut or irled
		if (wl_mode != -1) {
			set_white_led(vinum, wl_mode); // set while led
		}
		mips_para_t[vinum]->is_night = is_night;
		/* riscv_param_t[vin]->tuning_mode = is_night; */
	}
#endif
#ifdef CONFIG_FPGA_ISP_V10
	inno_mipi_start();
	ret = inno_mipi_init();
	if (ret < 0) {
		printf("riscv innophy init error\n");
		goto fail;
	}
#endif /* CONFIG_FPGA_ISP_V10 */
	video_in[0] = init_sensor0(default_boot, vi_interface0, &g_sensorCommonF[0]);
	if (video_in[0] == NULL) {
		printf("init sensor0 error\n");
	}
	g_ispcore->vin[0] = video_in[0];
	if (g_sensorNum > 1) {
		video_in[1] = init_sensor1(default_boot, vi_interface1, &g_sensorCommonF[1]);
		if (video_in[1] == NULL) {
			printf("init sensor1 error\n");
		}
		g_ispcore->vin[1] = video_in[1];
	}
	if (g_sensorNum > 2) {
		video_in[2] = init_sensor2(default_boot, vi_interface2, &g_sensorCommonF[2]);
		if (video_in[2] == NULL) {
			printf("init sensor2 error\n");
		}
		g_ispcore->vin[2] = video_in[2];
	}
	if (g_sensorNum > 3) {
		video_in[3] = init_sensor3(default_boot, vi_interface3, &g_sensorCommonF[3]);
		if (video_in[3] == NULL) {
			printf("init sensor3 error\n");
		}
		g_ispcore->vin[3] = video_in[3];
	}

	mips_para_t[0]->sensor_type = 0x33360123;
#if SOFT_PH_ENABLE
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		riscv_param_t[vinum]->ev = g_softPhStartEv[vinum];
	}
#endif
	// 调试用
	// riscv_param_t[0]->ev = 500;
	// riscv_param_t[1]->ev = 500;
	tprintf("====>sensor init array start\n");
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		ret = riscv_sensor_init(vinum);
		if (ret < 0) {
			printf("riscv sensor init error\n");
			goto fail;
		}
	}

	/* 是否在spl期间下序列 */
	if (riscv_param_t[0]->spl_sensor_setting == 0) {
		for (vinum = 0; vinum < g_sensorNum; vinum++) {
			ret = sensor_array_init(vinum);
			if (ret != 0) {
				printf("sensor_array_init error\n");
				goto fail;
			}
		}
	}
	// mipi_csi_init(g_sensorNum);
	// sensor0_stream_on();
	tprintf("====>sensor init array done\n");

	// mipi_reg_print();
	/* stop_riscv_early(); */
#if 1
	printf_info("======>sensor_setting_init_start\n");
	sensor_setting_init();
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		ret = sensor_init(vinum);
		if (ret < 0) {
			printf("sensor init error\n");
			goto fail;
		}
	}
	printf_info("======>sensor_setting_init_done\n");
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		riscv_sensor_iq_init(vinum, &stTispInitPar[vinum]);
	}
#endif
	/* test_mipi(); */
	// stop_riscv_early();

	/* 多摄 switch 脚（s0/s2 同脚、s1/s3 同脚 */
	int switch_gpio;

	switch (SENSOR_NUM) {
	case 4: /* CSI1 */
		switch_gpio = GPIO_PC(04);
		g_riscvFastControlPara->sensor_info[1].switch_gpio = (int16_t)switch_gpio;
		g_riscvFastControlPara->sensor_info[3].switch_gpio = (int16_t)switch_gpio;

		/* switch_gpio = GPIO_PA(26); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_1); */
		/* switch_gpio = GPIO_PB(07); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_1); */
		/* switch_gpio = GPIO_PB(30); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_3); */
		riscv_gpio_set_func(switch_gpio, GPIO_FUNC_3);
		/* fall through */
	case 3: /* CSI0 */
		switch_gpio = GPIO_PC(02);
		g_riscvFastControlPara->sensor_info[0].switch_gpio = (int16_t)switch_gpio;
		g_riscvFastControlPara->sensor_info[2].switch_gpio = (int16_t)switch_gpio;

		/* switch_gpio = GPIO_PA(25); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_1); */
		/* switch_gpio = GPIO_PB(06); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_1); */
		/* switch_gpio = GPIO_PB(19); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_1); */
		/* switch_gpio = GPIO_PB(28); riscv_gpio_set_func(switch_gpio, GPIO_FUNC_3); */
		riscv_gpio_set_func(switch_gpio, GPIO_FUNC_3);
		break;
	default:
		break;
	}

#if 1
	printf_info("======>isp_init_start\n");
	ret = isp_init(video_in, stTispInitPar);
	if (ret != 0) {
		printf("isp_init_error\n");
		goto fail;
	}
	printf_info("======>isp_init_done\n");
#if SOFT_PH_ENABLE
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		lib_tapi_set_soft_riscv(vinum, 1, g_softSecEv[vinum]);
	}
	lib_tapi_set_soft_checkday_sensor(0);	/* 使用主摄 luma 判断昼夜。 */
	lib_tapi_set_soft_luma_max(0xffffffff); /* 关闭二次测光。 */
/* lib_tisp_api_set_wider_luma_en(0, 1); */
#endif
	mipi_csi_init(g_sensorNum); /* FPGA 版本。 */
	printf_info("====>mipi csi init done\n");
	/* lib_tisp_api_set_discard_frame(1); */
	isp_stream_on();
	printf_info("====>sensor stream_on start\n");

	/* uboot 下序列：等它全部下完 */
	timeout = 0;
	if (riscv_param_t[0]->spl_sensor_setting == 1) {
		for (vinum = 0; vinum < g_sensorNum; vinum++) {
			while (riscv_param_t[vinum]->sensor_setting_done == 0) {
				riscv_mdelay(1);
				if (++timeout >= WAIT_SENSOR_SETTING_TIMEOUT) { /* 全部摄共用 1s 截止 */
					printf_warn("wait sensor[%d] array setting timeout !\n", vinum);
					goto fail;
				}
			}
			printf_info("wait sensor[%d] array setting %dms\n", vinum, timeout);
		}
	}

	/* hvflip。 */
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		struct tx_isp_hvflip_par par = {0};
		uint32_t hvflip = g_hvflipMode[vinum];

		par.hvflip = hvflip;
		if (hvflip != TX_ISP_SENSOR_HVFLIP_NOMAL) {
			if (actual_sensor_set_hvflip(vinum, &par) != 0) {
				printf_debug("====>hvflip %d unsupported on vinum %d, keep nomal\n",
					     par.hvflip, vinum);
				hvflip = TX_ISP_SENSOR_HVFLIP_NOMAL;
			} else {
				printf_debug("====>hvflip %d applied on vinum %d\n", par.hvflip,
					     vinum);
			}
		}

		mips_para_t[vinum]->hvflip_mode = hvflip;
		mips_para_t[vinum]->mbus_code = video_in[vinum]->mbus.code;
	}
	/* hvflip end。 */

	/* 开流 */
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		tiziano_ae_s_ev_sensor_start(vinum, riscv_param_t[vinum]->ev);
		g_sensorCommonF[vinum].sensor_stream_on();
	}
	printf_info("====>sensor stream on done\n");

	printf_debug("isp bypass : 0x%x\n", READ_ADDR(0x13300040));
#endif

	uint64_t stopWait = get_mtime();

	do {
#ifdef ISP_DEBUG
		lib_tisp_vic_debug_info();
		/*  mipi_reg_print();  */
		lib_tisp_debug_info();
		riscv_mdelay(3000);
#else
		/*  stop_riscv();  */
		/* static unsigned int awb_start = 0, awb_end = 0; */
		/* printf("lib_tisp_event_process enter\n"); */
		for (vinum = 0; vinum < g_sensorNum; vinum++) {
			ret = lib_tisp_api_get_awb_interrupt_stable(vinum);
			if (ret == 1) {
				printf_trace("awb start\n");
				lib_tisp_api_awb_process(vinum);
				printf_trace("awb stop\n");
				lib_tisp_api_set_awb_interrupt_stable(vinum, 0);
				g_awbCount[vinum]++;
				// printf("ret is %d, awb_cnt is %d\n", ret, g_awbCount[vinum]);
			}
		}
		/*  printf("ret is %d, awb_cnt is %d\n", ret, g_awbCount[vinum]);  */

		/* 自己做二次测光，仅供参考 */
#if USER_SECOND_AE_ENABLE
		isp_second_ae_process_custom();
#endif

		ret = lib_tapi_get_isp_frame_mode_state();
		/* riscv_mdelay(1); */

		if (ret != 1 &&
		    (get_mtime() - stopWait) > (uint64_t)g_riscvClk * ISP_STOP_TIMEOUT_MS / 1000) {
			printf_warn("isp stop timeout, force stream off\n");
			lib_tisp_stream_off();
			break;
		}
	} while (!((ret == 1) ISP_STOP_EXTRA_COND));

/* 根据需求，自行开关 */
#if 0
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		printf_info("[sensor] vinum%d stream_off\n", vinum);
		g_sensorCommonF[vinum].sensor_stream_off();
	}
#endif 

	isp_stop_handover();
	/* mips_para_t[0]->ev = 2100; */
	/* mips_para_t[1]->ev = 1382; */

	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		if (!g_sensorInfo[vinum].is_support_to_large)
			break;
	}

	if (g_switchSetting == 1 && vinum == g_sensorNum) {
		printf_info("====>start small_to_large \n");
		for (vinum = 0; vinum < g_sensorNum; vinum++) {
			sensor_reset(g_sensorInfo[vinum].tag.stime);
			g_sensorCommonF[vinum].set_deboot_common(g_sensorInfo[vinum].to_large_deboot); /* 大图默认曝光。 */
			g_sensorCommonF[vinum].small_to_large_common();
			tiziano_ae_s_ev_sensor_start(vinum, mips_para_t[vinum]->ev);
		}

		/* 有的sensor可能需要 下完AE延时开流，自行与 sensor 厂家确认 */
		// printf_debug("stream_on_delay_ms=%d\n", g_sensorInfo[0].stream_on_delay_ms);
		// if (g_sensorInfo[0].stream_on_delay_ms > 0 && g_sensorInfo[0].stream_on_delay_ms < 10)
		// 	riscv_mdelay(g_sensorInfo[0].stream_on_delay_ms + 1);
		for (vinum = 0; vinum < g_sensorNum; vinum++) {
			g_sensorCommonF[vinum].sensor_stream_on();
		}
		printf_info("====>done small_to_large \n");
	}
#if 0
	uint32_t frameTime = 1000/(g_ispcore->vin[0]->fps.value >> 16);
	tprintf_ms("delay %ldms\n", frameTime);
	riscv_mdelay(frameTime); /* 等待 MIPI 停止输出。 */
#endif

#if GET_TIME_FROM_WIFI
	get_time_from_wifi();
#endif

	/*  tx_isp_cpm_reset();  */
	g_riscvFastControlPara->is_standby = RISCV_STANDBY_ENABLE;
	riscv_cache_refresh();

#if RISCV_STANDBY_ENABLE
	riscv_standby();
#else
	stop_riscv();
#endif

#endif
		return ret;

fail:
	err_stop();
	return -1;
}
