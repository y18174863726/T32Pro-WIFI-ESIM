#include <riscv.h>
#include "log.h"
#include "config.h"
#include "lib_tisp.h"
#include "lib_tisp_api.h"
#include <system_sensor_drv.h>
#include <tx-isp-common.h>
#include "riscv_sensor.h"
#include "sensor_common.h"
#include "soft_ph.h"
#include "tag.h"
#include "riscv_tisp.h"
#include <tx-isp-core.h>

/* VIC / MIPI：vic_init_par 配置表、mbus 码到 bayer 的换算、MIPI 起流。 */
static tisp_vic_init_par_t vic_init_par[4] = {
	{
		.stMipiSensorCtl =
			{
				.hcrop_diff_en = 0,
				.mipi_vcomp_en = 0,
				.mipi_hcomp_en = 0,
				.mipi_crop_start0x = 0,
				.mipi_crop_start0y = 0,
				.mipi_crop_start1x = 0,
				.mipi_crop_start1y = 0,
				.mipi_crop_start2x = 0,
				.mipi_crop_start2y = 0,
				.mipi_crop_start3x = 0,
				.mipi_crop_start3y = 0,
				.line_sync_mode = 0,
				.work_start_flag = 0,
				.data_type_en = 0,
				.data_type_value = RAW10,
				.del_start = 0,
				.sensor_fid_mode = 0,
				.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
				.sensor_mode = TX_SENSOR_DEFAULT_MODE,
				.sensor_csi_fmt = TX_SENSOR_RAW10, // RAW12
				/* .sensor_csi_fmt = TX_SENSOR_RAW12,//RAW12 */
			},
		.image_twidth = 1920,
		.image_theight = 1080,
	},
	{
		.stMipiSensorCtl =
			{
				.hcrop_diff_en = 0,
				.mipi_vcomp_en = 0,
				.mipi_hcomp_en = 0,
				.mipi_crop_start0x = 0,
				.mipi_crop_start0y = 0,
				.mipi_crop_start1x = 0,
				.mipi_crop_start1y = 0,
				.mipi_crop_start2x = 0,
				.mipi_crop_start2y = 0,
				.mipi_crop_start3x = 0,
				.mipi_crop_start3y = 0,
				.line_sync_mode = 0,
				.work_start_flag = 0,
				.data_type_en = 0,
				.data_type_value = RAW10,
				.del_start = 0,
				.sensor_fid_mode = 0,
				.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
				.sensor_mode = TX_SENSOR_DEFAULT_MODE,
				.sensor_csi_fmt = TX_SENSOR_RAW10, // RAW12
				/* .sensor_csi_fmt = TX_SENSOR_RAW12,//RAW12 */
			},
		.image_twidth = 1920,
		.image_theight = 1080,
	},
	{
		.stMipiSensorCtl =
			{
				.hcrop_diff_en = 0,
				.mipi_vcomp_en = 0,
				.mipi_hcomp_en = 0,
				.mipi_crop_start0x = 0,
				.mipi_crop_start0y = 0,
				.mipi_crop_start1x = 0,
				.mipi_crop_start1y = 0,
				.mipi_crop_start2x = 0,
				.mipi_crop_start2y = 0,
				.mipi_crop_start3x = 0,
				.mipi_crop_start3y = 0,
				.line_sync_mode = 0,
				.work_start_flag = 0,
				.data_type_en = 0,
				.data_type_value = RAW10,
				.del_start = 0,
				.sensor_fid_mode = 0,
				.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
				.sensor_mode = TX_SENSOR_DEFAULT_MODE,
				.sensor_csi_fmt = TX_SENSOR_RAW10, // RAW12
				/* .sensor_csi_fmt = TX_SENSOR_RAW12,//RAW12 */
			},
		.image_twidth = 1920,
		.image_theight = 1080,
	},
	{
		.stMipiSensorCtl =
			{
				.hcrop_diff_en = 0,
				.mipi_vcomp_en = 0,
				.mipi_hcomp_en = 0,
				.mipi_crop_start0x = 0,
				.mipi_crop_start0y = 0,
				.mipi_crop_start1x = 0,
				.mipi_crop_start1y = 0,
				.mipi_crop_start2x = 0,
				.mipi_crop_start2y = 0,
				.mipi_crop_start3x = 0,
				.mipi_crop_start3y = 0,
				.line_sync_mode = 0,
				.work_start_flag = 0,
				.data_type_en = 0,
				.data_type_value = RAW10,
				.del_start = 0,
				.sensor_fid_mode = 0,
				.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
				.sensor_mode = TX_SENSOR_DEFAULT_MODE,
				.sensor_csi_fmt = TX_SENSOR_RAW10, // RAW12
				/* .sensor_csi_fmt = TX_SENSOR_RAW12,//RAW12 */
			},
		.image_twidth = 1920,
		.image_theight = 1080,
	}};

/* MDNS compressed mode ratio. */
#define RISCV_MDNS_ZIP_RATIO 15

#define TISP_NUM 4

int isp_init(struct tx_isp_video_in **video_in, tisp_init_par_t *stTispInitPar)
{
	int i = 0;
	static uint8_t vic_num = 0;
	tisp_mem_cfg_t memCfg[TISP_NUM] = {0};
	uint32_t shareSizeTal = 0;
	uint32_t ispSizeTal = 0;
	uint32_t tmp0 = 0, tmp1 = 0;
	uint32_t max_height;
	/* g_rmemStart = 0x4000000; */

	for (i = 0; i < g_sensorNum; i++) {
		uint8_t riscv_mdns_enable = g_switchSetting ? 0 : MDNS_ENABLE;

		lib_tisp_set_mips_para_addr(i, (uint32_t)mips_para_t[i]);
#if SOC_PRJ009
		/* 这两项是 T32P 代 _mips_para 才有的字段 */
		mips_para_t[i]->riscv_enable = 1;
		mips_para_t[i]->riscv_mdns_enable = riscv_mdns_enable;
#endif

		mips_para_t[i]->awbMfPara[0] = 0;
		mips_para_t[i]->awbMfPara[1] = 0;
		mips_para_t[i]->awbMfPara[2] = 225;
		mips_para_t[i]->awbMfPara[3] = 225;
		mips_para_t[i]->awbMfPara[4] = 225;
		mips_para_t[i]->awbMfPara[5] = 225;

		lib_tapi_set_mdnsEn(i, riscv_mdns_enable);
		lib_tisp_sensor_init(i, get_sensor_attr(i));
	}

	for (i = 0; i < g_sensorNum; i++) {
		memCfg[i].sensorNum = g_sensorNum;
		stTispInitPar[i].width = video_in[i]->vi_max_width;
		stTispInitPar[i].height = video_in[i]->vi_max_height;
		stTispInitPar[i].bayer = isp_mbus_to_bayer(video_in[i]->mbus.code);
		stTispInitPar[i].wdrEn = 0;
		stTispInitPar[i].dnMode = 0;
		stTispInitPar[i].sensorId = 0;
		stTispInitPar[i].mdnsZipRatio = RISCV_MDNS_ZIP_RATIO;
		stTispInitPar[i].directMode = 0;
		stTispInitPar[i].stMultisSensorAttr.sensorNum = g_sensorNum;
	}
	/* ipcCacheRow 取最高一摄的高度（与大核 isp_cache_line 同口径）。 */
	max_height = stTispInitPar[0].height;
	for (i = 0; i < g_sensorNum; i++) {
		memCfg[i].width = video_in[i]->vi_max_width;
		memCfg[i].height = video_in[i]->vi_max_height;

		if ((1 == g_sensorNum) && (0 == stTispInitPar[0].wdrEn)) {
			memCfg[0].ipcCacheRow = 0;
		} else {
			if (i < g_sensorNum - 1) {
				if (stTispInitPar[i + 1].height > max_height) {
					max_height = stTispInitPar[i + 1].height;
				}
			}
			if (i == g_sensorNum - 1) {
				if (g_sensorNum > 2) {
					memCfg[i].ipcCacheRow = max_height;
				} else {
					memCfg[i].ipcCacheRow = max_height;
				}
				printf_info("ipc cache row = %d\n", memCfg[i].ipcCacheRow);
			}
		}
		memCfg[i].mdnsZipRatio = RISCV_MDNS_ZIP_RATIO;
		lib_tisp_get_isp_memory_space(i, &memCfg[i]);

		shareSizeTal += memCfg[i].addrShareSize;
		ispSizeTal += memCfg[i].addrIspSize;
	}

	for (i = 0; i < g_sensorNum; i++) {
		if (video_in[i] == NULL) {
			printf("video in error is NULL\n");
			return -1;
		}
		memCfg[i].addrShare = g_rmemStart + tmp0;
		memCfg[i].addrIsp = g_rmemStart + shareSizeTal + tmp1;
		tmp0 += memCfg[i].addrShareSize;
		tmp1 += memCfg[i].addrIspSize;
	}
	memCfg[0].addrRcfg = memCfg[g_sensorNum - 1].addrIsp + memCfg[g_sensorNum - 1].addrIspSize;
	for (i = 0; i < g_sensorNum; i++) {
		lib_tisp_set_isp_memory_space(i, &memCfg[i]);
		/* printf("=============>lib_tisp_init vinum %d %dx%d\n", i, stTispInitPar[i].width,
		 * stTispInitPar[i].height); */
		lib_tisp_init(i, &stTispInitPar[i]);
		lib_tisp_set_ev_start(i, (uint64_t)riscv_param_t[i]->ev);
	}

#if 0
	if(g_rmemStart + isp_mem_size > g_iqDataAddr){
		printf("*******************************\n"
			   "isp mem confict with iq data\n"
			   "*******************************\n");
		stop_riscv();
	}
#endif
	if (g_sensorNum > 2) {
		vic_num = 2;
	} else {
		vic_num = g_sensorNum;
	}
	for (i = 0; i < vic_num; i++) {
		vic_init_par[i].stMultisSensorAttr.sensorNum = g_sensorNum;
		vic_init_par[i].image_twidth = video_in[i]->vi_max_width;
		vic_init_par[i].image_theight = video_in[i]->vi_max_height;
		vic_init_par[i].stMipiSensorCtl.data_type_value =
			video_in[i]->attr->mipi.mipi_sc.data_type_value;
		vic_init_par[i].stMipiSensorCtl.sensor_csi_fmt =
			get_sensor_csi_fmt(i); // video_in->attr.mipi.sensor_csi_fmt;

		lib_tisp_vic_init(i, &vic_init_par[i]);
	}
	return 0;
}

void isp_stream_on(void)
{
	uint8_t vinum;

	lib_tapi_set_isp_frame_mode(g_riscvNum);
	riscv_log_level_ctrl(RISCV_LOG_DEFAULT);
	/* 打开每帧 3A 调试输出，封到第 40 帧。 */
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		lib_tapi_set_debug_ctrl(vinum, 1, 40);
	}
	lib_tisp_stream_on();
	lib_riscv_tisp_vic_start();
	tprintf("====>isp vic start done\n");
}

/* 二次测光：两段式，触发点 mips_para_t[0]->num（3A 帧计数）。 */
#define SECOND_AE_FRAME 2 /* num 越过它做第二段，即第 3 帧起。 */
/* 第一段的起始 EV，0 = 沿用 tag 那支 g_softPhStartEv。 */
#define SECOND_AE_EV_FIRST 0
/* 二次测光示例代码*/
void isp_second_ae_process_custom(void)
{
	static uint8_t second_ae_stage = 0;
	tisp_ae_exprinfo_t ae_exprinfo = {0};
	int ev, i;

	if (second_ae_stage > 1)
		return;

	/* 第一段：首帧起把起始 EV 钉住，AE 转手动。 */
	if (second_ae_stage == 0) {
		if (mips_para_t[0]->num == 0)
			return;

		for (i = 0; i < g_sensorNum; i++) {
			if (SECOND_AE_EV_FIRST) {
				lib_tisp_set_ev_start(i, SECOND_AE_EV_FIRST);
				tiziano_ae_s_ev_sensor_start(i, SECOND_AE_EV_FIRST);
			}
			if (tisp_g_ae_exprinfo_attr(i, &ae_exprinfo) != 0)
				continue;
			ae_exprinfo.AeMode = TISP_OPS_TYPE_MANUAL;
			if (tisp_s_ae_exprinfo_attr(i, &ae_exprinfo) != 0)
				printf("[2nd-ae] vinum%d set exprinfo failed\n", i);
		}
		printf_debug("[2nd-ae] hold ev:%ld frame:%ld\n", mips_para_t[0]->ev, mips_para_t[0]->num);
		second_ae_stage = 1;
		return;
	}

	/* 第二段：按当前 luma 取二次表，重设起始 EV，AE 转回自动。 */
	if (mips_para_t[0]->num <= SECOND_AE_FRAME)
		return;

	for (i = 0; i < g_sensorNum; i++) {
		if (tisp_g_ae_exprinfo_attr(i, &ae_exprinfo) != 0) {
			printf("[2nd-ae] vinum%d get exprinfo failed\n", i);
			continue;
		}
		/* is_sec=0：取二次表。 */
		ev = get_ae_table_value(i, ae_exprinfo.luma, mips_para_t[0]->is_night, 1, 0);
		printf_info("[2nd-ae] vinum%d luma:%ld is_night:%ld ev:%d\n", i, ae_exprinfo.luma,
			    mips_para_t[0]->is_night, ev);
		if (ev > 0) {
			lib_tisp_set_ev_start(i, ev);
			tiziano_ae_s_ev_sensor_start(i, ev);
		}

		ae_exprinfo.AeMode = TISP_OPS_TYPE_AUTO;
		if (tisp_s_ae_exprinfo_attr(i, &ae_exprinfo) != 0)
			printf("[2nd-ae] vinum%d set exprinfo failed\n", i);
	}
	second_ae_stage = 2;
}

void isp_stop_handover(void)
{
	uint8_t vinum;
#if SOFT_PH_ENABLE
	uint8_t dnMode = 0;
	uint32_t softEv = 0;
#endif
#if SOC_PRJ009
	uint16_t awb_weight_rg = 0;
	uint16_t awb_weight_bg = 0;
#endif

	tprintf("[isp] stop\n");
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		if (mips_para_t[vinum]->ev == 0 || mips_para_t[vinum]->aeResult[0] == 0) {
			mips_para_t[vinum]->aeResult[0] = g_startIntt;
			mips_para_t[vinum]->aeResult[1] = g_startAgain;
			mips_para_t[vinum]->aeResult[2] = g_startDgain;
			mips_para_t[vinum]->ev =
				((g_startIntt * g_startAgain) >> 10) * g_startDgain >> 10;
		}
	}
	riscv_cache_refresh();

#if SOFT_PH_ENABLE
	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		(void)lib_tapi_get_soft_riscv(vinum, &dnMode, &softEv);
		g_riscvFastControlPara->soft_ev[vinum] = softEv;
	}
	mips_para_t[0]->is_night = dnMode;
#endif

	for (vinum = 0; vinum < g_sensorNum; vinum++) {
		printf("[result] vinum%d ae   it:%ld ag:%ld dg:%ld ev:%ld softEv:%ld "
		       "is_night:%ld\n",
		       vinum, mips_para_t[vinum]->aeResult[0], mips_para_t[vinum]->aeResult[1],
		       mips_para_t[vinum]->aeResult[2], mips_para_t[vinum]->ev,
		       g_riscvFastControlPara->soft_ev[vinum], mips_para_t[vinum]->is_night);
		printf("                awb  count:%d mfPara:%ld %ld %ld %ld %ld %ld\n",
		       g_awbCount[vinum], mips_para_t[vinum]->awbMfPara[0],
		       mips_para_t[vinum]->awbMfPara[1], mips_para_t[vinum]->awbMfPara[2],
		       mips_para_t[vinum]->awbMfPara[3], mips_para_t[vinum]->awbMfPara[4],
		       mips_para_t[vinum]->awbMfPara[5]);
#if SOC_PRJ009
		if (lib_tisp_api_get_awb_weight_rg_bg(vinum, &awb_weight_rg, &awb_weight_bg) == 0) {
			mips_para_t[vinum]->stApiPara.au16WeightRgBg[0] = awb_weight_rg;
			mips_para_t[vinum]->stApiPara.au16WeightRgBg[1] = awb_weight_bg;
			printf("                awb  weightRgBg:%u %u\n",
			       (unsigned int)awb_weight_rg, (unsigned int)awb_weight_bg);
		} else {
			printf("                awb  weightRgBg:get failed\n");
		}
#endif
	}
}
