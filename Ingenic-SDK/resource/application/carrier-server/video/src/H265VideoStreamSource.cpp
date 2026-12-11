/*
 * Ingenic IMP RTSPServer H265VideoStreamSource
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <errno.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Options.hh"
#include "H265VideoStreamSource.hh"

extern int pause_stream;

H265VideoStreamSource*
H265VideoStreamSource::createNew(UsageEnvironment& env, VideoInput& input)
{
	return new H265VideoStreamSource(env, input);
}

H265VideoStreamSource::H265VideoStreamSource(UsageEnvironment& env, VideoInput& input)
	: FramedSource(env), eventTriggerId(0), fInput(input),
	  fEncoderFd(-1), fConsumerWaiting(false), fDropUntilKeyFrame(true),
	  fGettingFrames(false), fStreamOnOk(false), fRegistered(false),
	  fPendingStartSdk(false) {
	memset(&fLastIdrReq, 0, sizeof(fLastIdrReq));
	pthread_mutex_init(&frameLock, NULL);

	/* 下面三处失败旧实现都是 abort()：一次会话建立失败就把整个进程带走
	 * （现场表现为 carrier-server 运行中退出、且退出点没有任何日志）。
	 * 现在只把本次会话标记为不可用，由 VideoInput::videoSource() 返回 NULL，
	 * live555 正常拒掉这次 SETUP，其他会话照常服务。 */
	eventTriggerId = envir().taskScheduler().createEventTrigger(incomingDataHandler);
	if (eventTriggerId == 0) {
		envir() << "H265 createEventTrigger failed (all event triggers in use), "
			   "reject this session\n";
		return;
	}

	if (fInput.streamOn() != 0) {
		envir() << "H265 streamOn failed, reject this session\n";
		return;
	}
	fStreamOnOk = true;
	// 把编码通道 FD 注册到全局调度器，由 dispatcher 线程直接取流。
	fEncoderFd = fInput.getStreamFd();
	if (fEncoderFd < 0 || !EncoderFdDispatcher::instance().addHandler(this)) {
		envir() << "H265 encoder FD dispatcher registration failed, reject this session\n";
		return;
	}
	fRegistered = true;
}

H265VideoStreamSource::~H265VideoStreamSource() {
	/* 只有真正可用的会话才动 SDK 状态：注册失败就退出的会话不去 StopRecvPic
	 * （避免误关正在被其他会话使用的编码/帧源通道）。 */
	if (fRegistered) {
		EncoderFdDispatcher::instance().removeHandler(this);
	}

	// 释放可能仍持有的 SDK 帧，避免 ReleaseStream 悬挂。
	pthread_mutex_lock(&frameLock);
	fGettingFrames = false;
	fInput.releaseStreamFrame();
	pthread_mutex_unlock(&frameLock);

	if (eventTriggerId != 0) {
		envir().taskScheduler().deleteEventTrigger(eventTriggerId);
		eventTriggerId = 0;
	}
	pthread_mutex_destroy(&frameLock);
	/* 回收条件必须是"通道是否真的起过"（fStreamOnOk），不能是 fRegistered：
	 * ② streamOn 成功、③ dispatcher 注册失败的会话，通道已经 StartRecvPic 起来、
	 * 算法侧为本次会话申请的缓冲也已存在；若这里按 fRegistered 跳过 streamOff，
	 * 这些资源就没有任何人回收（旧实现这条路是 abort() 整个进程退出，由进程退出
	 * 兜底回收；改成"拒绝本次 SETUP、进程继续"后兜底消失，就成了长期占用）。
	 * 同一条通道实测是每次会话各做一次 streamOn/streamOff，按 fStreamOnOk 回收
	 * 不会误关其他会话的通道。 */
	if (fStreamOnOk) {
		fInput.streamOff();
	}
	fInput.fVideoSource = NULL;
}

void H265VideoStreamSource::prepareForClientStart() {
	pthread_mutex_lock(&frameLock);
	fDropUntilKeyFrame = true;
	/* reuseFirstSource can keep a frame from the previous client in flight;
	 * 起播要先丢掉它再请求 IDR，否则会有 P 帧跨过重启点。
	 * 但 releaseStreamFrame/requestKeyFrame 都是 SDK 调用，而**本函数由 live555
	 * 在客户端 PLAY 时调用（RTSP 主循环线程）**：SDK 侧一旦被卡住，就会把主循环
	 * 连同 accept() 一起堵死（现场：监听队列积压 21、CLOSE_WAIT 堆积、全部拉不出流）。
	 * 因此这里只置位，真正的 SDK 调用交给 dispatcher 线程在下一个 FD 回调里做。 */
	fPendingStartSdk = true;
	gettimeofday(&fLastIdrReq, NULL);   /* 起播这次请求算入节流窗口 */
	if (fGettingFrames)
		EncoderFdDispatcher::instance().rearm(this);
	pthread_mutex_unlock(&frameLock);
}

void H265VideoStreamSource::encoderFdReady() {
	// dispatcher 线程回调：在 frameLock 内非阻塞取一帧并发布。
	pthread_mutex_lock(&frameLock);
	if (fPendingStartSdk) {
		/* 起播准备的 SDK 调用（只允许在 dispatcher 线程里做）：先释放上一个
		 * 客户端残留的帧，再请求 IDR，保证新客户端从关键帧开始。 */
		fPendingStartSdk = false;
		fInput.releaseStreamFrame();
		(void)fInput.requestKeyFrame();
		gettimeofday(&fLastIdrReq, NULL);
	}
	if (pause_stream || !fGettingFrames) {
		/* 停止/暂停时若手里还持着帧，就地释放。
		 * 本函数运行在 dispatcher 线程，**不在 live555 线程里做 SDK 调用**：
		 * ReleaseStream 之类的 SDK 调用在 SDK 侧被卡住时会长时间不返回，若放在
		 * live555 线程（doStopGettingFrames 由会话拆除触发）会把 RTSP 主循环连同
		 * accept() 一起堵死 —— 现场表现就是监听队列积压、CLOSE_WAIT 堆积、所有
		 * 客户端都拉不出流。见 doStopGettingFrames 里的同源注释。 */
		if (fInput.hasHeldStreamFrame()) {
			fInput.releaseStreamFrame();
		}
		EncoderFdDispatcher::instance().disarm(this);
		pthread_mutex_unlock(&frameLock);
		return;
	}
	if (fInput.hasHeldStreamFrame()) {
		// 理论上 armed 时不会持帧；出现竞态则摘除，等发完后 rearm。
		EncoderFdDispatcher::instance().disarm(this);
		pthread_mutex_unlock(&frameLock);
		return;
	}

	int ret = fInput.acquireStreamFrame();
	if (ret != 0) {
		/* 没取到帧：保持 armed 等电平再次触发，但先退避一小段时间。
		 * 普通/多摄（非直通）模式下 eventfd 与 GetStream 队列可能不同步，
		 * 若一直忙循环会把 dispatcher 线程占满，饿死其他编码通道。 */
		pthread_mutex_unlock(&frameLock);
		struct timespec jz_retry_ts = {0, 2000000}; /* 2 ms */
		nanosleep(&jz_retry_ts, NULL);
		return;
	}

	bool keyFrame = fInput.heldStreamIsKeyFrame();
	if (fDropUntilKeyFrame && !keyFrame) {
		// 丢帧期间丢弃非关键帧，保持 armed 继续取下一帧；同时节流重发 IDR，
		// 避免一次 IDR 请求丢失/失败就让客户端一直收不到数据。
		fInput.releaseStreamFrame();
		maybeReRequestKeyFrameLocked();
		pthread_mutex_unlock(&frameLock);
		return;
	}
	if (keyFrame) {
		fDropUntilKeyFrame = false;
	}
	bool notify = fConsumerWaiting;
	// 已持有一帧，摘除 FD，待 Live555 发完最后一包后 rearm。
	EncoderFdDispatcher::instance().disarm(this);
	pthread_mutex_unlock(&frameLock);

	if (notify && eventTriggerId != 0) {
		envir().taskScheduler().triggerEvent(eventTriggerId, this);
	}
}

void H265VideoStreamSource::incomingDataHandler(void* clientData) {
	((H265VideoStreamSource*)clientData)->incomingDataHandler1();
}

void H265VideoStreamSource::incomingDataHandler1() {
	// 本回调运行在 Live555 事件线程，只负责逐 NAL 拷贝 fTo 并回调。
	if (deliverNextPacket() == VideoInput::STREAM_PACKET_OK) {
		afterGetting(this);
	}
}

void H265VideoStreamSource::doGetNextFrame() {
	if (pause_stream) {
		/* 暂停：只置停止标志并发送空帧保持 Live555 循环。
		 * 这里同样**不做 SDK 调用、不 disarm**：本函数运行在 live555 线程，
		 * releaseStreamFrame() 一旦卡住会把 RTSP 主循环（含 accept）堵死；
		 * 保持 armed，由 dispatcher 线程在下一个 FD 回调的停止分支里释放再 disarm。 */
		pthread_mutex_lock(&frameLock);
		fGettingFrames = false;
		fConsumerWaiting = false;
		pthread_mutex_unlock(&frameLock);

		fFrameSize = 0;
		fNumTruncatedBytes = 0;
		gettimeofday(&fPresentationTime, NULL);
		afterGetting(this);
		return;
	}

	pthread_mutex_lock(&frameLock);
	/* A reused Live555 source may resume after the SDP dummy sink or a
	 * previous client. Start every new run at an IDR so VLC does not have to
	 * wait for a later VPS/SPS/PPS access unit. */
	if (!fGettingFrames) {
		fDropUntilKeyFrame = true;
		/* 新一轮取流：丢旧 GOP、从 IDR 起播。requestKeyFrame 是 SDK 调用，
		 * 不能在本函数（live555 线程）里做 —— 置位交给 dispatcher 线程在
		 * 下一个 FD 回调里执行（与 prepareForClientStart 同一机制）。 */
		fPendingStartSdk = true;
		gettimeofday(&fLastIdrReq, NULL);   /* 起播这次请求算入节流窗口 */
	}
	fGettingFrames = true;
	bool idle = !fInput.hasHeldStreamFrame();
	if (idle) {
		// 仅在未持帧时幂等重新挂载 FD，避免多 NAL 帧发送中途重复挂载。
		EncoderFdDispatcher::instance().rearm(this);
	}
	pthread_mutex_unlock(&frameLock);

	if (deliverNextPacket() == VideoInput::STREAM_PACKET_OK) {
		afterGetting(this);
		return;
	}

	// 没有可发送数据：等待 dispatcher 取到下一帧后触发事件。
	pthread_mutex_lock(&frameLock);
	if (!fInput.hasHeldStreamFrame()) {
		fConsumerWaiting = true;
	}
	pthread_mutex_unlock(&frameLock);

	// 再尝试一次，处理 dispatcher 恰好刚发布帧的竞态。
	if (deliverNextPacket() == VideoInput::STREAM_PACKET_OK) {
		afterGetting(this);
	}
}

void H265VideoStreamSource::doStopGettingFrames() {
	FramedSource::doStopGettingFrames();
	/* 停止取帧：置停止标志即可，**不在这里做 SDK 调用、也不 disarm**。
	 * 本函数由 live555 在会话拆除时调用（运行在 RTSP 主循环线程），而
	 * releaseStreamFrame() 是 SDK 调用——SDK 侧若被别的线程卡住（现场实测
	 * ai 线程卡在 dsp_ioctl），这一行就会把 RTSP 主循环连同 accept() 一起堵死，
	 * 后果是监听队列积压、CLOSE_WAIT 堆积、所有客户端都拉不出流。
	 * 保持 armed，下一个 FD 回调（dispatcher 线程）看到 fGettingFrames=false
	 * 会就地 releaseStreamFrame() 再 disarm，SDK 调用始终留在 dispatcher 线程。 */
	pthread_mutex_lock(&frameLock);
	fGettingFrames = false;
	fConsumerWaiting = false;
	fDropUntilKeyFrame = true;
	pthread_mutex_unlock(&frameLock);
}

void H265VideoStreamSource::maybeReRequestKeyFrameLocked()
{
	/* 等关键帧期间节流重发 IDR（最多每 3s 一次）：客户端起播时那次 IDR
	 * 请求一旦失败，旧实现就只能等编码器自然 GOP 边界，表现为"连上但
	 * 一直没数据"。需在 frameLock 内调用。 */
	static const int kIntervalMs = 3000;
	struct timeval now;
	gettimeofday(&now, NULL);
	int diff_ms = (int)((now.tv_sec - fLastIdrReq.tv_sec) * 1000
			    + (now.tv_usec - fLastIdrReq.tv_usec) / 1000);
	if (fLastIdrReq.tv_sec != 0 && diff_ms < kIntervalMs)
		return;
	fLastIdrReq = now;
	(void)fInput.requestKeyFrame();
}

int H265VideoStreamSource::deliverNextPacket() {
	pthread_mutex_lock(&frameLock);
	// Live555 没有正在进行的取帧请求时不能回调 afterGetting()。
	if (!isCurrentlyAwaitingData()) {
		pthread_mutex_unlock(&frameLock);
		return VideoInput::STREAM_PACKET_ERROR;
	}
	if (!fInput.hasHeldStreamFrame()) {
		// 当前无帧可发，保持等待标志，等待 dispatcher 发布下一帧。
		fConsumerWaiting = true;
		pthread_mutex_unlock(&frameLock);
		return VideoInput::STREAM_PACKET_ERROR;
	}
	fConsumerWaiting = false;

	// 在 frameLock 内拷贝一个 NAL，最后一包由 getStreamPacket 自动 Release。
	int ret = fInput.getStreamPacket((void*)fTo, &fFrameSize,
								   &fPresentationTime, fMaxSize);
	if (ret == VideoInput::STREAM_PACKET_TOO_LARGE) {
		// NAL 超过 fMaxSize：getStreamPacket 已释放并请求 IDR，
		// 进入丢帧直到关键帧；重新挂载 FD 继续丢弃非关键帧。
		fDropUntilKeyFrame = true;
		fConsumerWaiting = true;
		EncoderFdDispatcher::instance().rearm(this);
		pthread_mutex_unlock(&frameLock);
		return ret;
	}
	if (ret == VideoInput::STREAM_PACKET_ERROR) {
		// 异常或整帧无负载时 getStreamPacket 已释放；
		// 保持等待标志并重新挂载，等下一帧再次触发事件。
		fConsumerWaiting = true;
		EncoderFdDispatcher::instance().rearm(this);
		pthread_mutex_unlock(&frameLock);
		return ret;
	}

	bool frameDone = !fInput.hasHeldStreamFrame();
	if (frameDone) {
		// 最后一个 NAL 已发送，重新挂载 FD 取下一帧。
		EncoderFdDispatcher::instance().rearm(this);
	}
	pthread_mutex_unlock(&frameLock);
	return VideoInput::STREAM_PACKET_OK;
}
