/*
 * Ingenic IMP RTSPServer MAIN.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <BasicUsageEnvironment.hh>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <sys/prctl.h>
#include <imp/imp_log.h>
#include "Options.hh"
#include "option.h"
#include "H264VideoServerMediaSubsession.hh"
#include "H265VideoServerMediaSubsession.hh"
#include "GenericMediaServer.hh"  // °üº¬ServerMediaSessionIterator¶¨Òå
#include "VideoInput.hh"

#include "AudioServerMediaSubsession.hh"
#include "AudioInput.hh"
#include "rtspserver.h"

#ifdef WEB_SERVER
extern "C" {
	int webserver_init();
}
#endif

extern bool gconf_audio;

static bool audioEnabled(void) {
#ifdef ENABLE_MERT_AEC
    return true;
#else
    return gconf_audio;
#endif
}

#define BR_AT_1M 2000000 //1Mbps at 1M pixel
static inline unsigned calc_bit_rate(int width, int height)
{
	/* Keep the multiplication in 64 bits: 4K width overflows a 32-bit int
	 * before the scale-down and produces an invalid SDP b=AS value. */
	unsigned long long pixels;
	unsigned long long bitrate;
	if (width <= 0 || height <= 0)
		return 0;
	pixels = (unsigned long long)(unsigned int)width *
		(unsigned long long)(unsigned int)height;
	bitrate = (unsigned long long)BR_AT_1M * pixels / (1280ULL * 720ULL);
	if (bitrate > 0xffffffffULL)
		return 0xffffffffU;
	return (unsigned)bitrate;
}

UsageEnvironment* env;
AudioInput* audioInput = NULL;
RTSPServer* rtspServer = NULL;
VideoInput* videoInput0 = NULL;
ServerMediaSession* sms_main0 =NULL;
VideoInput* videoInput1 = NULL;
ServerMediaSession* sms_second1 =NULL;
VideoInput* videoInput3 = NULL;
ServerMediaSession* sms_main3 =NULL;
VideoInput* videoInput4 = NULL;
ServerMediaSession* sms_second4 =NULL;
VideoInput* videoInput6 = NULL;
ServerMediaSession* sms_main6 =NULL;
VideoInput* videoInput7 = NULL;
ServerMediaSession* sms_second7 =NULL;
VideoInput* videoInput9 = NULL;
ServerMediaSession* sms_main9 =NULL;
VideoInput* videoInput10 = NULL;
ServerMediaSession* sms_second10 =NULL;

void delete_allsubsession();
void rtsp_proc();


static void releaseSession(RTSPServer*& rtspServer, ServerMediaSession*& sms, const char* sessionName) {
    if (sms != NULL && rtspServer != NULL) {

        rtspServer->deleteServerMediaSession(sms);

        Medium::close(sms);
        sms = NULL;
        printf("Released session: %s\n", sessionName);
    }
}


static void releaseVideoInput(VideoInput*& input, const char* inputName) {
    if (input != NULL) {
        Medium::close(input);
        input = NULL;
        printf("Released video input: %s\n", inputName);
    }
}

void delete_allsubsession() {


    if (audioInput != NULL) {
        Medium::close(audioInput);
        audioInput = NULL;
    }


    releaseSession(rtspServer, sms_main0, "sensor0/main");
    releaseSession(rtspServer, sms_second1, "sensor0/second");

    if (gconf_sensor_num > 1) {
        releaseSession(rtspServer, sms_main3, "sensor1/main");
        releaseSession(rtspServer, sms_second4, "sensor1/second");
    }

    if (gconf_sensor_num > 2) {
        releaseSession(rtspServer, sms_main6, "sensor2/main");
        releaseSession(rtspServer, sms_second7, "sensor2/second");
    }

    if (gconf_sensor_num > 3) {
        releaseSession(rtspServer, sms_main9, "sensor3/main");
        releaseSession(rtspServer, sms_second10, "sensor3/second");
    }


    releaseVideoInput(videoInput0, "videoInput0");
    releaseVideoInput(videoInput1, "videoInput1");

    if (gconf_sensor_num > 1) {
        releaseVideoInput(videoInput3, "videoInput3");
        releaseVideoInput(videoInput4, "videoInput4");
    }

    if (gconf_sensor_num > 2) {
        releaseVideoInput(videoInput6, "videoInput6");
        releaseVideoInput(videoInput7, "videoInput7");
    }

    if (gconf_sensor_num > 3) {
        releaseVideoInput(videoInput9, "videoInput9");
        releaseVideoInput(videoInput10, "videoInput10");
    }


#if 0
    if (rtspServer != NULL) {

		Medium::close(rtspServer);
		rtspServer = NULL;
		printf("Released RTSP server\n");
    }
#endif	
	
    sleep(1);
}


void rtsp_proc()
{
    if (audioEnabled()) {
        audioInput = AudioInput::createNew(*env, 0);
        if (audioInput == NULL) {
            *env << "Audio Input init failed\n";
            exit(1);
        }
    }


    videoInput0 = VideoInput::createNew(*env, 0, gconf_Main_PayLoad);
	if (videoInput0 == NULL) {
		IMP_LOG_ERR("RTSPServer", "[%d] videoInput0 createNew failed chn=0 payload=%d\n", __LINE__, gconf_Main_PayLoad);
		*env << "Video Input init failed (videoInput0 chn=0)\n";
		exit(1);
	}

	sms_main0 =
		ServerMediaSession::createNew(*env, "sensor0/main", NULL, streamDescription, False);


	if (audioEnabled()) {
        sms_main0->addSubsession(AudioServerMediaSubsession::createNew(sms_main0->envir(), *audioInput, audioSamplingFrequency_t*2));
    }

    if ((gconf_Main_PayLoad) == PT_H264) {
        sms_main0->addSubsession(H264VideoServerMediaSubsession::createNew(sms_main0->envir(), *videoInput0, calc_bit_rate(gconf_Main_VideoWidth, gconf_Main_VideoHeight)));
    } else {
        sms_main0->addSubsession(H265VideoServerMediaSubsession::createNew(sms_main0->envir(), *videoInput0, calc_bit_rate(gconf_Main_VideoWidth, gconf_Main_VideoHeight)));
    }

	rtspServer->addServerMediaSession(sms_main0);
	char *url = rtspServer->rtspURL(sms_main0);
	*env << "Play this video stream using the URL:\n\t" << url << "\n";
	delete[] url;

#ifdef SEC_STREAM
	videoInput1 = VideoInput::createNew(*env, 1, gconf_Second_PayLoad);
	if (videoInput1 == NULL) {
		IMP_LOG_ERR("RTSPServer", "[%d] videoInput1 createNew failed chn=1 payload=%d\n", __LINE__, gconf_Second_PayLoad);
		*env << "Video Input init failed (videoInput1 chn=1)\n";
		exit(1);
	}

    sms_second1 =
		ServerMediaSession::createNew(*env, "sensor0/second", NULL, streamDescription, False);

    if ((gconf_Second_PayLoad) == PT_H264) {
        sms_second1->addSubsession(H264VideoServerMediaSubsession::createNew(sms_second1->envir(), *videoInput1, calc_bit_rate(gconf_Second_VideoWidth, gconf_Second_VideoHeight)));
    } else {
        sms_second1->addSubsession(H265VideoServerMediaSubsession::createNew(sms_second1->envir(), *videoInput1, calc_bit_rate(gconf_Second_VideoWidth, gconf_Second_VideoHeight)));
    }

	rtspServer->addServerMediaSession(sms_second1);
	url = rtspServer->rtspURL(sms_second1);
	*env << "Play this video stream using the URL:\n\t" << url << "\n";
	delete[] url;
#endif

	if (gconf_sensor_num > 1) {
		videoInput3 = VideoInput::createNew(*env, 3, gconf_Sec_Main_PayLoad);
		if (videoInput3 == NULL) {
			IMP_LOG_ERR("RTSPServer", "[%d] videoInput3 createNew failed chn=3 payload=%d\n", __LINE__, gconf_Sec_Main_PayLoad);
			*env << "Video Input init failed (videoInput3 chn=3)\n";
			exit(1);
		}

		sms_main3 =
			ServerMediaSession::createNew(*env, "sensor1/main", NULL, streamDescription, False);

		if ((gconf_Sec_Main_PayLoad) == PT_H264) {
			sms_main3->addSubsession(H264VideoServerMediaSubsession::createNew(sms_main3->envir(), *videoInput3, calc_bit_rate(gconf_Sec_Main_VideoWidth, gconf_Sec_Main_VideoHeight)));
		} else {
			sms_main3->addSubsession(H265VideoServerMediaSubsession::createNew(sms_main3->envir(), *videoInput3, calc_bit_rate(gconf_Sec_Main_VideoWidth, gconf_Sec_Main_VideoHeight)));
		}

		rtspServer->addServerMediaSession(sms_main3);
		url = rtspServer->rtspURL(sms_main3);
		*env << "Play this video stream using the URL:\n\t" << url << "\n";
		delete[] url;
#ifdef SEC_STREAM
	videoInput4 = VideoInput::createNew(*env, 4, gconf_Sec_Second_PayLoad);
	if (videoInput4 == NULL) {
		IMP_LOG_ERR("RTSPServer", "[%d] videoInput4 createNew failed chn=4 payload=%d\n", __LINE__, gconf_Sec_Second_PayLoad);
		*env << "Video Input init failed (videoInput4 chn=4)\n";
		exit(1);
	}

	 sms_second4 =
		ServerMediaSession::createNew(*env, "sensor1/second", NULL, streamDescription, False);

    if ((gconf_Sec_Second_PayLoad) == PT_H264) {
        sms_second4->addSubsession(H264VideoServerMediaSubsession::createNew(sms_second4->envir(), *videoInput4, calc_bit_rate(gconf_Sec_Second_VideoWidth, gconf_Sec_Second_VideoHeight)));
    } else {
        sms_second4->addSubsession(H265VideoServerMediaSubsession::createNew(sms_second4->envir(), *videoInput4, calc_bit_rate(gconf_Sec_Second_VideoWidth, gconf_Sec_Second_VideoHeight)));
    }

	rtspServer->addServerMediaSession(sms_second4);
	url = rtspServer->rtspURL(sms_second4);
	*env << "Play this video stream using the URL:\n\t" << url << "\n";
	delete[] url;
#endif
	}

	if (gconf_sensor_num > 2) {
		videoInput6 = VideoInput::createNew(*env, 6, gconf_Thr_Main_PayLoad);
		if (videoInput6 == NULL) {
			IMP_LOG_ERR("RTSPServer", "[%d] videoInput6 createNew failed chn=6 payload=%d\n", __LINE__, gconf_Thr_Main_PayLoad);
			*env << "Video Input init failed (videoInput6 chn=6)\n";
			exit(1);
		}

		 sms_main6 =
			ServerMediaSession::createNew(*env, "sensor2/main", NULL, streamDescription, False);

		if ((gconf_Thr_Main_PayLoad) == PT_H264) {
			sms_main6->addSubsession(H264VideoServerMediaSubsession::createNew(sms_main6->envir(), *videoInput6, calc_bit_rate(gconf_Thr_Main_VideoWidth, gconf_Thr_Main_VideoHeight)));
		} else {
			sms_main6->addSubsession(H265VideoServerMediaSubsession::createNew(sms_main6->envir(), *videoInput6, calc_bit_rate(gconf_Thr_Main_VideoWidth, gconf_Thr_Main_VideoHeight)));
		}

		rtspServer->addServerMediaSession(sms_main6);
		url = rtspServer->rtspURL(sms_main6);
		*env << "Play this video stream using the URL:\n\t" << url << "\n";
		delete[] url;
#ifdef SEC_STREAM
	videoInput7 = VideoInput::createNew(*env, 7, gconf_Thr_Second_PayLoad);
	if (videoInput7 == NULL) {
		IMP_LOG_ERR("RTSPServer", "[%d] videoInput7 createNew failed chn=7 payload=%d\n", __LINE__, gconf_Thr_Second_PayLoad);
		*env << "Video Input init failed (videoInput7 chn=7)\n";
		exit(1);
	}

	 sms_second7 =
		ServerMediaSession::createNew(*env, "sensor2/second", NULL, streamDescription, False);

    if ((gconf_Thr_Second_PayLoad) == PT_H264) {
        sms_second7->addSubsession(H264VideoServerMediaSubsession::createNew(sms_second7->envir(), *videoInput7, calc_bit_rate(gconf_Thr_Second_VideoWidth, gconf_Thr_Second_VideoHeight)));
    } else {
        sms_second7->addSubsession(H265VideoServerMediaSubsession::createNew(sms_second7->envir(), *videoInput7, calc_bit_rate(gconf_Thr_Second_VideoWidth, gconf_Thr_Second_VideoHeight)));
    }

	rtspServer->addServerMediaSession(sms_second7);
	url = rtspServer->rtspURL(sms_second7);
	*env << "Play this video stream using the URL:\n\t" << url << "\n";
	delete[] url;
#endif
	}

	if (gconf_sensor_num > 3) {
		 videoInput9 = VideoInput::createNew(*env, 9, gconf_Fou_Main_PayLoad);
		if (videoInput9 == NULL) {
			IMP_LOG_ERR("RTSPServer", "[%d] videoInput9 createNew failed chn=9 payload=%d\n", __LINE__, gconf_Fou_Main_PayLoad);
			*env << "Video Input init failed (videoInput9 chn=9)\n";
			exit(1);
		}

        sms_main9 =
			ServerMediaSession::createNew(*env, "sensor3/main", NULL, streamDescription, False);

		if ((gconf_Fou_Main_PayLoad) == PT_H264) {
			sms_main9->addSubsession(H264VideoServerMediaSubsession::createNew(sms_main9->envir(), *videoInput9, calc_bit_rate(gconf_Fou_Main_VideoWidth, gconf_Fou_Main_VideoHeight)));
		} else {
			sms_main9->addSubsession(H265VideoServerMediaSubsession::createNew(sms_main9->envir(), *videoInput9, calc_bit_rate(gconf_Fou_Main_VideoWidth, gconf_Fou_Main_VideoHeight)));
		}

		rtspServer->addServerMediaSession(sms_main9);
		url = rtspServer->rtspURL(sms_main9);
		*env << "Play this video stream using the URL:\n\t" << url << "\n";
		delete[] url;
#ifdef SEC_STREAM
	videoInput10 = VideoInput::createNew(*env, 10, gconf_Fou_Second_PayLoad);
	if (videoInput10 == NULL) {
		IMP_LOG_ERR("RTSPServer", "[%d] videoInput10 createNew failed chn=10 payload=%d\n", __LINE__, gconf_Fou_Second_PayLoad);
		*env << "Video Input init failed (videoInput10 chn=10)\n";
		exit(1);
	}

	sms_second10 =
		ServerMediaSession::createNew(*env, "sensor3/second", NULL, streamDescription, False);

    if ((gconf_Fou_Second_PayLoad) == PT_H264) {
        sms_second10->addSubsession(H264VideoServerMediaSubsession::createNew(sms_second10->envir(), *videoInput10, calc_bit_rate(gconf_Fou_Second_VideoWidth, gconf_Fou_Second_VideoHeight)));
    } else {
        sms_second10->addSubsession(H265VideoServerMediaSubsession::createNew(sms_second10->envir(), *videoInput10, calc_bit_rate(gconf_Fou_Second_VideoWidth, gconf_Fou_Second_VideoHeight)));
    }

	rtspServer->addServerMediaSession(sms_second10);
	url = rtspServer->rtspURL(sms_second10);
	*env << "Play this video stream using the URL:\n\t" << url << "\n";
	delete[] url;
#endif
	}

}

int main(int argc, char** argv) {
	// Begin by setting up our usage environment:
	TaskScheduler* scheduler = BasicTaskScheduler::createNew(100);
	//UsageEnvironment* env = BasicUsageEnvironment::createNew(*scheduler);
	 env = BasicUsageEnvironment::createNew(*scheduler);

	// Print an introduction message:
	printf("carrier-server Version:%s-%s built: %s %s\n",
			CONFIG_SDK_VERSION, CONFIG_CARRIER_GIT_VERSION, __DATE__, __TIME__);
	*env << "sample-RTSPServer: An RTSP server for Ingenic libimp\n";
	*env << "Built using \"LIVE555 Streaming Media\": <http://www.live555.com/liveMedia/>\n";
	*env << "Built time: " << __DATE__ << ", " <<__TIME__ << "\n";

	int argsResult = checkArgs(*env, argc, argv);
	if (argsResult <= 0) {
		/* --help/-? and malformed options must not initialize the media stack. */
		env->reclaim();
		delete scheduler;
		return argsResult < 0 ? 1 : 0;
	}
	*env << "\nArgument print:\n";
    if ((gconf_Main_PayLoad) == PT_H264) {
        *env << "    " << "Main EncType = h264 = " << gconf_Main_PayLoad << "\n";
    } else {
        *env << "    " << "Main EncType = h265 = " << gconf_Main_PayLoad << "\n";
	}
#ifdef SEC_STREAM
    if ((gconf_Second_PayLoad) == PT_H264) {
        *env << "    " << "Second EncType = h264 = " << gconf_Second_PayLoad << "\n";
    } else {
        *env << "    " << "Second EncType = h265 = " << gconf_Second_PayLoad << "\n";
	}
#endif
	if (gconf_sensor_num > 1) {
		if ((gconf_Sec_Main_PayLoad) == PT_H264) {
			*env << "    " << "Sec Main EncType = h264 = " << gconf_Sec_Main_PayLoad << "\n";
		} else {
			*env << "    " << "Sec Main EncType = h265 = " << gconf_Sec_Main_PayLoad << "\n";
		}
#ifdef SEC_STREAM
		if ((gconf_Sec_Second_PayLoad) == PT_H264) {
			*env << "    " << "Sec Second EncType = h264 = " << gconf_Sec_Second_PayLoad << "\n";
		} else {
			*env << "    " << "Sec Second EncType = h265 = " << gconf_Sec_Second_PayLoad << "\n";
		}
#endif
	}
	if (gconf_sensor_num > 2) {
		if ((gconf_Thr_Main_PayLoad) == PT_H264) {
			*env << "    " << "Thr Main EncType = h264 = " << gconf_Thr_Main_PayLoad << "\n";
		} else {
			*env << "    " << "Thr Main EncType = h265 = " << gconf_Thr_Main_PayLoad << "\n";
		}
#ifdef SEC_STREAM
		if ((gconf_Thr_Second_PayLoad) == PT_H264) {
			*env << "    " << "Thr Second EncType = h264 = " << gconf_Thr_Second_PayLoad << "\n";
		} else {
			*env << "    " << "Thr Second EncType = h265 = " << gconf_Thr_Second_PayLoad << "\n";
		}
#endif
	}
	if (gconf_sensor_num > 3) {
		if ((gconf_Fou_Main_PayLoad) == PT_H264) {
			*env << "    " << "Fou Main EncType = h264 = " << gconf_Fou_Main_PayLoad << "\n";
		} else {
			*env << "    " << "Fou Main EncType = h265 = " << gconf_Fou_Main_PayLoad << "\n";
		}
#ifdef SEC_STREAM
		if ((gconf_Fou_Second_PayLoad) == PT_H264) {
			*env << "    " << "Fou Second EncType = h264 = " << gconf_Fou_Second_PayLoad << "\n";
		} else {
			*env << "    " << "Fou Second EncType = h265 = " << gconf_Fou_Second_PayLoad << "\n";
		}
#endif
	}
	*env << "    " << "Main VideoWidth = " << gconf_Main_VideoWidth << "\n";
	*env << "    " << "Main VideoHeight = " << gconf_Main_VideoHeight << "\n";
#ifdef SEC_STREAM
	*env << "    " << "Second VideoWidth = " << gconf_Second_VideoWidth << "\n";
	*env << "    " << "Second VideoHeight = " << gconf_Second_VideoHeight << "\n";
#endif
	if (gconf_sensor_num > 1) {
		*env << "    " << "Sec Main VideoWidth = " << gconf_Sec_Main_VideoWidth << "\n";
		*env << "    " << "Sec Main VideoHeight = " << gconf_Sec_Main_VideoHeight << "\n";
#ifdef SEC_STREAM
		*env << "    " << "Sec Second VideoWidth = " << gconf_Sec_Second_VideoWidth << "\n";
		*env << "    " << "Sec Second VideoHeight = " << gconf_Sec_Second_VideoHeight << "\n";
#endif
	}
	if (gconf_sensor_num > 2) {
		*env << "    " << "Thr Main VideoWidth = " << gconf_Thr_Main_VideoWidth << "\n";
		*env << "    " << "Thr Main VideoHeight = " << gconf_Thr_Main_VideoHeight << "\n";
#ifdef SEC_STREAM
		*env << "    " << "Thr Second VideoWidth = " << gconf_Thr_Second_VideoWidth << "\n";
		*env << "    " << "Thr Second VideoHeight = " << gconf_Thr_Second_VideoHeight << "\n";
#endif
	}
	if (gconf_sensor_num > 3) {
		*env << "    " << "Fou Main VideoWidth = " << gconf_Fou_Main_VideoWidth << "\n";
		*env << "    " << "Fou Main VideoHeight = " << gconf_Fou_Main_VideoHeight << "\n";
#ifdef SEC_STREAM
		*env << "    " << "Fou Second VideoWidth = " << gconf_Fou_Second_VideoWidth << "\n";
		*env << "    " << "Fou Second VideoHeight = " << gconf_Fou_Second_VideoHeight << "\n";
#endif
	}
	*env << "    " << "Main FPSNum = " << gconf_FPS_Num << "\n";
	*env << "    " << "Main FPSDen = " << gconf_FPS_Den << "\n";
	if (gconf_sensor_num > 1) {
		*env << "    " << "Sec FPSNum = " << gconf_Sec_FPS_Num << "\n";
		*env << "    " << "Sec FPSDen = " << gconf_FPS_Den << "\n";
	}
	if (gconf_sensor_num > 2) {
		*env << "    " << "Thr FPSNum = " << gconf_Thr_FPS_Num << "\n";
		*env << "    " << "Thr FPSDen = " << gconf_FPS_Den << "\n";
	}
	if (gconf_sensor_num > 3) {
		*env << "    " << "Fou FPSNum = " << gconf_Fou_FPS_Num << "\n";
		*env << "    " << "Fou FPSDen = " << gconf_FPS_Den << "\n";
	}
	*env << "    " << "Audio = " << audioEnabled() << "\n";

	const char *RCMethod;
	if (gconf_defRC == ENC_RC_MODE_VBR)
		RCMethod = "VBR";
	else if (gconf_defRC == ENC_RC_MODE_CBR)
		RCMethod = "CBR";
	else if (gconf_defRC == ENC_RC_MODE_FIXQP)
		RCMethod = "FixQP";
	else if (gconf_defRC == ENC_RC_MODE_SMART)
		RCMethod = "SMART";
	else if (gconf_defRC == ENC_RC_MODE_INV)
		RCMethod = "INV";
	else
		RCMethod = "Unknow";
	*env << "    " << "RC = " << RCMethod << "\n";
	*env << "    " << "cli = " << gconf_cli << "\n";

	/* Keep a short command reference in the normal startup log. The complete
	 * descriptions and executable examples are available through the runtime
	 * CLI `help` command. */
	#ifdef CARRIER_ENABLE_CLI
	*env << "\nFunction usage (enter help at runtime for full descriptions and examples):\n";
	*env << "\tshowtimestamp/notimestamp [all channels]\n";
	*env << "\tshowfps/nofps [all channels]\n";
	*env << "\tshowbitrate/nobitrate [all channels]\n";
	*env << "\tshowtimestamp:<chn>, notimestamp:<chn>\n";
	*env << "\tshowfps:<chn>, nofps:<chn>\n";
	*env << "\tshowbitrate:<chn>, nobitrate:<chn> (chn 0-11)\n";
	*env << "\tsetfps0/1/2/3:<num>x<den>\n";
	*env << "\tsnap (JPEG only when explicitly enabled)\n";
	*env << "\tencoderparamset (apply /tmp/encoderparam.conf)\n";
	#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	*env << "\tInject source/encoder: CHN" << CARRIER_FRAME_INJECT_SOURCE_CHANNEL << "\n";
	*env << "\tinjectsave:on|off injectpath:<dir> injectcnt:<n> injectstatus\n";
	#endif
	*env << "\thelp/exit\n";
	#else
	*env << "\nFunction usage: CLI disabled in this build (enable CARRIER_ENABLE_CLI to use it)\n";
	#endif

	*env << "Initializing...\n";
    	// Create the RTSP server:
	// Normal case: Streaming from a built-in RTSP server:
	rtspServer = RTSPServer::createNew(*env, rtspServerPortNum, authDB);
	if (rtspServer == NULL) {
		*env << "Failed to create RTSP server: " << env->getResultMsg() << "\n";
		exit(1);
	}

    rtsp_proc();
	*env << "...done initializing\n";
#ifdef WEB_SERVER

	if (0 == webserver_init()) {
		*env << "Web Server Start Success\n";
	} else {
		*env << "Web Server Start failed\n";
	}
#endif

	// Live555 事件循环运行在当前线程：设置线程名和 SCHED_RR 优先级。
	prctl(PR_SET_NAME, (unsigned long)"live555-main");
	struct sched_param live555Sched;
	memset(&live555Sched, 0, sizeof(live555Sched));
	live555Sched.sched_priority = 90;
	if (pthread_setschedparam(pthread_self(), SCHED_RR, &live555Sched) != 0) {
		*env << "live555 main thread: cannot set SCHED_RR priority 90\n";
	}

	// Begin the LIVE555 event loop:
	env->taskScheduler().doEventLoop(); // does not return

	return 0; //only to prevent compiler warning
}
