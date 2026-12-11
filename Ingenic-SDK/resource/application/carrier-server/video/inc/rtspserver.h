// video/inc/rtsp_c_api.h
#ifndef RTSP_C_API_H
#define RTSP_C_API_H

#ifdef __cplusplus
extern "C" {
    #endif

    // 声明需要被C调用的C++函数
    void delete_allsubsession(void);
    void rtsp_proc(void);
    void ivs_init(void);
    #ifdef __cplusplus
}
#endif

#endif


