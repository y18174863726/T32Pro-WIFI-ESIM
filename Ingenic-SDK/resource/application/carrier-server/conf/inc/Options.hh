/*
 * Ingenic IMP RTSPServer Option variables, modifiable from the command line.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#ifndef _OPTIONS_HH
#define _OPTIONS_HH

#include <RTSPServer.hh>
#include <imp/imp_common.h>
#include <imp/imp_encoder.h>

/* Stream ids are encoder channel numbers. Four-sensor mode uses 0,1,3,4,6,7,9,10. */
#ifndef MAX_STREAM_CNT
#define MAX_STREAM_CNT 12
#endif

typedef enum RES_TYPE {
	RES_D1 = 0,
	RES_VGA,
	RES_720P,
	RES_HD1,
	RES_CIF,
	RES_QVGA,
} RES_TYPE_t;

typedef struct SENSOR_INFO_S
{
	const char *name;
	uint8_t i2c_addr;
	uint32_t width;
	uint32_t height;
} SENSOR_INFO_T;

typedef struct BoardGpioConfig
{
	int32_t reset_gpio;
	int32_t pwdn_gpio;
	int32_t switch_gpio;
	int8_t mclk_index;
	int8_t i2c_index;
} BoardGpioConfig;

extern portNumBits rtspServerPortNum;
extern UserAuthenticationDatabase* authDB;
extern char* streamDescription;
extern int videoBitrate;
extern int encodeQP;

extern IMPPayloadType gconf_Main_PayLoad;
extern IMPPayloadType gconf_Second_PayLoad;
extern IMPPayloadType gconf_Sec_Main_PayLoad;
extern IMPPayloadType gconf_Sec_Second_PayLoad;
extern IMPPayloadType gconf_Thr_Main_PayLoad;
extern IMPPayloadType gconf_Thr_Second_PayLoad;
extern IMPPayloadType gconf_Fou_Main_PayLoad;
extern IMPPayloadType gconf_Fou_Second_PayLoad;
extern bool gconf_audio;

extern unsigned int gconf_FPS_Num;
extern unsigned int gconf_Sec_FPS_Num;
extern unsigned int gconf_Thr_FPS_Num;
extern unsigned int gconf_Fou_FPS_Num;
extern unsigned int gconf_FPS_Den;
extern int gconf_EncSaveFPSNum;
extern int gconf_EncSaveFPSDen;

extern int gconf_Main_VideoWidth;
extern int gconf_Main_VideoHeight;
extern int gconf_Main_VideoWidth_ori;
extern int gconf_Main_VideoHeight_ori;
extern int gconf_Second_VideoWidth;
extern int gconf_Second_VideoHeight;
extern int gconf_Thrid_VideoWidth;
extern int gconf_Thrid_VideoHeight;

extern int gconf_Sec_Main_VideoWidth;
extern int gconf_Sec_Main_VideoHeight;
extern int gconf_Sec_Main_VideoWidth_ori;
extern int gconf_Sec_Main_VideoHeight_ori;
extern int gconf_Sec_Second_VideoWidth;
extern int gconf_Sec_Second_VideoHeight;
extern int gconf_Sec_Thrid_VideoWidth;
extern int gconf_Sec_Thrid_VideoHeight;

extern int gconf_Thr_Main_VideoWidth;
extern int gconf_Thr_Main_VideoHeight;
extern int gconf_Thr_Main_VideoWidth_ori;
extern int gconf_Thr_Main_VideoHeight_ori;
extern int gconf_Thr_Second_VideoWidth;
extern int gconf_Thr_Second_VideoHeight;
extern int gconf_Thr_Thrid_VideoWidth;
extern int gconf_Thr_Thrid_VideoHeight;

extern int gconf_Fou_Main_VideoWidth;
extern int gconf_Fou_Main_VideoHeight;
extern int gconf_Fou_Main_VideoWidth_ori;
extern int gconf_Fou_Main_VideoHeight_ori;
extern int gconf_Fou_Second_VideoWidth;
extern int gconf_Fou_Second_VideoHeight;
extern int gconf_Fou_Thrid_VideoWidth;
extern int gconf_Fou_Thrid_VideoHeight;

extern char gconf_snapPath[];
extern bool gconf_cli;
extern int gconf_isp_tuning_thread;
extern int g_autoir_enable;
extern char gconf_Sensor_Name[];
extern int gconf_i2c_addr;
extern int gconf_nrvbs;
extern int gconf_stream;
extern int gconf_wdr;
extern int gconf_wdr1;
extern int gconf_wdr2;
extern int gconf_wdr3;
extern int gconf_sensor_num;
extern int gconf_direct_mode;
extern bool gconf_main_ipuosd;
extern int gconf_pic_w;
extern int gconf_pic_h;
extern int gconf_zrt_mode;
extern IMPEncoderRcMode gconf_defRC;
extern char gStringOSD[];
extern bool gStringOSDEn[];
extern bool gTimeStampEn;
extern bool gFPSShowEn;
extern bool gBitrateShowEn;
extern bool gMemShowEn;
extern bool gLogoShowEn;
extern bool LogoShowIsOn[];
extern bool FPSShowIsOn[];
extern bool BitrateShowIsOn[];

extern char gconf_Sensor_Name1[];
extern int gconf_i2c_addr1;
extern char gconf_Sensor_Name2[];
extern int gconf_i2c_addr2;
extern char gconf_Sensor_Name3[];
extern int gconf_i2c_addr3;
extern int gconf_vi_interface;//0 mipi 1 dvp
extern int gconf_vi_interface1;//0 mipi 1 dvp
extern int gconf_default_boot;//0 mipi 1 dvp
extern int gconf_default_boot1;//0 mipi 1 dvp
extern int gconf_default_boot2;//0 mipi 1 dvp
extern int gconf_default_boot3;//0 mipi 1 dvp
extern BoardGpioConfig gconf_board_gpio[4];

/* 55 visible glyphs plus the terminating NUL. */
#define gStringOSDSize 56

/* Parse startup options: 1=continue, 0=help requested, -1=invalid option. */
extern int checkArgs(UsageEnvironment& env, int argc, char** argv);
extern void printStartupHelp(UsageEnvironment& env, const char* programName);
extern int option_save_buf(int fd, void *virAddr, uint32_t size);

#define AFMT_NONE	0
#define AFMT_PCM_RAW16	1
#define AFMT_PCM_ULAW	2
#define AFMT_MPEG2		3
#define AFMT_AMR		4
#define AFMT_AAC		5
#define RECORDPATH		"/mnt/mmc/ingenic.h264"

#define PCM_AUDIO_IS_LITTLE_ENDIAN 0
extern unsigned int audioNumChannels_t;
extern unsigned int audioFormat_t;
extern unsigned int audioSamplingFrequency_t;
extern unsigned int audioOutputBitrate_t;

#endif
