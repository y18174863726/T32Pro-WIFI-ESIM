

#ifndef _OPTIONS_H
#define _OPTIONS_H

extern int gconf_sensor_num;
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

extern int ivsfps; // webserver 统计算法帧率
extern int isivs; // webserver 统计算法帧率
//extern void ivs_init();

extern int sdk_is_init;

#endif
