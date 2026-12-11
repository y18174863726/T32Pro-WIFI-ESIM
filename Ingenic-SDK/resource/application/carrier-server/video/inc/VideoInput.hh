/*
 * Ingenic IMP RTSPServer VideoInput.hh
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#ifndef __VIDEOINPUT_HH__
#define __VIDEOINPUT_HH__

using namespace std;

#include <list>

#include <pthread.h>
#include <MediaSink.hh>
#include <semaphore.h>
#include <imp/imp_osd.h>
//#include <imp/imp_ivs.h>
//#include <ivs/ivs_common.h>
#include <imp/imp_encoder.h>
//#include <ivs/ivs_interface.h>
//#include <algo/algo_isave.h>

/* Encoder stream ids use main/secondary channels only.  CHN2/5/8/11 remain
 * FrameSource-only third outputs and are intentionally absent from RTSP. */
#ifndef MAX_STREAM_CNT
#define MAX_STREAM_CNT		12
#endif
#define MAX_IVS_OSD_REGION			25		/* 20 line and rect */
#define MAX_LINE_NUN			5
#define MAX_POINT_NUN			5
#define MAX_PERM_NUM			8
#define IVS_INGENIC_END			31

/* move is one switch */
#define MOVE_IVS_SWITCH	1
#define MOVE_ROI_SWITCH	2
#define MOVE_SDC_SWITCH	4
#define MOVE_ISV_SWITCH	8

class VideoInput: public Medium {
public:
  // Live555 逐包取流的返回结果。
  enum StreamPacketResult {
    STREAM_PACKET_OK = 0,
    STREAM_PACKET_ERROR = -1,
    STREAM_PACKET_TOO_LARGE = -2,
  };

  static VideoInput* createNew(UsageEnvironment& env, int streamNum, IMPPayloadType profile);
  FramedSource* videoSource();
  static void clear_line(void);
  static int insert_line(int x0, int y0, int x1, int y1);
  static int remove_line(int x0, int y0, int x1, int y1);

  // dispatcher 线程回调调用：从编码通道获取一帧并持有，不复制到私有内存。
  // eventfd 只负责唤醒；取帧前仍需走 SDK 规定的 PollingStream ->
  // GetStream 顺序。
  int pollingStream(unsigned timeoutMsec);
  int acquireStreamFrame();
  // Live555 事件线程调用：从持有帧中取出一个 NAL；最后一包后自动 ReleaseStream()。
  int getStreamPacket(void* to, unsigned int* len,
                      struct timeval* timestamp, unsigned fMaxSize);
  // 停止、暂停或丢帧时释放当前持有的 SDK 帧。
  void releaseStreamFrame();
  // 判断当前持有的帧是否为关键帧。
  bool heldStreamIsKeyFrame() const;
  // 是否正持有一帧 SDK 码流。
  bool hasHeldStreamFrame() const { return streamFrameHeld; }
  int getStreamFd() const;
  int requestKeyFrame(void);
  int streamOn(void);
  int streamOff(void);
  int changeRcModeThread1();
  int ivsProcess1(void);
  static void *osdUpdateThread(void *p);
  static int SetResolution(int w, int h);
  static int setFrameSourceFormat(char *path, uint32_t format);

public:
#ifdef CARRIER_ENABLE_CLI
  static pthread_t cmdTid;
#endif
  static pthread_t ispTuneTid;
  static Boolean fOsdAvailable;
  static Boolean fIVSAvailable;
  static Boolean fISVAvailable;
  static Boolean fpsIsOn[MAX_STREAM_CNT];
  static Boolean fontIsOn[MAX_STREAM_CNT];
  static Boolean coverIsOn[MAX_STREAM_CNT];
  static Boolean picIsOn[MAX_STREAM_CNT];
  static Boolean ivsIsOn[IVS_INGENIC_END];
  static int bUseMixFigure;
  static Boolean IsOn3d[MAX_STREAM_CNT];
  static int permPoint[MAX_PERM_NUM];
  static int permLastTime;
  static uint32_t moveIvsOnBitmap;
  static Boolean roiIsOn;
  static Boolean sdcIsOn;
  static Boolean isvIsOn;

  static double gFps[MAX_STREAM_CNT];
  static double gBitRate[MAX_STREAM_CNT];
  //static list<IVSRect> line;

  static IMPRgnHandle ivsRgnHandler[MAX_IVS_OSD_REGION];
  static int ivsRgnindex;
  static int ivsRgnThreadRefCnt;
  static int ivsOsd0StartCnt;
  FramedSource* fVideoSource;
  static Boolean isvIsStart;
  static int	  isvfd;
//  static ALGOISave *isave_handler;
  static Boolean b_dynamic_mode;

  static IMPCell secondLastPrev;
  static void *fisheye_handle;

private:
  VideoInput(UsageEnvironment& env, int streamNum = 0, IMPPayloadType profile = PT_H265);
  virtual ~VideoInput();
  static bool initialize(UsageEnvironment& env);
  static bool deinitialize(UsageEnvironment& env);
#ifdef CARRIER_ENABLE_CLI
  static void *cmdListenThread(void *p);
#endif
  static void *ispAutoTuningThread(void *p);

private:
  static Boolean fHaveInitialized;
  static Boolean fHavedeInitialized;
  Boolean fpsIsStart;
  Boolean roiIsStart;
  Boolean sdcIsStart;
  Boolean ivsIsStart[IVS_INGENIC_END];
  IMPRect ivsResultBuf[IVS_INGENIC_END][64];
  IMPRect ivsFigureResultBuf[64];
  int	  ivsFigureResultID[64];
  int	  ivsFigureResultScore[64];
  int	  ivsFigureResultBufIndex;
  IMPRect ivsFaceResultBuf[64];
  int	  ivsFaceResultID[64];
  int	  ivsFaceResultScore[64];
  int	  ivsFaceResultBufIndex;
  unsigned int nrFrmFps;
  unsigned int totalLenFps;
  uint64_t startTimeFps;
  int streamNum;
  pthread_t changRcMOdeTid;
  pthread_t ivsTid;
  int orgfrmRate;
  Boolean hasSkipFrame;
  uint32_t curPackIndex;
  IMPEncoderStream bitStream;
  bool streamFrameHeld;
	// Timestamp of the currently held encoded frame, in microseconds. All NAL
	// units belonging to one frame must use the same presentation timestamp.
	int64_t streamFrameTimestamp;
	// Last timestamp handed to Live555, used to protect against encoder clock
	// regressions and duplicate timestamps across frames.
	int64_t lastStreamTimestamp;
	// IMP encoder timestamps are relative to device boot, while Live555 RTCP
	// uses wall-clock time. This offset is refreshed after a CLOCK_REALTIME
	// step so a post-boot NTP correction cannot leave RTP anchored in 1970.
	int64_t streamTimestampOffsetUs;
	bool streamTimestampOffsetReady;
  IMPPayloadType payLoad;

  void updateStreamStats(unsigned int streamLen, bool completeFrame);
};

#endif
