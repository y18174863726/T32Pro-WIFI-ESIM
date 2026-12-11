#include "fast_sample_common.h"
#include "fast_sample_common_riscv.h"
const char *const tx_isp_fast_sample_tag = "tx-isp-fast";

static int fast_sample_config_isp_insmod_param(void)
{
	extern int isp_cache_line;
	extern int kernel_encode;
	extern unsigned int direct_mode;
	extern unsigned int ivdc_mem_line;
	extern unsigned int ivdc_mem_stride;

	/**
	 * 多摄情况下的IPC缓存行数
	 * 双摄非错位模式建议使用两个Sensor最大高度
	 * 三/四摄建议使用Sensor0高度+Sensor1高度
	 **/
	isp_cache_line = 0;
	/**
	 * 是否开启内核编码
	 * 0：关闭
	 * 1：打开
	 **/
	kernel_encode = 1;

	/**
	 * 设置直通模式
	 * 0：非直通
	 * 1：主摄直通
	 * 2：主次摄直通
	 * 3：主摄、次摄、第三路直通
	 * 4：四个摄像头均直通
	 **/
	direct_mode = 0;
	/**
	 * 直通DDR占用行数
	 **/
	ivdc_mem_line = 0;
	/**
	 * 多摄直通ddr占用跨度
	 * 单摄设置无效
	 **/
	ivdc_mem_stride = 0;

	return 0;
}

/* #define FAST_SET_FPS */
/* #define FAST_SET_ANTIFLICK */
/* #define FAST_SET_FLIP */
/* #define ISP_DISCARD_ENABLE */
static int fast_sample_isp_api(int sensor_num)
{
	int ret = 0;
#ifdef FAST_SET_FPS
	{
		IMPISPSensorFps fps;
		int i;

		fps.num = 15;
		fps.den = 1;

		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetSensorFPS((IMPVI_NUM)i, &fps);
			if (ret < 0) {
				printk(KERN_ERR "IMP_ISP_Tuning_SetSensorFPS failed ret=%d, vinum=%d\n", ret, i);
				return ret;
			}
		}
	}
#endif
#ifdef FAST_SET_ANTIFLICK
	{
		IMPISPAntiflickerAttr flicker;
		int i;

		flicker.mode = IMPISP_ANTIFLICKER_AUTO_MODE;
		flicker.freq = IMPISP_ANTIFLICKER_FREQ_50HZ;
		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetAntiFlickerAttr((IMPVI_NUM)i, &flicker);
			if (ret < 0) {
				printk(KERN_ERR "IMP_ISP_Tuning_SetSensorFPS failed ret=%d, vinum=%d\n", ret, i);
				return ret;
			}
		}
	}
#endif
#ifdef FAST_SET_FLIP
	{
		IMPISPHVFLIPAttr flip;
		int i;

		memset(&flip, 0x00, sizeof(IMPISPHVFLIPAttr));
		flip.isp_mode[0] = IMPISP_FLIP_HV_MODE;
		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetHVFLIP((IMPVI_NUM)i, &flip);
			if (ret < 0) {
				printk(KERN_ERR "IMP_ISP_Tuning_SetHVFLIP failed ret=%d, vinum=%d\n", ret, i);
				return ret;
			}
		}
	}
#endif
#ifdef ISP_DISCARD_ENABLE
	{
		IMPISPFrameDropAttr tfd;
		int i, j;

		for (i = 0; i < sensor_num; i++) {
			memset(&tfd, 0x00, sizeof(IMPISPFrameDropAttr));
			for (j = 0; j < 3; j++) {
				int chn = i * 3 + j;
				if( fast_param.fchannel[chn].width &&
				    fast_param.fchannel[chn].height &&
				    fast_param.fchannel[chn].nrvbs){
					tfd.fdrop[j].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
					tfd.fdrop[j].lsize = 14;
					tfd.fdrop[j].fmark = 0xfffffffe;
				}
			}
			ret = IMP_ISP_SetFrameDropOnce((IMPVI_NUM)i, &tfd);
			if (ret < 0) {
				printk(KERN_ERR "IMP_ISP_SetFrameDropOnce failed ret=%d, vinum=%d\n", ret, i);
				return ret;
			}
		}
	}
#endif

	return ret;
}

static int frame_done_thread(void)
{
	int ret;
	extern int kernel_encode;

#ifdef CONFIG_JZ_VPU_KERN_ENCODE
	ret = fast_sample_frame_register_enc();
	if (ret < 0) {
		return ret;
	}
#endif

	ret = fast_sample_frame_register_dbg();
	if (ret < 0) {
		return ret;
	}
        if (!kernel_encode)
               return 0;
	ret = IMP_FrameThread_Start();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameThread_Start failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	return 0;
}

int tx_isp_init_fast(void)
{
	int ret = 0;
	int i = 0;

	ret = fast_sample_config_isp_insmod_param();
 	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_config_isp_insmod_param failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = tx_isp_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] tx_isp_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = tx_isp_riscv_hf_apply_tiziano_result();
	if(ret < 0) {
		printk(KERN_ERR "[%s %d] tx_isp_riscv_hf_apply_tiziano_result failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/**
	 * I2D功能请参考sample/fast_sample_i2d_kernel_enc.c
	 * 将【启动I2D功能】部分代码迁移进来即可
	 **/

	/**
	 * LDC功能请参考sample/fast_sample_ldc_kernel_enc.c
	 * 将【启动LDC功能】部分代码迁移进来即可
	 **/

	ret = fast_sample_isp_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_isp_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_framesource_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_framesource_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/**
	 * 拼接功能请参考sample/fast_sample_joint_kernel_enc.c
	 * 将【启动拼接功能】部分代码迁移进来即可
	 **/

	ret = fast_sample_framesource_streamon();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_framesource_streamon failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/**
	 * 3A Debug 功能请参考sample/fast_sample_3a_debug_kernel_enc.c
	 * 将【启动3A Debug功能】部分代码迁移进来即可
	 **/

	/* 启动 TTFF Debug功能 */
	for (i = 0; i < fast_param.sensor_number; i++) {
		/* 每个 Sensor 只打印主通道前 N 帧；其它通道保持 0 */
		fast_param.fchannel[i * FS_CHN_PER_SENSOR].debug = 10;
	}
	/* 结束 */

	/**
	 * OSD功能请参考sample/fast_sample_osd_kernel_enc.c
	 * 将【启动OSD功能】部分代码迁移进来即可
	 **/

#if TX_ISP_ZERATUL_DEBUG
	{
		int n;

		for (n = 0; n < fast_param.sensor_number; n++) {
			if (IMP_ISP_SetZeratulDebugAttr((IMPVI_NUM)n, TX_ISP_ZERATUL_DEBUG,
						TX_ISP_ZERATUL_DEBUG_FRAME_COUNT) < 0)
				printk(KERN_ERR "[%s %d] IMP_ISP_SetZeratulDebugAttr failed, sensor=%d\n",
						__func__, __LINE__, n);
		}
	}
#endif

	ret = frame_done_thread();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] frame_done_thread failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_isp_api(fast_param.sensor_number);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_isp_api failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_isp_streamon();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_isp_streamon failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	for (i = 0; i < ENC_CHN_MAX; i++) {
		fast_param.kenc[i].type = PT_H265;
		fast_param.kenc[i].Iqp = 40;
		fast_param.kenc[i].Pqp = 35;
	}
	ret = fast_sample_enc_kernel_streamon();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_enc_kernel_streamon failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_proc_create();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_proc_create failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	return ret;
}
