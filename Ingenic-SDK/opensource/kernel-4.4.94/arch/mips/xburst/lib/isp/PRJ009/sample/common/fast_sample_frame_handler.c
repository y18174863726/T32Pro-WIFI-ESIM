#include <ingenic_vpu.h>

#include "fast_sample_common.h"
#include "fast_imp_frame_thread.h"

/*
 * 帧处理线程的公共零件：通道判定 + 逐通道注册helper + 各变体可复用的 handler。
 *
 * 帧按通道来，所以框架给每个有注册内容的通道各起一个线程，
 * 这里的 register helper 都是"给所有使能通道各注册一份"。
 *
 * 本文件不启动线程。注册哪些 handler 由各 sample 变体在自己的
 * tx_isp_init_fast() 里决定 —— 变体之间需要的 handler 并不相同，例如
 * fast_sample_framesource.c 不带编码器，就不该注册编码送帧 handler。
 *
 * 新增一个通用 handler：在本文件实现，并在 fast_sample_common.h 里声明，
 * 然后由需要它的变体自行注册。
 */

/* debug handler 每 N 帧打一行，用于上板时从串口直接确认分发链路在跑 */
/* 每通道一个线程并发进 handler，3A统计按Sensor分开 */
static uint32_t frame_dbg_3a_cnt[SENSOR_NUM_MAX];
static uint32_t frame_dbg_ttff_cnt[FS_CHN_MAX];

/* 通道是否使能，判据与 fast_sample_framesource_streamon() 保持一致 */
int fast_sample_frame_chn_enabled(int chn)
{
	if (chn < 0 || chn >= FS_CHN_NUM(fast_param.sensor_number))
		return 0;

	return fast_param.fchannel[chn].width > 0 &&
			fast_param.fchannel[chn].height > 0 &&
			fast_param.fchannel[chn].nrvbs > 0;
}

/*
 * 编码送帧 handler：把 VPU_Encoder_SendFrame() 从固件中断路径搬到本线程。
 * 仅带编码器的变体需要注册它。
 *
 * VPU_Encoder_SendFrame() 的签名是 int(int chn)，与 FastFrameHandlerFn 的
 * int(void *) 不兼容，因此这里包一层，通道号经 arg 传入。
 */
int fast_frame_enc_handler(void *arg)
{
	int chn = (int)(long)arg;

	return VPU_Encoder_SendFrame(chn);
}

/*
 * 给每个使能的通道注册编码送帧 handler，每个通道注册到自己的线程上。
 *
 * 帧中断信号与 VPU_Encoder_SendFrame() 都是按通道的，所以逐通道注册：
 * IMP_FrameThread_Start() 之后每个使能通道各有一个线程，只处理本通道的帧。
 *
 * 同时把线程循环上限设成 NUM_MAX_STREAM：编码通道只有这么多个码流 buffer，
 * 而快起阶段内核侧没人取码流，送满就没有空位了，再送下去也存不住。让线程正好
 * 跑满这个数就退出，与 buffer 容量对齐。
 *
 * @retval >=0 实际注册的通道数
 * @retval <0  注册失败，错误码来自 IMP_FrameThread_Register()
 */
int fast_sample_frame_register_enc(void)
{
	int cnt = 0;
	int ret;
	int i;

	for (i = 0; i < FS_CHN_NUM(fast_param.sensor_number); i++) {
		if (!fast_sample_frame_chn_enabled(i))
			continue;

		ret = IMP_FrameThread_Register(i, "enc", fast_frame_enc_handler,
				(void *)(long)i, FAST_FRAME_PRIO_DEFAULT);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameThread_Register chn%d enc failed ret=%d\n",
					__func__, __LINE__, i, ret);
			return ret;
		}

		/*
		 * 上限按码流 buffer 数量给。等帧超时也占一次循环，所以实际
		 * 送出的帧数只会少于 NUM_MAX_STREAM，不会超，方向是安全的。
		 */
		ret = IMP_FrameThread_SetMaxLoop(i, NUM_MAX_STREAM);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameThread_SetMaxLoop chn%d failed ret=%d\n",
					__func__, __LINE__, i, ret);
			return ret;
		}

		cnt++;
	}

	if (cnt == 0) {
		printk(KERN_ERR "[%s %d] no enabled channel to encode\n", __func__, __LINE__);
		return -EINVAL;
	}

	return cnt;
}

/*
 * 给每个使能的通道注册 debug handler。
 *
 * @retval >=0 实际注册的通道数
 * @retval <0  注册失败
 */
int fast_sample_frame_register_dbg(void)
{
	int cnt = 0;
	int ret;
	int i;

	for (i = 0; i < FS_CHN_NUM(fast_param.sensor_number); i++) {
		if (!fast_sample_frame_chn_enabled(i))
			continue;

		ret = IMP_FrameThread_Register(i, "dbg", fast_frame_dbg_handler,
				(void *)(long)i, FAST_FRAME_PRIO_LOW);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameThread_Register chn%d dbg failed ret=%d\n",
					__func__, __LINE__, i, ret);
			return ret;
		}

		cnt++;
	}

	if (cnt == 0) {
		printk(KERN_ERR "[%s %d] no enabled channel found\n", __func__, __LINE__);
		return -EINVAL;
	}

	return cnt;
}

static int fast_frame_dbg_3a_log(int chn)
{
	int ret;
	int vinum;
	IMPISPAeOnlyReadAttr ae_attr;
	IMPISPAEExprInfo expr_info;
	IMPISPAWBGlobalStatisInfo awb_attr;

	if (chn % FS_CHN_PER_SENSOR != 0) {
		return 0;
	}

	vinum = chn / FS_CHN_PER_SENSOR;
	frame_dbg_3a_cnt[vinum]++;

	if (fast_param.isp[vinum].debug_3a_print_count == 0)
		return 0;

	if (fast_param.isp[vinum].debug_3a_print_interval == 0)
		return 0;

	if ((frame_dbg_3a_cnt[vinum] % fast_param.isp[vinum].debug_3a_print_interval) != 1 &&
	    fast_param.isp[vinum].debug_3a_print_interval != 1)
		return 0;

	if ((frame_dbg_3a_cnt[vinum] - 1) /
	    fast_param.isp[vinum].debug_3a_print_interval >=
	    fast_param.isp[vinum].debug_3a_print_count)
		return 0;

	ret = IMP_ISP_Tuning_GetAeOnlyReadAttr((IMPVI_NUM)vinum, &ae_attr);
	if (ret < 0)
		return ret;

	ret = IMP_ISP_Tuning_GetAeExprInfo((IMPVI_NUM)vinum, &expr_info);
	if (ret < 0)
		return ret;

	ret = IMP_ISP_Tuning_GetAwbGlobalStatistics((IMPVI_NUM)vinum, &awb_attr);
	if (ret < 0)
		return ret;

	printk(KERN_INFO "ISP vinum:%d intt:%u again:%u dgain:%u EV:%llu "
	       "EVLog2:%u total_gain_db:%u luma:%u AWB rgain:%u bgain:%u\n",
	       vinum, expr_info.AeIntegrationTime, expr_info.AeAGain,
	       expr_info.AeIspDGain, (unsigned long long)ae_attr.ExposureValue,
	       ae_attr.EVLog2, ae_attr.TotalGainDb, ae_attr.luma,
	       awb_attr.statis_weight_gain.rgain,
	       awb_attr.statis_weight_gain.bgain);

	return 0;
}

/*
 * 最小 debug handler：计数并每 N 帧打一行，用于验证 listen -> 分发链路。
 *
 * 每通道一个线程会并发进到这里，所以计数器按通道分开，不共用一个变量。
 * 通道号经 arg 传入。
 */
int fast_frame_dbg_handler(void *arg)
{
	int chn = (int)(long)arg;
	int ret = 0;
	int vinum;
	uint32_t cnt;

	if (chn < 0 || chn >= FS_CHN_MAX)
		return -EINVAL;

	vinum = chn / FS_CHN_PER_SENSOR;
	cnt = ++frame_dbg_ttff_cnt[chn];
	if (fast_param.fchannel[chn].debug != 0 &&
	    cnt <= fast_param.fchannel[chn].debug) {
		printk(KERN_INFO "TTFF %s:%d Sensor:%d Chn:%d  Frame %d Done %d\n",
		       __func__, __LINE__, vinum, chn, cnt - 1,
		       (unsigned int)(*(volatile uint32_t *)0xb0002078 * 1024 / 24000));
	}

	ret = fast_frame_dbg_3a_log(chn);
	if (ret < 0)
		return ret;

	return ret;
}
