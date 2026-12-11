/*
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#include "sample-common.h"
#include "sample-common-framesource.h"
#include "sample-common-encoder.h"

#define TAG "sample-Encoder-video"
//#define ENABLE_JPEG_ENCODE

/* Print a prominent framed hint and flush immediately when conditions are not met */
#define SKIP_MSG(fmt, ...) do {                                            \
		printf("\n");                                                  \
		printf("====================================================\n"); \
		printf("  [%s] SKIP: " fmt "\n", TAG, ##__VA_ARGS__);          \
		printf("====================================================\n"); \
		printf("\n");                                                  \
		fflush(stdout);                                                \
	} while (0)

/* Validate per-platform encoder resolution limits; skip encoding when exceeded (avoid low-level assert/error) */
static int encoder_resolution_ok(int w, int h)
{
	IMP_CPUType cpu = sample_system_get_cpuinfo();
	int max_w = 0, max_h = 0;
	long max_pix = 0;

	if (cpu == SAMPLE_CPU_TYPE_T33) {
		max_w = 3200; max_h = 3200; max_pix = 6000000;
	} else if (cpu == SAMPLE_CPU_TYPE_T32) {
		max_w = 3840; max_h = 3840;
	} else if (cpu == SAMPLE_CPU_TYPE_T32PRO) {
		max_w = 4096; max_h = 3024;
	} else {
		return 1;
	}

	if (w < 256 || h < 128 || w > max_w || h > max_h)
		return 0;
	if ((w & 1) || (h & 1))
		return 0;
	if (max_pix && (long)w * h > max_pix)
		return 0;
	return 1;
}

extern struct chn_conf chn[];
extern int direct_switch;

int main(int argc, char *argv[])
{
	int i = 0;
	int ret = 0;
	int direct_mode = 0;
	IMPFSJointAttr attr[2];
	IMPISPFrameDropAttr drop_attr;

	memset(attr, 0xff, sizeof(attr));
	memset(&drop_attr, 0x0, sizeof(drop_attr));

	attr[0].position[0][0] = 0;
	attr[0].position[1][0] = 1;
	chn[0].joint.enable = 1;
	chn[1].joint.enable = 1;
	chn[0].joint.output = 1;
#if 0
	attr[1].position[0][0] = 1;
	attr[1].position[1][0] = 4;
	chn[1].joint.enable = 1;
	chn[4].joint.enable = 1;
	chn[1].joint.output = 1;
#endif

 	/* Step.1 系统初始化 */
	/* Step.1 System init */
	ret = sample_system_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System init failed\n");
		return -1;
	}

	/* Condition check: non-direct mode + channel 0/1 enabled */
	ret = IMP_FrameSource_GetDirectMode(&direct_mode);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get direct mode failed\n");
		sample_system_exit();
		return -1;
	}
	if (direct_mode != 0) {
		SKIP_MSG("non-direct mode is required (direct_mode=%d)", direct_mode);
		sample_system_exit();
		return 0;
	}
	if (!(chn[0].enable && chn[1].enable)) {
		SKIP_MSG("channel 0 and channel 1 are required");
		sample_system_exit();
		return 0;
	}

	drop_attr.fdrop[0].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 	drop_attr.fdrop[0].lsize = 4;
 	drop_attr.fdrop[0].fmark = 0x5;
 	drop_attr.fdrop[1].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
 	drop_attr.fdrop[1].lsize = 4;
 	drop_attr.fdrop[1].fmark = 0xa;
	IMP_ISP_SetFrameDrop(IMPVI_MAIN, &drop_attr);

	/* Step.2 FrameSource初始化 */
	/* Step.2 FrameSource init */
	ret = sample_framesource_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed\n");
		return -1;
	}

	ret = IMP_FrameSource_CreateJoint(&attr[0]);
	if (ret < 0) {
		SKIP_MSG("first joint layout is unsupported on this platform");
		sample_framesource_exit();
		sample_system_exit();
		return 0;
	}
	printf("[%s %d] width=%d,height=%d\n", __func__, __LINE__, attr[0].width, attr[0].height);
	chn[0].joint.width = attr[0].width;
	chn[0].joint.height = attr[0].height;

	if (!encoder_resolution_ok(chn[0].joint.width, chn[0].joint.height)) {
		SKIP_MSG("joint output %dx%d exceeds encoder limit on this platform",
		         chn[0].joint.width, chn[0].joint.height);
		IMP_FrameSource_DestroyJoint(attr[0].handler);
		sample_framesource_exit();
		sample_system_exit();
		return 0;
	}
#if 0
	ret = IMP_FrameSource_CreateJoint(&attr[1]);
	if (ret < 0) {
		printf("[%s] skip: second joint layout is unsupported on this platform\n", TAG);
		IMP_FrameSource_DestroyJoint(attr[0].handler);
		sample_framesource_exit();
		sample_system_exit();
		return 0;
	}
	printf("[%s %d] width=%d,height=%d\n", __func__, __LINE__, attr[1].width, attr[1].height);
	chn[1].joint.width = attr[1].width;
	chn[1].joint.height = attr[1].height;
#endif
	/* Step.3 Encoder初始化 */
	/* Step.3 Encoder init */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_Encoder_CreateGroup(chn[i].index);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Encoder CreateGroup(%d) failed\n", chn[i].index);
				return -1;
			}
		}
	}

	ret = sample_video_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Video init failed\n");
		return -1;
	}

#ifdef ENABLE_JPEG_ENCODE
	ret = sample_jpeg_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Jpeg init failed\n");
		return -1;
	}
#endif

	/* Step.4 Bind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_System_Bind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Bind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.5 开启视频流 */
	/* Step.5 Stream On */
	ret = sample_framesource_streamon();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOn failed\n");
		return -1;
	}
	chn[1].enable = 0;

	/* Step.6 获取码流和截图 */
	/* Step.6 Get stream and Snap */
	ret = sample_start_get_video_stream();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get video stream failed\n");
		return -1;
	}

#ifdef ENABLE_JPEG_ENCODE
	ret = sample_start_get_jpeg_stream();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get jpeg stream failed\n");
		return -1;
	}
#endif

	/* Step.7 停止获取码流 */
	/* Step.7 Stop get stream */
#ifdef ENABLE_JPEG_ENCODE
	sample_stop_get_jpeg_stream();
#endif
	sample_stop_get_video_stream();
	chn[1].enable = 1;

	/* Step.8 停止视频流 */
	/* Step.8 Stream Off */
	ret = sample_framesource_streamoff();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOff failed\n");
		return -1;
	}

	/* Step.9 解绑 */
	/* Step.9 UnBind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_System_UnBind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "UnBind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.10 Encoder反初始化 */
	/* Step.10 Encoder exit */
#ifdef ENABLE_JPEG_ENCODE
	ret = sample_jpeg_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Jpeg exit failed\n");
		return -1;
	}
#endif

	ret = sample_video_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Video exit failed\n");
		return -1;
	}

	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_Encoder_DestroyGroup(chn[i].index);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Encoder DestroyGroup(%d) failed\n", chn[i].index);
				return -1;
			}
		}
	}

	/* Step.11 FrameSource反初始化 */
	/* Step.11 FrameSource exit */
	ret = sample_framesource_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource exit failed\n");
		return -1;
	}

	/* Step.12 系统反初始化 */
	/* Step.12 System exit */
	ret = sample_system_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System exit failed\n");
		return -1;
	}

	return 0;
}
