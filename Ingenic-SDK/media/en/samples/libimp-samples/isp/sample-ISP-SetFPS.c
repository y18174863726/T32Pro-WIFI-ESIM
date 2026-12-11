/*
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

/*
 * Multi-sensor FPS update rule:
 * 多摄场景下配置帧率时，必须对所有 sensor 同步配置，并按如下顺序调用：
 * 目前 T33/T32Pro 支持多 sensor 配置帧率；T32 多 Sensor 设置帧率不推荐使用。
 * 1. Call the ONESHOT_ENABLE interface.
 *    先调用 ONESHOT_ENABLE 接口。
 * 2. Configure FPS for all sensors.
 *    再为所有 sensor 配置帧率。
 * 3. Call the ONESHOT_DISABLE interface.
 *    最后调用 ONESHOT_DISABLE 接口。
 */

#include "sample-common.h"
#include "sample-common-framesource.h"
#include "sample-common-encoder.h"

#define TAG "sample-ISP-SetFPS"
#define FPS_SWITCH_INTERVAL_SEC 15

extern struct chn_conf chn[];
extern int direct_switch;
int main(int argc, char *argv[])
{
	IMPISPSensorFps fps;
	const int fps_seq[] = {15, 10, 5};
	const int fps_count = sizeof(fps_seq) / sizeof(fps_seq[0]);
	int i = 0;
	int sensor = 0;
	int ret = 0;
	int fps_den = 1;
	int interval_sec = FPS_SWITCH_INTERVAL_SEC;
	IMP_CPUType cpu_type;
	int use_oneshot;

	if (argc > 1)
		interval_sec = atoi(argv[1]);
	if (argc > 2)
		fps_den = atoi(argv[2]);
	if (interval_sec <= 0 || fps_den <= 0) {
		IMP_LOG_ERR(TAG, "invalid interval %d or fps_den %d\n", interval_sec, fps_den);
		return -1;
	}

	/* Step.1 系统初始化 */
	/* Step.1 System init */
	ret = sample_system_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System init failed\n");
		return -1;
	}
	cpu_type = sample_system_get_cpuinfo();
	use_oneshot = SENSOR_NUM > IMPISP_TOTAL_ONE &&
		cpu_type != SAMPLE_CPU_TYPE_T32;

	/* Step.2 FrameSource初始化 */
	/* Step.2 FrameSource init */
	ret = sample_framesource_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed\n");
		return -1;
	}

	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
			ret = IMP_Encoder_CreateGroup(chn[i].index);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Encoder CreateGroup(%d) failed\n", chn[i].index);
				return -1;
			}
		}
	}

	/* Step.3 Encoder初始化 */
	/* Step.3 Encoder init */
	ret = sample_video_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Video init failed\n");
		return -1;
	}

	/* Step.4 绑定 */
	/* Step.4 Bind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
			ret = IMP_System_Bind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Bind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.5 开启数据流 */
	/* Step.5 Stream On */
	ret = sample_framesource_streamon();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOn failed\n");
		return -1;
	}

	/* Step.6 获取码流 */
	/* Step.6 Get stream */
	ret = sample_start_get_video_stream();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get video stream failed\n");
		return -1;
	}

	for (i = 1; i < fps_count; i++) {
		sleep(interval_sec);

		fps.num = fps_seq[i];
		fps.den = fps_den;
		if (use_oneshot) {
			ret = IMP_ISP_OneShotEnable();
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_ISP_OneShotEnable failed\n");
				return -1;
			}
		}

		sleep(1);
		IMP_LOG_INFO(TAG, "Set sensor FPS to %d/%d\n", fps.num, fps.den);
		for (sensor = 0; sensor < SENSOR_NUM && sensor < IMPVI_BUTT; sensor++) {
			ret = IMP_ISP_Tuning_SetSensorFPS((IMPVI_NUM)sensor, &fps);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS sensor%d failed\n", sensor);
				break;
			}
		}

		sleep(1);
		if (use_oneshot) {
			if (IMP_ISP_OneShotDisable() < 0) {
				IMP_LOG_ERR(TAG, "IMP_ISP_OneShotDisable failed\n");
				ret = -1;
			}
		}

		if (ret < 0) {
			return -1;
		}
	}

	/* Step.7 停止获取码流 */
	/* Step.7 Stop Get stream */
	sample_stop_get_video_stream();

	/* Step.8 停止数据流 */
	/* Step.8 Stream Off */
	ret = sample_framesource_streamoff();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOff failed\n");
		return -1;
	}

	/* Step.9 解绑 */
	/* Step.9 UnBind */
	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
			ret = IMP_System_UnBind(&chn[i].framesource_chn, &chn[i].imp_encoder);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "UnBind framesource%d and encoder%d failed\n", chn[i].framesource_chn.groupID, chn[i].imp_encoder.groupID);
				return -1;
			}
		}
	}

	/* Step.10 Encoder反初始化 */
	/* Step.10 Encoder exit */
	ret = sample_video_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Video exit failed\n");
		return -1;
	}

	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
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
