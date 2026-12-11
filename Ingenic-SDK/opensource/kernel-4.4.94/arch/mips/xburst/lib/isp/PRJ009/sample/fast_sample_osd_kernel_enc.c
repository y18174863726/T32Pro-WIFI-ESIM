#include "fast_sample_common.h"
const char *const tx_isp_fast_sample_tag = "osd_kernel_enc";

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

/*
 * 启动 ISP OSD：先建资源，再逐个下发图元。
 * 每个花括号块里的结构体：enable = 0 关闭对应图元，其余字段是位置、尺寸和颜色。
 * 各个图元互相独立，需要哪个留哪个。
 * 不需要 ISP OSD 就整个函数不调（或删掉），不影响 IPU OSD。
 */
static int fast_sample_isposd_start(void)
{
	int ret;

	/* 建资源，此时还没有任何图元。画不画图元都得先做这一步 */
	ret = fast_sample_isposd_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_isposd_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/* 时间戳：位置是绝对坐标，尺寸要装得下 "YYYY-MM-DD HH:MM:SS" */
	{
		ISP_OSD_TimeConfig isposd_time = {
			.enable = 1,
			.left = 10 + OSD_REGION_WIDTH,
			.top = 10,
			.width = OSD_REGION_WIDTH * OSD_LETTER_NUM,
			.height = OSD_REGION_HEIGHT,
			.stride = OSD_REGION_WIDTH * OSD_LETTER_NUM * 4,
			.group = 0,
		};

		ret = fast_sample_isposd_draw_timestamp(&isposd_time);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_isposd_draw_timestamp failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	/* 线条：坐标为画面内绝对像素，颜色是 YUV */
	{
		ISP_OSD_LineConfig isposd_line = {
			.enable = 1,
			.startx = 200,
			.starty = 200,
			.endx = 800,
			.endy = 200,
			.width = 5,
			.alpha = 4,
			.y = 255,
			.u = 0,
			.v = 0,
		};

		ret = fast_sample_isposd_draw_line(&isposd_line);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_isposd_draw_line failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	/* 色块：颜色是 RGB，底层会转成 YUV */
	{
		ISP_OSD_CoverConfig isposd_cover = {
			.enable = 1,
			.left = 600,
			.top = 600,
			.width = 300,
			.height = 300,
			.r = 0,
			.g = 255,
			.b = 0,
		};

		ret = fast_sample_isposd_draw_cover(&isposd_cover);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_isposd_draw_cover failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	/* 图片：anchor >= 0 时贴到对应的角并留 margin，否则用 left/top */
	{
		ISP_OSD_PicConfig isposd_pic = {
			.enable = 1,
			.index = 0,
			.anchor = OSD_ANCHOR_BOTTOM_RIGHT,
			.margin = 20,
			.left = 0,
			.top = 0,
			.width = 100,
			.height = 100,
			.stride = 100 * 4,
			.group = 0,
			.data = logodata_100x100_bgra,
		};

		ret = fast_sample_isposd_draw_pic(&isposd_pic);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_isposd_draw_pic failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	return 0;
}

/*
 * 启动 IPU OSD：先建资源，再逐个登记图层。
 * 每个花括号块里的结构体：enable = 0 关闭对应图层。
 * 两个图层互相独立，需要哪个留哪个。
 * 不需要 IPU OSD 就整个函数不调（或删掉），不影响 ISP OSD。
 */
static int fast_sample_ipuosd_start(void)
{
	int ret;

	/* 建资源，此时还没有任何图层。登记不登记图层都得先做这一步 */
	ret = fast_sample_ipuosd_init();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_ipuosd_init failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/* 时间戳：data 不用填，sample 内部按时间值变化重渲染，帧路径直接换 */
	{
		IPU_OSD_TimeConfig ipuosd_time = {
			.enable = 1,
			.anchor = OSD_ANCHOR_TOP_RIGHT,
			.margin = IPU_OSD_MARGIN,
			.width = OSD_REGION_WIDTH * OSD_LETTER_NUM,
			.height = OSD_REGION_HEIGHT,
			.fmt = PIX_FMT_BGRA,
			.data = NULL,
		};

		ret = fast_sample_ipuosd_draw_timestamp(&ipuosd_time);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_ipuosd_draw_timestamp failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	/* 图片：data 是 fmt 指定的原始位图 */
	{
		IPU_OSD_PicConfig ipuosd_pic = {
			.enable = 1,
			.anchor = OSD_ANCHOR_BOTTOM_LEFT,
			.margin = IPU_OSD_MARGIN,
			.width = 100,
			.height = 100,
			.fmt = PIX_FMT_BGRA,
			.data = logodata_100x100_bgra,
		};

		ret = fast_sample_ipuosd_draw_pic(&ipuosd_pic);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_ipuosd_draw_pic failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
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

	ret = fast_sample_framesource_streamon();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_framesource_streamon failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	/*
	 * 启动OSD功能：ISP 与 IPU 两个引擎各自独立，需要哪个就调哪个。
	 *
	 * 改 OSD 参数进 fast_sample_isposd_start() / fast_sample_ipuosd_start()，
	 * 这里只负责按顺序把两个引擎拉起来。
	 *
	 * 往 tx-isp-fast.c 移植时，把上面两个函数里的内容按需拷过去，替换掉那段
	 * “OSD功能请参考 sample/fast_sample_osd_kernel_enc.c”的注释。只能在那边拷
	 * 内容、不能调这两个函数，两个函数是 static。
	 *
	 * 注意：同一路码流最多由一个引擎贴，不叠加。
	 *
	 * 主码流
	 *   启了 ISP OSD -> 归 ISP OSD，IPU 不碰主码流；
	 *   没启 ISP OSD -> 归 IPU OSD。但 direct_mode 非 0 时主码流走 ISP
	 *                   直通（IVDC）编码，不经帧路径，IPU 拿不到 buffer，
	 *                   这种情况主码流上没有 OSD。
	 *
	 * 子码流
	 *   一律归 IPU OSD。ISP OSD 的图元挂在 sensor 的 ISP 输出上，贴不到子码流。
	 */
	ret = fast_sample_isposd_start();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_isposd_start failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = fast_sample_ipuosd_start();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_ipuosd_start failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
	/* 结束 */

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

	/* 内核编码器只有固定 QP，没有码控：Iqp/Pqp 直接决定整幅画面的清晰度。*/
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
