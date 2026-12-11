#include "fast_sample_common.h"
const char *const tx_isp_fast_sample_tag = "joint_kernel_enc";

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

static int frame_done_thread(void)
{
	int ret;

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

	ret = IMP_FrameThread_Start();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameThread_Start failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	return 0;
}

int tx_isp_init_fast(void)
{
	IMPFSJointAttr user_joint;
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

	/* 启动拼接功能 */
	/* 相关变量定义也需要迁移 */
	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 0;
	user_joint.position[1][0] = 3;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_GetJointResultPar failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 1;
	user_joint.position[1][0] = 4;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_CreateJoint failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
	/* 结束 */

	ret = fast_sample_framesource_streamon();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_framesource_streamon failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = frame_done_thread();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] frame_done_thread failed ret=%d\n", __func__, __LINE__, ret);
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
