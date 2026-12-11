/*
 * Shared IMP encoder-FD dispatcher.
 */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <imp/imp_log.h>

#include "EncoderFdDispatcher.hh"

EncoderFdDispatcher& EncoderFdDispatcher::instance()
{
	static EncoderFdDispatcher* dispatcher = new EncoderFdDispatcher;
	return *dispatcher;
}

EncoderFdDispatcher::EncoderFdDispatcher()
	: fThreadStarted(false), fBusyHandler(NULL)
{
	fWakePipe[0] = -1;
	fWakePipe[1] = -1;
	pthread_mutex_init(&fLock, NULL);
	pthread_cond_init(&fCond, NULL);

	// 创建唤醒管道。armed/注册状态变化后向写端写入标记，使 poll() 立即返回。
	if (pipe(fWakePipe) != 0) {
		printf("EncoderFdDispatcher: pipe failed: %s\n", strerror(errno));
		return;
	}

	// 管道两端都设为非阻塞，避免 poll 线程或调用方被读写阻塞。
	int flags = fcntl(fWakePipe[0], F_GETFL, 0);
	if (flags >= 0) {
		fcntl(fWakePipe[0], F_SETFL, flags | O_NONBLOCK);
	}
	flags = fcntl(fWakePipe[1], F_GETFL, 0);
	if (flags >= 0) {
		fcntl(fWakePipe[1], F_SETFL, flags | O_NONBLOCK);
	}

	int ret = pthread_create(&fThread, NULL, threadMain, this);
	if (ret != 0) {
		printf("EncoderFdDispatcher: pthread_create failed: %s\n", strerror(ret));
		return;
	}
	fThreadStarted = true;
}

bool EncoderFdDispatcher::addHandler(EncoderFdHandler* handler)
{
	if (!fThreadStarted || handler == NULL || handler->encoderFd() < 0) {
		IMP_LOG_ERR("EncoderFdDispatcher", "addHandler FAIL: thread=%d handler=%p fd=%d\n",
			fThreadStarted, (void*)handler,
			handler ? handler->encoderFd() : -1);
		return false;
	}

	pthread_mutex_lock(&fLock);
	// 同一路 Source 只需注册一次；已存在时重新置为 armed。
	for (std::vector<Entry>::iterator it = fEntries.begin();
			 it != fEntries.end(); ++it) {
		if (it->handler == handler) {
			it->armed = true;
			pthread_mutex_unlock(&fLock);
			wake();
			return true;
		}
	}
	Entry entry;
	entry.handler = handler;
	entry.fd = handler->encoderFd();
	entry.armed = true;
	fEntries.push_back(entry);
	pthread_mutex_unlock(&fLock);
	wake();
	return true;
}

void EncoderFdDispatcher::removeHandler(EncoderFdHandler* handler)
{
	if (!fThreadStarted || handler == NULL) {
		return;
	}

	pthread_mutex_lock(&fLock);
	for (std::vector<Entry>::iterator it = fEntries.begin();
		 it != fEntries.end(); ++it) {
		if (it->handler == handler) {
			fEntries.erase(it);
			break;
		}
	}
	/* 若 dispatcher 已取出该 handler 并即将/正在回调，必须等回调完成
	 * 才能销毁对象，否则 encoderFdReady() 会访问已释放内存（UAF，
	 * 热重建切分辨率时实测段错误，崩在 live555 DelayQueue）。 */
	while (fBusyHandler == handler) {
		pthread_cond_wait(&fCond, &fLock);
	}
	pthread_mutex_unlock(&fLock);
	wake();
}

void EncoderFdDispatcher::disarm(EncoderFdHandler* handler)
{
	if (!fThreadStarted || handler == NULL) {
		return;
	}

	pthread_mutex_lock(&fLock);
	for (std::vector<Entry>::iterator it = fEntries.begin();
			 it != fEntries.end(); ++it) {
		if (it->handler == handler) {
			it->armed = false;
			break;
		}
	}
	pthread_mutex_unlock(&fLock);
	wake();
}

void EncoderFdDispatcher::rearm(EncoderFdHandler* handler)
{
	if (!fThreadStarted || handler == NULL) {
		return;
	}

	pthread_mutex_lock(&fLock);
	for (std::vector<Entry>::iterator it = fEntries.begin();
			 it != fEntries.end(); ++it) {
		if (it->handler == handler) {
			if (!it->armed) {
				it->armed = true;
				wake();
			}
			break;
		}
	}
	pthread_mutex_unlock(&fLock);
}

void* EncoderFdDispatcher::threadMain(void* clientData)
{
	((EncoderFdDispatcher*)clientData)->run();
	return NULL;
}

void EncoderFdDispatcher::run()
{
	int ret;
	// dispatcher 线程设置为 SCHED_RR 优先级 90，保证编码帧就绪后及时取流。
#if 1
	struct sched_param param;
	memset(&param, 0, sizeof(param));
	param.sched_priority = 90;
	ret = pthread_setschedparam(pthread_self(), SCHED_RR, &param);
	if (ret != 0) {
		printf("EncoderFdDispatcher: cannot set SCHED_RR priority %d: %s\n",
			   param.sched_priority, strerror(ret));
	}
#endif

	for (;;) {
		std::vector<struct pollfd> fds;

		// 下标 0 固定为唤醒管道，其余为各 armed 编码通道 FD。
		struct pollfd wakeFd;
		wakeFd.fd = fWakePipe[0];
		wakeFd.events = POLLIN;
		wakeFd.revents = 0;
		fds.push_back(wakeFd);

		// 在锁内重建 armed 列表，避免 poll() 期间注册表被并发修改。
		pthread_mutex_lock(&fLock);
		for (std::vector<Entry>::const_iterator it = fEntries.begin();
				 it != fEntries.end(); ++it) {
			if (!it->armed) {
				continue;
			}
			struct pollfd fd;
			fd.fd = it->fd;
			fd.events = POLLIN | POLLPRI;
			fd.revents = 0;
			fds.push_back(fd);
		}
		pthread_mutex_unlock(&fLock);

		int ret = poll(&fds[0], fds.size(), -1);
		if (ret < 0) {
			if (errno != EINTR) {
				printf("EncoderFdDispatcher: poll failed: %s\n", strerror(errno));
			}
			continue;
		}

		// 优先排空唤醒管道，避免下次循环被旧标记误唤醒。
		if (fds[0].revents & POLLIN) {
			consumeWake();
		}

		for (unsigned int i = 1; i < fds.size(); ++i) {
			if ((fds[i].revents & (POLLIN | POLLPRI)) == 0) {
				continue;
			}

			// 回调前确认该 FD 仍处于 armed；调用时不持 fLock，
			// 回调内可安全调用 disarm/rearm。
			// fBusyHandler 与取出 handler 在同一锁内设置：removeHandler
			// 要么看到标记（等待回调完成），要么 entry 已被移除（取不到），
			// 保证不会在对象析构后调用 encoderFdReady()。
			pthread_mutex_lock(&fLock);
			EncoderFdHandler* handler = armedHandlerLocked(fds[i].fd);
			if (handler != NULL) {
				fBusyHandler = handler;
			}
			pthread_mutex_unlock(&fLock);
			if (handler != NULL) {
				handler->encoderFdReady();
				pthread_mutex_lock(&fLock);
				fBusyHandler = NULL;
				pthread_cond_broadcast(&fCond);
				pthread_mutex_unlock(&fLock);
			}
		}
	}
}

void EncoderFdDispatcher::wake()
{
	if (fWakePipe[1] < 0) {
		return;
	}

	// 写一个字节标记即可唤醒 poll()；管道已满时忽略 EAGAIN。
	char marker = 1;
	if (write(fWakePipe[1], &marker, sizeof(marker)) < 0 && errno != EAGAIN) {
		printf("EncoderFdDispatcher: wake failed: %s\n", strerror(errno));
	}
}

void EncoderFdDispatcher::consumeWake()
{
	char buffer[64];
	while (read(fWakePipe[0], buffer, sizeof(buffer)) > 0) {
	}
}

EncoderFdHandler* EncoderFdDispatcher::armedHandlerLocked(int fd) const
{
	for (std::vector<Entry>::const_iterator it = fEntries.begin();
			 it != fEntries.end(); ++it) {
		if (it->fd == fd && it->armed) {
			return it->handler;
		}
	}
	return NULL;
}
