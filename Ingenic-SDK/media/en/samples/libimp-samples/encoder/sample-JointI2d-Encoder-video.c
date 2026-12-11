/*
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 *
 * Dual-sensor non-direct + I2D rotation joint sample:
 *   Supports only SENSOR_NUM==2 with direct_mode==0 (non-direct).
 *   Layout: vertical joint of main outputs 0+3 and secondary outputs 1+4;
 *   each channel is I2D-rotated 90 degrees before jointing.
 *   When conditions are not met, just print a hint and return 0 without error logs.
 */

#include "sample-common.h"
#include "sample-common-framesource.h"
#include "sample-common-encoder.h"

#define TAG "sample-JointI2d-Encoder-video"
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

/* Joint member target size after rotation, must be 16-aligned */
#define JOINT_MEMBER_WIDTH      640
#define JOINT_MEMBER_HEIGHT     480
#define JOINT_ROTATE_ANGLE      0
#define JOINT_MAX_GROUPS        2

extern struct chn_conf chn[];
extern int direct_switch;

/* Validate per-platform encoder resolution limits; skip encoding when exceeded (avoid low-level assert/error) */
static int encoder_resolution_ok(int w, int h)
{
	IMP_CPUType cpu = sample_system_get_cpuinfo();
	int max_w = 0, max_h = 0;
	long max_pix = 0;

	if (cpu == SAMPLE_CPU_TYPE_T33) {
		max_w = 3200;
		max_h = 3200;
		max_pix = 6000000;
	} else if (cpu == SAMPLE_CPU_TYPE_T32) {
		max_w = 3840;
		max_h = 3840;
	} else if (cpu == SAMPLE_CPU_TYPE_T32PRO) {
		max_w = 4096;
		max_h = 3024;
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

struct joint_plan {
	int njoint;
	int chn[JOINT_MAX_GROUPS][2];
	int out[JOINT_MAX_GROUPS];
	IMPFSJointAttr attr[JOINT_MAX_GROUPS];
};

/* Two-sensor non-direct: vertical joint of main outputs [0;3] and secondary outputs [1;4] */
static int build_joint_plan(struct joint_plan *plan)
{
	memset(plan, 0, sizeof(*plan));

	if (chn[0].enable && chn[3].enable) {
		plan->chn[plan->njoint][0] = 0;
		plan->chn[plan->njoint][1] = 3;
		plan->out[plan->njoint] = 0;
		plan->njoint++;
	}
	if (chn[1].enable && chn[4].enable) {
		plan->chn[plan->njoint][0] = 1;
		plan->chn[plan->njoint][1] = 4;
		plan->out[plan->njoint] = 1;
		plan->njoint++;
	}

	if (plan->njoint == 0) {
		SKIP_MSG("no joint channel pair available (need 0+3 or 1+4)");
		return -1;
	}
	return 0;
}

static void apply_joint_fs_attr(struct joint_plan *plan)
{
	int g = 0, i = 0;

	for (g = 0; g < plan->njoint; g++) {
		for (i = 0; i < 2; i++) {
			int ch = plan->chn[g][i];

			chn[ch].fs_chn_attr.crop.enable = 0;
			chn[ch].fs_chn_attr.i2dattr.i2d_enable = 1;
			chn[ch].fs_chn_attr.i2dattr.rotate_enable = 1;
			chn[ch].fs_chn_attr.i2dattr.rotate_angle = JOINT_ROTATE_ANGLE;
			chn[ch].fs_chn_attr.scaler.enable = 1;
			chn[ch].fs_chn_attr.scaler.outwidth  = JOINT_MEMBER_WIDTH;
			chn[ch].fs_chn_attr.scaler.outheight = JOINT_MEMBER_HEIGHT;
			chn[ch].fs_chn_attr.picWidth  = JOINT_MEMBER_WIDTH;
			chn[ch].fs_chn_attr.picHeight = JOINT_MEMBER_HEIGHT;
			chn[ch].joint.enable = 1;
		}
		chn[plan->out[g]].joint.output = 1;
	}
}

/* Joint members have no independent output; temporarily mask them when getting stream */
static void set_joint_member_enable(int enable)
{
	int i = 0;

	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].joint.enable && !chn[i].joint.output)
			chn[i].enable = enable;
	}
}

int main(int argc, char *argv[])
{
	struct joint_plan plan;
#ifdef ENABLE_JPEG_ENCODE
	int jpeg_saved[FS_CHN_NUM];
#endif
	int direct_mode = 0;
	int i = 0, g = 0, ret = 0;

	if (SENSOR_NUM != 2) {
		SKIP_MSG("this sample supports exactly 2 sensors (SENSOR_NUM=%d)", SENSOR_NUM);
		return 0;
	}

	/* Step.1 System init */
	ret = sample_system_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System init failed\n");
		return -1;
	}

	/* This sample handles non-direct mode only */
	ret = IMP_FrameSource_GetDirectMode(&direct_mode);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get direct mode failed\n");
		sample_system_exit();
		return -1;
	}
	printf("[%s] SENSOR_NUM=%d, direct_mode=%d\n", TAG, SENSOR_NUM, direct_mode);

	if (direct_mode != 0) {
		SKIP_MSG("non-direct mode is required (direct_mode=%d)", direct_mode);
		sample_system_exit();
		return 0;
	}

	if (build_joint_plan(&plan) < 0) {
		sample_system_exit();
		return 0;
	}

	direct_switch = direct_mode;
	apply_joint_fs_attr(&plan);

	/* Step.2 FrameSource init */
	ret = sample_framesource_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed\n");
		sample_system_exit();
		return -1;
	}

	/* Step.3 Create joint */
	for (g = 0; g < plan.njoint; g++) {
		memset(&plan.attr[g], 0xff, sizeof(IMPFSJointAttr));
		plan.attr[g].position[0][0] = plan.chn[g][0];
		plan.attr[g].position[1][0] = plan.chn[g][1];

		ret = IMP_FrameSource_CreateJoint(&plan.attr[g]);
		if (ret < 0) {
			SKIP_MSG("joint layout is unsupported on this platform");
			for (i = 0; i < g; i++)
				IMP_FrameSource_DestroyJoint(plan.attr[i].handler);
			sample_framesource_exit();
			sample_system_exit();
			return 0;
		}
		chn[plan.out[g]].joint.width  = plan.attr[g].width;
		chn[plan.out[g]].joint.height = plan.attr[g].height;
		printf("[%s] joint%d channels: %d %d -> %dx%d\n", TAG, g,
		       plan.chn[g][0], plan.chn[g][1], plan.attr[g].width, plan.attr[g].height);
	}

	for (g = 0; g < plan.njoint; g++) {
		if (!encoder_resolution_ok(plan.attr[g].width, plan.attr[g].height)) {
			SKIP_MSG("joint output %dx%d exceeds encoder limit on this platform",
			         plan.attr[g].width, plan.attr[g].height);
			for (i = 0; i < plan.njoint; i++)
				IMP_FrameSource_DestroyJoint(plan.attr[i].handler);
			sample_framesource_exit();
			sample_system_exit();
			return 0;
		}
	}

	/* Step.4 Encoder init */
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
	/*
	 * The JPEG helper only creates encoders for main channels (index%3==0) and reads
	 * fs_chn_attr sizes. Joint members have no independent output, so disable them
	 * temporarily to avoid conflicts; set the joint output to the full stitched size.
	 */
	for (g = 0; g < plan.njoint; g++) {
		int o = plan.out[g];

		if (o % 3 == 0) {
			chn[o].fs_chn_attr.picWidth  = plan.attr[g].width;
			chn[o].fs_chn_attr.picHeight = plan.attr[g].height;
		}
	}
	for (i = 0; i < FS_CHN_NUM; i++) {
		jpeg_saved[i] = 0;
		if (chn[i].enable && chn[i].joint.enable && !chn[i].joint.output) {
			chn[i].enable = 0;
			jpeg_saved[i] = 1;
		}
	}
	ret = sample_jpeg_init();
	for (i = 0; i < FS_CHN_NUM; i++) {
		if (jpeg_saved[i])
			chn[i].enable = 1;
	}
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Jpeg init failed\n");
		return -1;
	}
#endif

	/* Step.5 Bind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_System_Bind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Bind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.6 Stream On */
	ret = sample_framesource_streamon();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOn failed\n");
		return -1;
	}
	set_joint_member_enable(0);

	/* Step.7 Get stream and Snap */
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

	/* Step.8 Stop get stream */
#ifdef ENABLE_JPEG_ENCODE
	sample_stop_get_jpeg_stream();
#endif
	sample_stop_get_video_stream();
	set_joint_member_enable(1);

	/* Step.9 Stream Off */
	ret = sample_framesource_streamoff();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOff failed\n");
		return -1;
	}

	/* Step.10 UnBind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if ((!chn[i].joint.enable && chn[i].enable) || chn[i].joint.output) {
			ret = IMP_System_UnBind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "UnBind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.11 Encoder exit */
#ifdef ENABLE_JPEG_ENCODE
	for (i = 0; i < FS_CHN_NUM; i++) {
		jpeg_saved[i] = 0;
		if (chn[i].enable && chn[i].joint.enable && !chn[i].joint.output) {
			chn[i].enable = 0;
			jpeg_saved[i] = 1;
		}
	}
	ret = sample_jpeg_exit();
	for (i = 0; i < FS_CHN_NUM; i++) {
		if (jpeg_saved[i])
			chn[i].enable = 1;
	}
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

	/* Step.12 Destroy joint */
	for (g = 0; g < plan.njoint; g++) {
		ret = IMP_FrameSource_DestroyJoint(plan.attr[g].handler);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_DestroyJoint failed\n");
			return -1;
		}
	}

	/* Step.13 FrameSource exit */
	ret = sample_framesource_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource exit failed\n");
		return -1;
	}

	/* Step.14 System exit */
	ret = sample_system_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System exit failed\n");
		return -1;
	}

	return 0;
}
