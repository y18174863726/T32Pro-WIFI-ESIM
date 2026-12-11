/*
 * Ingenic IMP RTSPServer Option variables, modifiable from the command line.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <getopt.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <UsageEnvironment.hh>
#include <imp/imp_common.h>
#include <imp/imp_encoder.h>
#include "Options.hh"

unsigned int audioNumChannels_t = 1;
unsigned int audioFormat_t = AFMT_PCM_ULAW;
unsigned int audioSamplingFrequency_t = 16000;
unsigned int audioOutputBitrate_t = 16000 * 16 / 2;

IMPPayloadType gconf_Main_PayLoad = PT_H265;
IMPPayloadType gconf_Second_PayLoad = PT_H265;
IMPPayloadType gconf_Sec_Main_PayLoad = PT_H265;
IMPPayloadType gconf_Sec_Second_PayLoad = PT_H265;
IMPPayloadType gconf_Thr_Main_PayLoad = PT_H265;
IMPPayloadType gconf_Thr_Second_PayLoad = PT_H265;
IMPPayloadType gconf_Fou_Main_PayLoad = PT_H265;
IMPPayloadType gconf_Fou_Second_PayLoad = PT_H265;
bool gconf_audio = 0;

unsigned int gconf_FPS_Num = 25;
unsigned int gconf_Sec_FPS_Num = 25;
unsigned int gconf_Thr_FPS_Num = 25;
unsigned int gconf_Fou_FPS_Num = 25;
unsigned int gconf_FPS_Den = 1;
int gconf_EncSaveFPSNum = 6;
int gconf_EncSaveFPSDen = 1;
/* s0 */
int gconf_Main_VideoWidth = 1920;
int gconf_Main_VideoHeight = 1080;
int gconf_Main_VideoWidth_ori = 1920;
int gconf_Main_VideoHeight_ori = 1080;
int gconf_Second_VideoWidth = 720;
int gconf_Second_VideoHeight = 576;
int gconf_Thrid_VideoWidth = 640;
int gconf_Thrid_VideoHeight = 360;
/* s1 */
int gconf_Sec_Main_VideoWidth = 1920;
int gconf_Sec_Main_VideoHeight = 1080;
int gconf_Sec_Main_VideoWidth_ori = 1920;
int gconf_Sec_Main_VideoHeight_ori = 1080;
int gconf_Sec_Second_VideoWidth = 720;
int gconf_Sec_Second_VideoHeight = 576;
int gconf_Sec_Thrid_VideoWidth = 640;
int gconf_Sec_Thrid_VideoHeight = 360;
/* s2 */
int gconf_Thr_Main_VideoWidth = 1920;
int gconf_Thr_Main_VideoHeight = 1080;
int gconf_Thr_Main_VideoWidth_ori = 1920;
int gconf_Thr_Main_VideoHeight_ori = 1080;
int gconf_Thr_Second_VideoWidth = 720;
int gconf_Thr_Second_VideoHeight = 576;
int gconf_Thr_Thrid_VideoWidth = 640;
int gconf_Thr_Thrid_VideoHeight = 360;
/* s3 */
int gconf_Fou_Main_VideoWidth = 1920;
int gconf_Fou_Main_VideoHeight = 1080;
int gconf_Fou_Main_VideoWidth_ori = 1920;
int gconf_Fou_Main_VideoHeight_ori = 1080;
int gconf_Fou_Second_VideoWidth = 720;
int gconf_Fou_Second_VideoHeight = 576;
int gconf_Fou_Thrid_VideoWidth = 640;
int gconf_Fou_Thrid_VideoHeight = 360;

int gconf_isp_tuning_thread =false;
int g_autoir_enable = 0;
char gconf_snapPath[PATH_MAX] = "/tmp";
#ifdef CARRIER_ENABLE_CLI
bool gconf_cli = true;
#else
bool gconf_cli = false;
#endif
char gconf_Sensor_Name[16] = "gc2063";
int gconf_i2c_addr = 0x37;
int gconf_nrvbs = 2;
int gconf_stream = 2;
int gconf_wdr = 0;
int gconf_wdr1 = 0;
int gconf_wdr2 = 0;
int gconf_wdr3 = 0;
int gconf_sensor_num = 1;
int gconf_direct_mode = 0;
bool gconf_main_ipuosd = false;
int gconf_zrt_mode = 0;
char gStringOSD[gStringOSDSize] = {0};
bool gStringOSDEn[MAX_STREAM_CNT] = {false};
bool gTimeStampEn = True;
/* Production default: show timestamp only.  FPS/bitrate remain opt-in via
 * the runtime CLI so startup OSD does not occupy the image unnecessarily. */
bool gFPSShowEn = false;
bool gBitrateShowEn = false;
bool gMemShowEn = false;
bool gLogoShowEn = false;
bool LogoShowIsOn[MAX_STREAM_CNT] = {false, false};
/* CHN2/5/8/11 are FrameSource-only raw outputs.  They have no Encoder or
 * OSD region; the arrays stay indexed by the physical channel map so the
 * common CLI state remains deterministic. */
bool FPSShowIsOn[MAX_STREAM_CNT] = {
	false, false, false,
	false, false, false,
	false, false, false,
	false, false, false
};
bool BitrateShowIsOn[MAX_STREAM_CNT] = {
	false, false, false,
	false, false, false,
	false, false, false,
	false, false, false
};

char gconf_Sensor_Name1[16] = "gc2063s1";
int gconf_i2c_addr1 = 0x37;
char gconf_Sensor_Name2[16] = "gc2063s2";
int gconf_i2c_addr2 = 0x3f;
char gconf_Sensor_Name3[16] = "gc2063s3";
int gconf_i2c_addr3 = 0x3f;
int gconf_vi_interface = 0;//0 mipi 1 dvp
int gconf_vi_interface1 = 0;//0 mipi 1 dvp
int gconf_default_boot = 0;//0 mipi 1 dvp
int gconf_default_boot1 = 0;//0 mipi 1 dvp
int gconf_default_boot2 = 0;//0 mipi 1 dvp
int gconf_default_boot3 = 0;//0 mipi 1 dvp
BoardGpioConfig gconf_board_gpio[4] = {
	{-1, -1, -1 , -1 , -1 },
	{-1, -1, -1 , -1 , -1 },
	{-1, -1, -1 , -1 , -1 },
	{-1, -1, -1 , -1 , -1 },
};


IMPEncoderRcMode gconf_defRC = ENC_RC_MODE_CBR;

// Initialize option variables to default values:

//for create RTSPServer
portNumBits rtspServerPortNum = 8554;
UserAuthenticationDatabase* authDB = NULL;
//for create ServerMediaSession;
char* streamDescription = strDup("RTSP/RTP stream from Ingenic Media");
int videoBitrate = 1500;
int encodeQP = 28;


SENSOR_INFO_T g_sinfo[] =
{
  {"imx586", 0x1a, 4000, 3000},
  {"imx681", 0x10, 3840, 2160},
  {"sc431hai", 0x30, 2560, 1440},
  {"gc2083", 0x37, 1920, 1080},
  {"sc532hai", 0x30, 2880, 1620},
  {"imx664", 0x37, 2704, 1560},
  {"sc4336p", 0x30, 2560, 1440},
  {"sc438hai", 0x30, 2688, 1520},
  {"os04a10", 0x36, 2688, 1520},
  {"sc835hai", 0x30, 3840, 2160},
  {"gc8613a", 0x31, 3840, 2160},
  {"ov50h40", 0x10, 1920, 1080},
  {"cv5003", 0x35, 2880, 1620},
  {"imx486", 0x10, 4032, 3016},
  {"imx415", 0x1a, 3840, 2160},
  {"sc533hai", 0x30, 2880, 1620},
  {"sc301iot", 0x30, 2048, 1536},
  {"gc4653", 0x29, 2560, 1440},
  {"sc3336p", 0x30, 2304, 1296},
  {"sc3338", 0x30, 2304, 1296},
  {"sc465sl", 0x30, 2560, 1440},
  {"cv8001", 0x35, 1920, 1080},
  {"os05l10", 0x3c, 2880, 1620},
  {"sc235hai", 0x30, 1920, 1080},
  {"sc630ai", 0x36, 2560, 2560},
  {"sc850sl", 0x30, 3840, 2160},
  {"ar0246", 0x30, 1920, 1080},
  {"sc2356", 0x10, 1600, 1200},
  {"sc501ai", 0x32, 2880, 1620},
  {"sc635hai", 0x30, 3200, 1800},
  {"gc8613", 0x31, 3840, 2160},
  {"os06a10", 0x36, 3200, 1800},
  {"cv4007", 0x35, 2560, 1440},
  {"sc4336", 0x30, 2560, 1440},
  {"gc8602", 0x31, 3840, 2160},
  {"sc435hai", 0x30, 2560, 1440},
  {"mis40c1", 0x30, 2560, 1440},
  {"sc450ai", 0x30, 2560, 1440},
  {"cv2003", 0x35, 1280, 720},
  {"os04d10", 0x3c, 2560, 1440},
  {"gc4023", 0x29, 2560, 1440},
  {"sc200ai", 0x30, 1920, 1080},
  {"gc08a8", 0x31, 3264, 2448},
  {"sc485sl", 0x30, 1280, 720},
  {"gc5613", 0x31, 2880, 1620},
  {"gc5603", 0x31, 2880, 1620},
  {"gc4023yh", 0x29, 2560, 1440},
  {"os02g10", 0x3c, 1920, 1080},
  {"gc2063", 0x37, 1920, 1080},
  {"os03a10", 0x36, 2560, 1440},
  {"sc535hai", 0x32, 1280, 960},
  {"sc3332", 0x30, 2304, 1296},
  {"gc05a2", 0x29, 2560, 1440},
  {"cv4006", 0x35, 2560, 1440},
  {"imx362", 0x10, 3840, 2160},
  {"jxk347p", 0x40, 2880, 1620},
  {"cv2005", 0x35, 1920, 1080},
  {"os02k10", 0x36, 1920, 1080},
  {"cv4002", 0x35, 2560, 1440},
  {"sc231hai", 0x30, 1920, 1080},
  {"sc2337p", 0x30, 1920, 1080},
  {"cv4003", 0x35, 2560, 1440},
  {"sc285sl", 0x33, 1920, 1080},
  {"jxk362p", 0x40, 3200, 1800},
  {"os04l10", 0x3c, 2560, 1440},
  {"jxk306p", 0x40, 2560, 1440},
  {"imx179", 0x10, 3280, 2460},
  {"sc500ai", 0x32, 2880, 1620},
  {"gc6603", 0x31, 2688, 2048},
  {"gc3003", 0x37, 2304, 1296},
  {"sc401ai", 0x30, 2560, 1440},
  {"sc2331", 0x30, 1920, 1080},
  {"sc5336", 0x30, 2880, 1620},
  {"gc13b0", 0x4a, 3840, 2880},
  {"sc3336", 0x30, 2304, 1296},
  {"gc02m1", 0x37, 1600, 1200},
  {"os02h10", 0x3c, 1920, 1080},
  {"sc8238", 0x30, 3840, 2160},
  {"sc3332p", 0x30, 1152, 648},
  {"ov2740", 0x36, 960, 540},
  {"gc4683", 0x31, 2560, 1440},
  {"jxk06", 0x40, 2560, 1440},
  {"gc20c3", 0x31, 1920, 1080},
  {"imx582", 0x10, 4000, 3000},
  {"ar0544", 0x10, 2592, 1944},
  {"jxf38pa", 0x46, 1920, 1080},
  {"gc4053", 0x31, 2560, 1440}
};

SENSOR_INFO_T g_sinfos1[] =
{
  {"sc431hais1", 0x30, 2560, 1440},
  {"gc2083s1", 0x37, 1920, 1080},
  {"gc5613s1", 0x31, 2880, 1620},
  {"gc5603s1", 0x31, 2880, 1620},
  {"sc435hais1", 0x30, 2560, 1440},
  {"sc835hais1", 0x30, 3840, 2160},
  {"gc8613as1", 0x31, 3840, 2160},
  {"cv5003s1", 0x35, 2880, 1620},
  {"sc533hais1", 0x30, 2880, 1620},
  {"sc301iots1", 0x30, 2048, 1536},
  {"sc235hais1", 0x30, 1920, 1080},
  {"sc501ais1", 0x32, 2880, 1620},
  {"sc4336ps1", 0x30, 2560, 1440},
  {"os02g10s1", 0x3c, 1920, 1080},
  {"gc2063s1", 0x37, 1920, 1080},
  {"cv2005s1", 0x35, 1920, 1080},
  {"sc231hais1", 0x30, 1920, 1080},
  {"sc2337ps1", 0x30, 1920, 1080},
  {"sc200ais1", 0x30, 1920, 1080},
  {"ov2740s1", 0x36, 960, 540},
  {"gc4653s1", 0x29, 2560, 1440},
  {"gc20c3s1", 0x31, 1920, 1080},
  {"sc3336ps1", 0x30, 2304, 1296}
};

SENSOR_INFO_T g_sinfos2[] =
{
  {"sc301iots2", 0x30, 2048, 1536},
  {"sc3336ps2", 0x30, 2304, 1296},
  {"sc435hais2", 0x32, 2560, 1440},
  {"gc2083s2", 0x3f, 1920, 1080},
  {"gc5603s2", 0x10, 2880, 1620},
  {"gc5613s2", 0x10, 2880, 1620},
  {"gc2063s2", 0x3f, 1920, 1080},
  {"sc200ais2", 0x32, 1920, 1080},
  {"sc231hais2", 0x32, 1920, 1080},
  {"gc20c3s2", 0x31, 1920, 1080},
  {"sc235hais2", 0x32, 1920, 1080}
};

SENSOR_INFO_T g_sinfos3[] =
{
  {"sc301iots3", 0x30, 2048, 1536},
  {"gc2083s3", 0x3f, 1920, 1080},
  {"gc5613s3", 0x10, 2880, 1620},
  {"gc2063s3", 0x3f, 1920, 1080},
  {"sc200ais3", 0x32, 1920, 1080},
  {"sc231hais3", 0x32, 1920, 1080},
  {"gc20c3s3", 0x31, 1920, 1080},
  {"sc235hais3", 0x32, 1920, 1080}
};

static int strToInt(char const* str) {
	int val;
	if (sscanf(str, "%d", &val) == 1) return val;
	return -1;
}

int htoi(char s[])
{
	int n = 0;
	int i = 0;
	while (s[i] != '\0' && s[i] != '\n') {
		if (s[i] == '0') {
			if (s[i+1] == 'x' || s[i+1] == 'X')
				i+=2;
		}
		if (s[i] >= '0' && s[i] <= '9') {
			n = n * 16 + (s[i] - '0');
		} else if (s[i] >= 'a' && s[i] <= 'f') {
			n = n * 16 + (s[i] - 'a') + 10;
		} else if (s[i] >= 'A' && s[i] <= 'F') {
			n = n * 16 + (s[i] - 'A') + 10;
		} else
			return -1;
		++i;
	}

	return n;
}

void printStartupHelp(UsageEnvironment& env, const char* programName)
{
	const char *name = (programName != NULL && programName[0] != '\0') ? programName : "carrier-server";
	env << "Usage: " << name << " [options]\n\n";
	env << "Startup options (long options accept --name=value or --name value):\n";
	env << "  --help / -?                      Print this help and exit before media initialization; example: --help.\n";
	env << "  -p <port>                       RTSP port, default 8554, range 1..65535.\n";
	env << "  --st <sensor>                   Sensor0 type; --st1/--st2/--st3 select other sensors and set default size/I2C.\n";
	env << "  --sensornum <1..4>              Number of enabled sensors.\n";
	env << "  --vi <0|1>                      Sensor0/2 interface: 0=MIPI, 1=DVP.\n";
	env << "  --vi1 <0|1>                     Sensor1/3 interface: 0=MIPI, 1=DVP.\n";
	env << "  --sboot[0..3] <n>               Default boot mode for the selected sensor.\n";
	env << "  --fps[0..3] <n>                 Sensor input FPS numerator, denominator is 1, range 1..120.\n";
	env << "  --wdr[1..3] <0|1>               Enable WDR mode on the matching sensor before AddSensor, default 0.\n";
	env << "  --w/--h                         Sensor0 main width/height; --w1/--h1 .. --w3/--h3 select other sensors.\n";
	env << "  --sw <w> --sh <h>               Common secondary-stream size for all sensors.\n";
	env << "  --nrvbs <1..32>                 FrameSource VB buffer count, default 2.\n";
	env << "  --stream <1..3>                 Encoder max stream count; passed only to IMP_Encoder_SetMaxStreamCnt().\n";
	env << "  --streamcnt <1..3>               Alias of --stream; it does not select channels, RTSP sessions, or OSD.\n";
	env << "  --dm <0|1|2|3|4>                FrameSource direct_mode: 0=off, 1=CHN0, 2=CHN0/3, 3=CHN0/3/6, 4=CHN0/3/6/9.\n";
	env << "  --ipuosd-main                   Use IPUOSD on CHN0/3/6/9 (default is ISPOSD), requires --dm=0.\n";
	env << "  --strings <text>                Add a string OSD to every active channel.\n";
	env << "  --mpt h264|h265                 Main stream codec.\n";
	env << "  --spt h264|h265                 Secondary stream codec.\n";
	env << "  --rc cbr|vbr|fixqp|avbr|cvbr|smart  Rate-control mode, default cbr.\n";
	env << "  --bitrate <kbps>                Target bitrate, default 1500.\n";
	env << "  --qp <0..51>                    Encoder QP, default 28.\n";
	env << "  --audio                         Enable the audio RTSP substream.\n";
	env << "  --snappath <dir>                JPEG snapshot directory, default /tmp; no resident JPEG channel.\n";
	env << "  --autoir                        Enable ISP automatic day/night switching.\n";
	env << "  --nocli                         Disable the runtime stdin CLI.\n";
	env << "  --i2c/--i2c1/--i2c2/--i2c3 <hex> Override Sensor0..3 I2C addresses.\n";
	env << "  --reset_gpio[1..3] <n>          Override reset GPIO for a sensor.\n";
	env << "  --pwdn_gpio[1..3] <n>           Override power-down GPIO for a sensor.\n";
	env << "  --switch_gpio[1..3] <n>         Override sensor switch GPIO.\n";
	env << "  --i2c_index[1..3] <n>           Override sensor I2C controller index.\n";
	env << "  --mclk[1..3] <n>                Override sensor MCLK index.\n";
	env << "  --zrt <0|1>                     Zero-latency encoding mode.\n";
	env << "\nExamples:\n";
	env << "  " << name << " --st=gc8613a --sensornum=1 --vi=0 --sboot=1 --fps=30 \\\n";
	env << "      --streamcnt=2 --dm=0 --mpt=h265 -w=3840 -h=2160\n";
	env << "  " << name << " --st=gc8613a --ipuosd-main --strings=site-A --audio\n";
	env << "  " << name << " --help       Print help only; do not initialize ISP/encoder/RTSP.\n";
	env << "  Option examples:\n";
	env << "    -p=8554 --sensornum=2 --vi=1 --vi1=0 --sboot=1 --sboot1=1\n";
	env << "    --fps=30 --fps1=25 --fps2=15 --fps3=10 --w=3840 --h=2160 --w1=1920 --h1=1080\n";
	env << "    --sw=720 --sh=576 --nrvbs=4 --stream=2 --streamcnt=2 --dm=0\n";
	env << "    --mpt=h265 --spt=h264 --rc=vbr --bitrate=4000 --qp=28 --zrt=1\n";
	env << "    --snappath=/mnt/jpeg --audio --autoir --nocli --strings=site-A\n";
	env << "    --i2c=0x31 --i2c1=0x37 --i2c2=0x3f --i2c3=0x3f\n";
	env << "    --reset_gpio=25 --pwdn_gpio=26 --switch_gpio=27 --i2c_index=0 --mclk=0\n";
	env << "\nNote: -h remains the main-stream height option; use --help or -? for help.\n";
}

int checkArgs(UsageEnvironment& env, int argc, char** argv) {
	bool helpRequested = false;
	while (1) {
		int option_index = 0;
		static struct option long_options[] = {
			{"help", no_argument, 0, 1},
			{"fps", required_argument, 0, 0},
			{"fps1", required_argument, 0, 0},
			{"fps2", required_argument, 0, 0},
			{"fps3", required_argument, 0, 0},
			{"wdr", required_argument, 0, 0},
			{"wdr1", required_argument, 0, 0},
			{"wdr2", required_argument, 0, 0},
			{"wdr3", required_argument, 0, 0},
			{"vi", required_argument, 0, 0},
			{"vi1", required_argument, 0, 0},
			{"sboot", required_argument, 0, 0},
			{"sboot1", required_argument, 0, 0},
			{"sboot2", required_argument, 0, 0},
			{"sboot3", required_argument, 0, 0},
			{"sensornum", required_argument, 0, 0},
			{"snappath", required_argument, 0, 0},
			{"nocli", no_argument, 0, 0},
			{"sw", required_argument, 0, 0},
			{"sh", required_argument, 0, 0},
			{"w", required_argument, 0, 0},
			{"h", required_argument, 0, 0},
			{"w1", required_argument, 0, 0},
			{"h1", required_argument, 0, 0},
			{"w2", required_argument, 0, 0},
			{"h2", required_argument, 0, 0},
			{"w3", required_argument, 0, 0},
			{"h3", required_argument, 0, 0},
			{"st", required_argument, 0, 0},
			{"st1", required_argument, 0, 0},
			{"st2", required_argument, 0, 0},
			{"st3", required_argument, 0, 0},
			{"i2c", required_argument, 0, 0},
			{"i2c1", required_argument, 0, 0},
			{"i2c2", required_argument, 0, 0},
			{"i2c3", required_argument, 0, 0},
			{"autoir", no_argument, 0, 0},
			{"nrvbs", required_argument, 0, 0},
			{"stream", required_argument, 0, 0},
			{"streamcnt", required_argument, 0, 0},
			{"rc", required_argument, 0, 0},
			{"strings", required_argument, 0, 0},
			{"audio", no_argument, 0, 0},
			{"bitrate", required_argument, 0, 0},
			{"qp", required_argument, 0, 0},
			{"mpt", required_argument, 0, 0},
			{"spt", required_argument, 0, 0},
			{"dm", required_argument, 0, 0},
			{"ipuosd-main", no_argument, 0, 0},
			{"zrt", required_argument, 0, 0},
			{"reset_gpio", required_argument, 0, 0},
			{"reset_gpio1", required_argument, 0, 0},
			{"reset_gpio2", required_argument, 0, 0},
			{"reset_gpio3", required_argument, 0, 0},
			{"pwdn_gpio", required_argument, 0, 0},
			{"pwdn_gpio1", required_argument, 0, 0},
			{"pwdn_gpio2", required_argument, 0, 0},
			{"pwdn_gpio3", required_argument, 0, 0},
			{"switch_gpio", required_argument, 0, 0},
			{"switch_gpio1", required_argument, 0, 0},
			{"switch_gpio2", required_argument, 0, 0},
			{"switch_gpio3", required_argument, 0, 0},
			{"i2c_index", required_argument, 0, 0},
			{"i2c_index1", required_argument, 0, 0},
			{"i2c_index2", required_argument, 0, 0},
			{"i2c_index3", required_argument, 0, 0},
			{"mclk", required_argument, 0, 0},
			{"mclk1", required_argument, 0, 0},
			{"mclk2", required_argument, 0, 0},
			{"mclk3", required_argument, 0, 0},
			{0, 0, 0, 0}
		};

		int c = getopt_long_only(argc, argv, "p:w:h:?",
							 long_options, &option_index);
		if (c == -1) break;
		unsigned int scnt = 0;
		unsigned int cnt = 0;

		switch (c) {
		case 1:
			helpRequested = true;
			break;
		case 0: {
			char const* option = long_options[option_index].name;
			if (strcmp(option, "fps") == 0) {
				gconf_FPS_Num = strToInt(optarg);
			} else if (strcmp(option, "fps1") == 0) {
				gconf_Sec_FPS_Num = strToInt(optarg);
			} else if (strcmp(option, "fps2") == 0) {
				gconf_Thr_FPS_Num = strToInt(optarg);
			} else if (strcmp(option, "fps3") == 0) {
				gconf_Fou_FPS_Num = strToInt(optarg);
			} else if (strcmp(option, "wdr") == 0) {
				gconf_wdr = strToInt(optarg);
			} else if (strcmp(option, "wdr1") == 0) {
				gconf_wdr1 = strToInt(optarg);
			} else if (strcmp(option, "wdr2") == 0) {
				gconf_wdr2 = strToInt(optarg);
			} else if (strcmp(option, "wdr3") == 0) {
				gconf_wdr3 = strToInt(optarg);
			} else if (strcmp(option, "st3") == 0) {
				strncpy(gconf_Sensor_Name3, optarg, sizeof(gconf_Sensor_Name3) - 1);
				gconf_Sensor_Name3[sizeof(gconf_Sensor_Name3) - 1] = '\0';
				scnt = sizeof(g_sinfos3)/sizeof(g_sinfos3[0]);
				for(cnt = 0; cnt < scnt; cnt++) {
					if (strncmp(optarg, g_sinfos3[cnt].name, strlen(optarg)) == 0) {
						gconf_i2c_addr3 = g_sinfos3[cnt].i2c_addr;
						gconf_Fou_Main_VideoWidth = g_sinfos3[cnt].width;
						gconf_Fou_Main_VideoHeight = g_sinfos3[cnt].height;
						gconf_Fou_Main_VideoWidth_ori = gconf_Fou_Main_VideoWidth;
						gconf_Fou_Main_VideoHeight_ori = gconf_Fou_Main_VideoHeight;
						break;
					}
				}
				env << "Sensor3 Type : " << optarg << "\n";
			} else if (strcmp(option, "st2") == 0) {
				strncpy(gconf_Sensor_Name2, optarg, sizeof(gconf_Sensor_Name2) - 1);
				gconf_Sensor_Name2[sizeof(gconf_Sensor_Name2) - 1] = '\0';
				scnt = sizeof(g_sinfos2)/sizeof(g_sinfos2[0]);
				for(cnt = 0; cnt < scnt; cnt++) {
					if (strncmp(optarg, g_sinfos2[cnt].name, strlen(optarg)) == 0) {
						gconf_i2c_addr2 = g_sinfos2[cnt].i2c_addr;
						gconf_Thr_Main_VideoWidth = g_sinfos2[cnt].width;
						gconf_Thr_Main_VideoHeight = g_sinfos2[cnt].height;
						gconf_Thr_Main_VideoWidth_ori = gconf_Thr_Main_VideoWidth;
						gconf_Thr_Main_VideoHeight_ori = gconf_Thr_Main_VideoHeight;
						break;
					}
				}
				env << "Sensor2 Type : " << optarg << "\n";
			} else if (strcmp(option, "st1") == 0) {
				strncpy(gconf_Sensor_Name1, optarg, sizeof(gconf_Sensor_Name1) - 1);
				gconf_Sensor_Name1[sizeof(gconf_Sensor_Name1) - 1] = '\0';
				scnt = sizeof(g_sinfos1)/sizeof(g_sinfos1[0]);
				for(cnt = 0; cnt < scnt; cnt++) {
					if (strncmp(optarg, g_sinfos1[cnt].name, strlen(optarg)) == 0) {
						gconf_i2c_addr1 = g_sinfos1[cnt].i2c_addr;
						gconf_Sec_Main_VideoWidth = g_sinfos1[cnt].width;
						gconf_Sec_Main_VideoHeight = g_sinfos1[cnt].height;
						gconf_Sec_Main_VideoWidth_ori = gconf_Sec_Main_VideoWidth;
						gconf_Sec_Main_VideoHeight_ori = gconf_Sec_Main_VideoHeight;
						break;
					}
				}
				env << "Sensor1 Type : " << optarg << "\n";

			} else if (strcmp(option, "st") == 0) {
				strncpy(gconf_Sensor_Name, optarg, sizeof(gconf_Sensor_Name) - 1);
				gconf_Sensor_Name[sizeof(gconf_Sensor_Name) - 1] = '\0';
				scnt = sizeof(g_sinfo)/sizeof(g_sinfo[0]);
				for(cnt = 0; cnt < scnt; cnt++) {
					if (strncmp(optarg, g_sinfo[cnt].name, strlen(optarg)) == 0) {
						gconf_i2c_addr = g_sinfo[cnt].i2c_addr;
						gconf_Main_VideoWidth = g_sinfo[cnt].width;
						gconf_Main_VideoHeight = g_sinfo[cnt].height;
						gconf_Main_VideoWidth_ori = gconf_Main_VideoWidth;
						gconf_Main_VideoHeight_ori = gconf_Main_VideoHeight;
						break;
					}
				}
				env << "Sensor Type : " << optarg << "\n";

			} else if (strcmp(option, "vi") == 0) {
				gconf_vi_interface = strToInt(optarg);
			} else if (strcmp(option, "vi1") == 0) {
				gconf_vi_interface1 = strToInt(optarg);
			} else if (strcmp(option, "sboot") == 0) {
				gconf_default_boot = strToInt(optarg);
			} else if (strcmp(option, "sboot1") == 0) {
				gconf_default_boot1 = strToInt(optarg);
			} else if (strcmp(option, "sboot2") == 0) {
				gconf_default_boot2 = strToInt(optarg);
			} else if (strcmp(option, "sboot3") == 0) {
				gconf_default_boot3 = strToInt(optarg);
			} else if (strcmp(option, "sensornum") == 0) {
				gconf_sensor_num = strToInt(optarg);
			} else if (strcmp(option, "autoir") == 0) {
				g_autoir_enable = 1;
				gconf_isp_tuning_thread = true;
			} else if (strcmp(option, "snappath") == 0) {
				snprintf(gconf_snapPath, sizeof(gconf_snapPath), "%s", optarg);
			} else if (strcmp(option, "nocli") == 0) {
				gconf_cli = false;
			} else if (strcmp(option, "w") == 0) {
				gconf_Main_VideoWidth = strToInt(optarg);
			} else if (strcmp(option, "h") == 0) {
				gconf_Main_VideoHeight = strToInt(optarg);
			} else if (strcmp(option, "w1") == 0) {
				gconf_Sec_Main_VideoWidth = strToInt(optarg);
			} else if (strcmp(option, "h1") == 0) {
				gconf_Sec_Main_VideoHeight = strToInt(optarg);
			} else if (strcmp(option, "w2") == 0) {
				gconf_Thr_Main_VideoWidth = strToInt(optarg);
			} else if (strcmp(option, "h2") == 0) {
				gconf_Thr_Main_VideoHeight = strToInt(optarg);
			} else if (strcmp(option, "w3") == 0) {
				gconf_Fou_Main_VideoWidth = strToInt(optarg);
			} else if (strcmp(option, "h3") == 0) {
				gconf_Fou_Main_VideoHeight = strToInt(optarg);
			} else if (strcmp(option, "sw") == 0) {
				gconf_Second_VideoWidth = strToInt(optarg);
				gconf_Sec_Second_VideoWidth = gconf_Second_VideoWidth;
				gconf_Thr_Second_VideoWidth = gconf_Second_VideoWidth;
				gconf_Fou_Second_VideoWidth = gconf_Second_VideoWidth;
			} else if (strcmp(option, "sh") == 0) {
				gconf_Second_VideoHeight = strToInt(optarg);
				gconf_Sec_Second_VideoHeight = gconf_Second_VideoHeight;
				gconf_Thr_Second_VideoHeight = gconf_Second_VideoHeight;
				gconf_Fou_Second_VideoHeight = gconf_Second_VideoHeight;
			} else if (strcmp(option, "i2c") == 0) {
				gconf_i2c_addr = htoi(optarg);
			} else if (strcmp(option, "i2c1") == 0) {
				gconf_i2c_addr1 = htoi(optarg);
			} else if (strcmp(option, "i2c2") == 0) {
				gconf_i2c_addr2 = htoi(optarg);
			} else if (strcmp(option, "i2c3") == 0) {
				gconf_i2c_addr3 = htoi(optarg);
			} else if (strcmp(option, "nrvbs") == 0) {
				gconf_nrvbs = strToInt(optarg);
			} else if (strcmp(option, "stream") == 0 || strcmp(option, "streamcnt") == 0) {
				gconf_stream = strToInt(optarg);
			} else if (strcmp(option, "rc") == 0) {
				if (strcmp(optarg, "vbr") == 0) {
					gconf_defRC = ENC_RC_MODE_VBR;
				} else if (strcmp(optarg, "cbr") == 0) {
					gconf_defRC = ENC_RC_MODE_CBR;
				} else if (strcmp(optarg, "fixqp") == 0) {
					gconf_defRC = ENC_RC_MODE_FIXQP;
				} else if (strcmp(optarg, "avbr") == 0) {
					gconf_defRC = ENC_RC_MODE_AVBR;
				} else if (strcmp(optarg, "cvbr") == 0) {
					gconf_defRC = ENC_RC_MODE_CVBR;
				} else if (strcmp(optarg, "smart") == 0) {
					gconf_defRC = ENC_RC_MODE_SMART;
				} else {
					env << "Invalid RC method: " << optarg << "\n";
				}
			} else if (strcmp(option, "strings") == 0) {
				memset(gStringOSD, 0, sizeof(gStringOSD));
				if (strlen(optarg) >= gStringOSDSize) {
					memcpy(gStringOSD, optarg, gStringOSDSize - 1);
					gStringOSD[gStringOSDSize - 1] = '\0';
					printf("The string U want to show is to long\n");
				} else {
					memcpy(gStringOSD, optarg, strlen(optarg));
				}
				for (int stream = 0; stream < MAX_STREAM_CNT; ++stream)
					gStringOSDEn[stream] = true;
			} else if (strcmp(option, "audio") == 0) {
				gconf_audio = true;
			} else if (strcmp(option, "bitrate") == 0) {
				videoBitrate = strToInt(optarg);
			} else if (strcmp(option, "qp") == 0) {
				encodeQP = strToInt(optarg);
			} else if (strcmp(option, "mpt") == 0) {
				if (strncmp(optarg, "h264", sizeof("h264")) == 0) {
					gconf_Main_PayLoad = PT_H264;
					gconf_Sec_Main_PayLoad = PT_H264;
					gconf_Thr_Main_PayLoad = PT_H264;
					gconf_Fou_Main_PayLoad = PT_H264;
				} else if (strncmp(optarg, "h265", sizeof("h265")) == 0) {
					gconf_Main_PayLoad = PT_H265;
					gconf_Sec_Main_PayLoad = PT_H265;
					gconf_Thr_Main_PayLoad = PT_H265;
					gconf_Fou_Main_PayLoad = PT_H265;
				}
			} else if (strcmp(option, "spt") == 0) {
				if (strncmp(optarg, "h264", sizeof("h264")) == 0) {
					gconf_Second_PayLoad = PT_H264;
					gconf_Sec_Second_PayLoad = PT_H264;
					gconf_Thr_Second_PayLoad = PT_H264;
					gconf_Fou_Second_PayLoad = PT_H264;
				} else if (strncmp(optarg, "h265", sizeof("h265")) == 0) {
					gconf_Second_PayLoad = PT_H265;
					gconf_Sec_Second_PayLoad = PT_H265;
					gconf_Thr_Second_PayLoad = PT_H265;
					gconf_Fou_Second_PayLoad = PT_H265;
				}
			} else if (strcmp(option, "dm") == 0) {
				gconf_direct_mode = strToInt(optarg);
			} else if (strcmp(option, "ipuosd-main") == 0) {
				gconf_main_ipuosd = true;
			} else if (strcmp(option, "zrt") == 0) {
				gconf_zrt_mode = strToInt(optarg);
			} else if (strcmp(option, "reset_gpio") == 0) {
				gconf_board_gpio[0].reset_gpio = strToInt(optarg);
			} else if (strcmp(option, "reset_gpio1") == 0) {
				gconf_board_gpio[1].reset_gpio = strToInt(optarg);
			} else if (strcmp(option, "reset_gpio2") == 0) {
				gconf_board_gpio[2].reset_gpio = strToInt(optarg);
			} else if (strcmp(option, "reset_gpio3") == 0) {
				gconf_board_gpio[3].reset_gpio = strToInt(optarg);
			} else if (strcmp(option, "pwdn_gpio") == 0) {
				gconf_board_gpio[0].pwdn_gpio = strToInt(optarg);
			} else if (strcmp(option, "pwdn_gpio1") == 0) {
				gconf_board_gpio[1].pwdn_gpio = strToInt(optarg);
			} else if (strcmp(option, "pwdn_gpio2") == 0) {
				gconf_board_gpio[2].pwdn_gpio = strToInt(optarg);
			} else if (strcmp(option, "pwdn_gpio3") == 0) {
				gconf_board_gpio[3].pwdn_gpio = strToInt(optarg);
			} else if (strcmp(option, "switch_gpio") == 0) {
				gconf_board_gpio[0].switch_gpio = strToInt(optarg);
			} else if (strcmp(option, "switch_gpio1") == 0) {
				gconf_board_gpio[1].switch_gpio = strToInt(optarg);
			} else if (strcmp(option, "switch_gpio2") == 0) {
				gconf_board_gpio[2].switch_gpio = strToInt(optarg);
			} else if (strcmp(option, "switch_gpio3") == 0) {
				gconf_board_gpio[3].switch_gpio = strToInt(optarg);
			} else if (strcmp(option, "i2c_index") == 0) {
				gconf_board_gpio[0].i2c_index = strToInt(optarg);
			} else if (strcmp(option, "i2c_index1") == 0) {
				gconf_board_gpio[1].i2c_index = strToInt(optarg);
			} else if (strcmp(option, "i2c_index2") == 0) {
				gconf_board_gpio[2].i2c_index = strToInt(optarg);
			} else if (strcmp(option, "i2c_index3") == 0) {
				gconf_board_gpio[3].i2c_index = strToInt(optarg);
			} else if (strcmp(option, "mclk") == 0) {
				gconf_board_gpio[0].mclk_index = strToInt(optarg);
			} else if (strcmp(option, "mclk1") == 0) {
				gconf_board_gpio[1].mclk_index = strToInt(optarg);
			} else if (strcmp(option, "mclk2") == 0) {
				gconf_board_gpio[2].mclk_index = strToInt(optarg);
			} else if (strcmp(option, "mclk3") == 0) {
				gconf_board_gpio[3].mclk_index = strToInt(optarg);
			}
			break;
		}

		case 'p': {
			int rtspServerPortNumArg;
			if (optarg && sscanf(optarg, "%d", &rtspServerPortNumArg) == 1
				&& rtspServerPortNumArg > 0 && rtspServerPortNumArg < 65536) {
				rtspServerPortNum = rtspServerPortNumArg;
			} else {
				env << "Invalid RTSP port num argument: " << optarg << "\n";
			}
			break;
		}
		case 'w': {
			int videoWidthArg;
			if (sscanf(optarg, "%d", &videoWidthArg) == 1
				&& videoWidthArg > 0) {
				gconf_Main_VideoWidth = videoWidthArg;
				gconf_Main_VideoWidth_ori = gconf_Main_VideoWidth;
			} else {
				env << "Invalid video width argument: " << optarg << "\n";
			}
			break;
		}
		case 'h': {
			int videoHeightArg;
			if (sscanf(optarg, "%d", &videoHeightArg) == 1
				&& videoHeightArg > 0) {
				gconf_Main_VideoHeight = videoHeightArg;
				gconf_Main_VideoHeight_ori = gconf_Main_VideoHeight;
			} else {
				env << "Invalid video height argument: " << optarg << "\n";
			}
			break;
		}
		case '?':
			/* getopt returns '?' for the explicitly supported short help form
			 * and for malformed/unknown options. Distinguish -? from errors. */
			if (optind > 0 && optind <= argc && strcmp(argv[optind - 1], "-?") == 0) {
				helpRequested = true;
			} else {
				env << "Unknown or malformed startup option. Use --help for usage.\n";
				return -1;
			}
			break;
		}
	}
	if (helpRequested) {
		printStartupHelp(env, argc > 0 ? argv[0] : "carrier-server");
		return 0;
	}

	/* Reject values that would later become invalid SDK attributes or cause
	 * arithmetic faults in the stream/OSD workers. */
	if (gconf_sensor_num < 1 || gconf_sensor_num > 4) {
		env << "Invalid sensornum; using 1\n";
		gconf_sensor_num = 1;
	}
	if (gconf_vi_interface < 0 || gconf_vi_interface > 1) {
		env << "Invalid --vi; using MIPI (0)\n";
		gconf_vi_interface = 0;
	}
	if (gconf_vi_interface1 < 0 || gconf_vi_interface1 > 1) {
		env << "Invalid --vi1; using MIPI (0)\n";
		gconf_vi_interface1 = 0;
	}
	if (gconf_direct_mode < 0 || gconf_direct_mode > 4) {
		env << "Invalid --dm; using 0\n";
		gconf_direct_mode = 0;
	}
	if (gconf_nrvbs < 1 || gconf_nrvbs > 32) {
		env << "Invalid --nrvbs; using 2\n";
		gconf_nrvbs = 2;
	}
	if (gconf_stream < 1 || gconf_stream > 3) {
		env << "Invalid --stream/--streamcnt; using 2\n";
		gconf_stream = 2;
	}
	if (gconf_wdr < 0 || gconf_wdr > 1) {
		env << "Invalid --wdr; using 0\n";
		gconf_wdr = 0;
	}
	if (gconf_wdr1 < 0 || gconf_wdr1 > 1) {
		env << "Invalid --wdr1; using 0\n";
		gconf_wdr1 = 0;
	}
	if (gconf_wdr2 < 0 || gconf_wdr2 > 1) {
		env << "Invalid --wdr2; using 0\n";
		gconf_wdr2 = 0;
	}
	if (gconf_wdr3 < 0 || gconf_wdr3 > 1) {
		env << "Invalid --wdr3; using 0\n";
		gconf_wdr3 = 0;
	}
	if (gconf_FPS_Num == 0 || gconf_FPS_Num > 120 ||
		gconf_Sec_FPS_Num == 0 || gconf_Sec_FPS_Num > 120 ||
		gconf_Thr_FPS_Num == 0 || gconf_Thr_FPS_Num > 120 ||
		gconf_Fou_FPS_Num == 0 || gconf_Fou_FPS_Num > 120) {
		env << "Invalid sensor FPS; using 25\n";
		gconf_FPS_Num = 25;
		gconf_Sec_FPS_Num = 25;
		gconf_Thr_FPS_Num = 25;
		gconf_Fou_FPS_Num = 25;
	}
	if (videoBitrate <= 0) {
		env << "Invalid bitrate; using 1500 kbps\n";
		videoBitrate = 1500;
	}
	if (encodeQP < 0 || encodeQP > 51) {
		env << "Invalid QP; using 28\n";
		encodeQP = 28;
	}
	if (gconf_main_ipuosd && gconf_direct_mode != 0) {
		env << "--ipuosd-main requires --dm=0; disabling main-channel IPU OSD\n";
		gconf_main_ipuosd = false;
	}
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	const int injectSensor = CARRIER_FRAME_INJECT_SOURCE_CHANNEL / 3;
	if (injectSensor >= gconf_sensor_num) {
		env << "frame inject CHN" << CARRIER_FRAME_INJECT_SOURCE_CHANNEL
			<< " requires --sensornum>=" << injectSensor + 1 << "\n";
		return -1;
	}
	/* External injection uses DequeueBuffer, which is unavailable in direct
	 * mode. Keep the macro-controlled path deterministic on every boot. */
	if (gconf_direct_mode != 0) {
		env << "frame inject requires --dm=0; forcing direct_mode=0\n";
		gconf_direct_mode = 0;
	}
#endif
	return 1;
}

int option_save_buf(int fd, void *virAddr, uint32_t size)
{
	int writecnt = 0;

	writecnt = write(fd, virAddr, size);
	if (writecnt != (int)size) {
		printf("write(fd=%d, virAddr=%x, size=%x) failed:%s\n", fd, (unsigned int)virAddr, size, strerror(errno));
		return -1;
	}

	return 0;
}
