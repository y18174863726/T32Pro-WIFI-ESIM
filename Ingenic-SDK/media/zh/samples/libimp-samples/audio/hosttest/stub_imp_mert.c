/*
 * stub_imp_mert.c
 *
 * 主机侧自测用的 IMP AI/AO 与 MERT 桩。在 PC 上用本机 gcc 把 ../sample-Ai-MERT-AEC.c
 * 和本文件一起编译运行（在本目录执行 make），用来检查录音/放音线程、拼帧、参考帧对齐
 * 和退出路径。只用于自测，不参与板端编译。
 *
 * Host-side stubs for the IMP audio API and the MERT API. The fake mic hears the
 * fake speaker, so the reference fed to MERT can be checked against the echo. API
 * misuse is counted and a report is written to $STUB_REPORT when the process exits.
 *
 * Environment:
 *   STUB_FRAME_US           real-time length of one 40 ms frame (default 8000, 5x faster)
 *   STUB_DEBUG_LAG          print the per-frame echo lag measurement
 *   STUB_SDK_FRAME_BYTES    bytes per frame returned by IMP_AI_GetFrame (default numPerFrm * 2)
 *   STUB_AO_LATENCY_FRAMES  AO latency in SDK frames (default 2)
 *   STUB_PLAY_START_FRAMES  delay the first IMP_AO_SendFrame by this many frames of real
 *                           time (default 0): playback starts later than the first mic frame
 *   STUB_AC_DELAY_MS        acoustic delay speaker -> mic (default 5)
 *   STUB_SDK_REF_ERR_MS     misalignment of the SDK reference frame (default 0); negative =
 *                           the reference is early relative to the echo
 *   STUB_POLL_FAIL_EVERY    make every N-th IMP_AI_PollingFrame fail (default 0 = never)
 *   STUB_PROCESS_US         simulated MERT processing time per frame (default 0)
 *   STUB_MERT_VERSION       value returned by mert_get_version() (default: header version)
 *   STUB_REPORT             file that receives the report at exit
 *
 * 报告中 lag 的含义：回声在 mic 中相对"送给 MERT 的参考帧"滞后的时间（毫秒），
 * 正值表示参考帧偏早、需要用 --ref-delay-ms 延后；residual 是假 AEC 输出与 mic 的能量比，
 * 参考帧对齐时明显小于 1，错开时大于 1。
 */

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <imp/imp_audio.h>

#include "mert.h"
#include "version.h"

#define MAX_FRAME_SAMPLES 640
#define SPK_HIST_SAMPLES 64000 /* 4 s at 16 kHz */
#define REF_HIST_FRAMES 7
#define MEASURE_SLOT 3        /* 被测参考帧在 g_ref_hist 中的槽位 */
#define MIC_HIST_FRAMES 4       /* mic 帧延后 3 帧再测，这样滞后/超前都能测 */
#define LAG_RANGE_FRAMES 3      /* 滞后量搜索范围：±3 帧（±120 ms） */
#define ECHO_GAIN 0.5f
#define AO_WAIT_S 5
#define MAX_VIOLATIONS 32

/* ---------------- 配置与报告 ---------------- */

static int g_frame_us = 8000; /* 一帧（40 ms 音频）的真实时长 */
static int g_tick_us = 2000;
static int g_samples_per_tick = 160; /* 每 tick 推进的采样点数；实时时为 rate * 2 ms */
static int g_debug_lag;
static int g_rate = 16000;
static int g_dev_frame = MAX_FRAME_SAMPLES; /* SDK 帧的采样点数 */
static int g_sdk_frame_bytes;
static int g_ao_latency_frames = 2;
static int g_play_start_frames;
static int g_first_send = 1;   /* 仅放音线程访问 */
static int g_ac_delay_samples = 80;
static int g_sdk_ref_err_samples;
static int g_poll_fail_every;
static int g_poll_count;
static int g_process_us;
static const char *g_mert_version;

static int g_violations;
static char g_violation_text[MAX_VIOLATIONS][160];
static long g_imp_calls;
static long g_ai_frames, g_ai_drops, g_get_count, g_release_count, g_poll_fail_count;
static long g_ao_frames;
static int g_mert_created, g_mert_init, g_mert_set, g_mert_destroyed;
static long g_process_duplex, g_process_record;
static long g_lag_count, g_lag_skipped;
static long long g_lag_sum, g_lag_sq_sum, g_mic_energy, g_out_energy;

static void violate(const char *fmt, ...)
{
    va_list ap;

    if (g_violations < MAX_VIOLATIONS) {
        va_start(ap, fmt);
        vsnprintf(g_violation_text[g_violations], sizeof(g_violation_text[0]), fmt, ap);
        va_end(ap);
    }
    g_violations++;
}

static void count_call(void)
{
    __sync_fetch_and_add(&g_imp_calls, 1);
}

static long long now_us(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

static int env_int(const char *name, int def)
{
    const char *value = getenv(name);

    return value != NULL && value[0] != '\0' ? atoi(value) : def;
}

/* ---------------- 假设备：时钟、麦克风、扬声器 ---------------- */

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_frame_cond = PTHREAD_COND_INITIALIZER;
static pthread_cond_t g_space_cond = PTHREAD_COND_INITIALIZER;

static long g_now; /* 设备时钟，单位：采样点 */

static int g_ai_dev, g_ai_chn, g_ai_ref, g_held;
static int g_ai_vol, g_ai_gain;
static int g_usr_depth = 40;
static IMPAudioIOAttr g_ai_attr;
static int16_t *g_q_mic, *g_q_ref; /* 录音帧队列：depth × dev_frame */
static int16_t *g_held_mic, *g_held_ref;
static int g_q_head, g_q_count, g_seq;
static long g_next_frame_end;

static int g_ao_dev, g_ao_chn, g_ao_started, g_ao_busy, g_ao_busy_max;
static int g_ao_vol, g_ao_gain;
static IMPAudioIOAttr g_ao_attr;
static long g_ao_play_pos, g_ao_next_pos, g_ao_played;
static int16_t g_spk[SPK_HIST_SAMPLES];
static int32_t g_spk_pos[SPK_HIST_SAMPLES]; /* 该位置上次写入的绝对下标，-1 表示无效 */

/* 由绝对下标决定的确定性伪随机数 [-10000, 10000] */
static int pseudo_random(long n)
{
    uint32_t x = (uint32_t)n * 2654435761u + 12345u;

    x ^= x >> 13;
    x *= 0x5bd1e995u;
    x ^= x >> 15;
    return (int)(x % 20001u) - 10000;
}

/* 近端：0.8 s 白噪声 / 0.8 s 安静交替 */
static int16_t near_sample(long n)
{
    long period = (long)g_rate * 4 / 5;
    int amp = (n / period) % 2 == 0 ? 6000 : 100;

    return (int16_t)((long)pseudo_random(n) * amp / 10000);
}

static int16_t spk_at(long n)
{
    int32_t index;

    if (n < 0) {
        return 0;
    }
    index = (int32_t)(n % SPK_HIST_SAMPLES);
    return g_spk_pos[index] == (int32_t)n ? g_spk[index] : 0;
}

static int16_t mic_sample(long n)
{
    long value = near_sample(n) + (long)(ECHO_GAIN * spk_at(n - g_ac_delay_samples));

    if (value > 32767) {
        value = 32767;
    } else if (value < -32768) {
        value = -32768;
    }
    return (int16_t)value;
}

/* g_lock 已持有 */
static void produce_frame(long start, long end)
{
    int slot;
    int i;

    if (g_q_count >= g_usr_depth) {
        g_q_head = (g_q_head + 1) % g_usr_depth;
        g_q_count--;
        g_ai_drops++;
    }
    slot = (g_q_head + g_q_count) % g_usr_depth;
    for (i = 0; start + i < end; i++) {
        g_q_mic[slot * g_dev_frame + i] = mic_sample(start + i);
        if (g_ai_ref) {
            g_q_ref[slot * g_dev_frame + i] =
                spk_at(start + i - g_ac_delay_samples - g_sdk_ref_err_samples);
        }
    }
    g_q_count++;
    g_ai_frames++;
    pthread_cond_broadcast(&g_frame_cond);
}

static void *device_loop(void *arg)
{
    struct timespec ts;
    long frame;

    (void)arg;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    for (;;) {
        ts.tv_nsec += (long)g_tick_us * 1000;
        while (ts.tv_nsec >= 1000000000L) {
            ts.tv_nsec -= 1000000000L;
            ts.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL);

        pthread_mutex_lock(&g_lock);
        g_now += g_samples_per_tick;
        frame = g_ao_attr.numPerFrm > 0 ? g_ao_attr.numPerFrm : MAX_FRAME_SAMPLES;
        while (g_ao_busy > 0 && g_ao_play_pos + frame <= g_now) {
            g_ao_play_pos += frame;
            g_ao_busy--;
            g_ao_played++;
            pthread_cond_broadcast(&g_space_cond);
        }
        if (g_ai_chn) {
            while (g_next_frame_end <= g_now) {
                produce_frame(g_next_frame_end - g_dev_frame, g_next_frame_end);
                g_next_frame_end += g_dev_frame;
            }
        }
        pthread_mutex_unlock(&g_lock);
    }
    return NULL;
}

/* g_lock 已持有：等到队列里有帧，最多 1 s */
static int wait_frame_locked(void)
{
    struct timespec deadline;

    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += 1;
    while (g_q_count == 0) {
        if (pthread_cond_timedwait(&g_frame_cond, &g_lock, &deadline) == ETIMEDOUT) {
            return -1;
        }
        if (!g_ai_chn) {
            return -1;
        }
    }
    return 0;
}

/* g_lock 已持有：等 AO 有空闲缓存，最多 AO_WAIT_S 秒 */
static int wait_space_locked(void)
{
    struct timespec deadline;

    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += AO_WAIT_S;
    while (g_ao_busy >= g_ao_attr.frmNum) {
        if (pthread_cond_timedwait(&g_space_cond, &g_lock, &deadline) == ETIMEDOUT) {
            return -1;
        }
        if (!g_ao_chn) {
            return -1;
        }
    }
    return 0;
}

static int clamp_int(int value, int min, int max)
{
    return value < min ? min : value > max ? max : value;
}

/* ---------------- IMP AI ---------------- */

int IMP_AI_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
{
    count_call();
    if (attr == NULL || attr->numPerFrm <= 0) {
        violate("IMP_AI_SetPubAttr: invalid attr");
        return -1;
    }
    if (g_ai_dev) {
        violate("IMP_AI_SetPubAttr: AI device already enabled");
        return -1;
    }
    /* 设备线程会读这些量 */
    pthread_mutex_lock(&g_lock);
    g_ai_attr = *attr;
    g_rate = (int)attr->samplerate;
    g_dev_frame = g_sdk_frame_bytes > 0 ? g_sdk_frame_bytes / 2 : attr->numPerFrm;
    /* 每帧 4 个 tick，按 g_frame_us 的真实时长走完 40 ms 音频 */
    g_samples_per_tick = (int)((long long)g_rate * 40 / 1000 * g_tick_us / g_frame_us);
    pthread_mutex_unlock(&g_lock);
    return audioDevId >= 0 && audioDevId <= 1 ? 0 : -1;
}

int IMP_AI_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
{
    (void)audioDevId;
    if (attr == NULL) {
        return -1;
    }
    *attr = g_ai_attr;
    return 0;
}

int IMP_AI_Enable(int audioDevId)
{
    count_call();
    if (audioDevId < 0 || audioDevId > 1) {
        return -1;
    }
    g_ai_dev = 1;
    return 0;
}

int IMP_AI_Disable(int audioDevId)
{
    count_call();
    if (audioDevId < 0 || audioDevId > 1) {
        return -1;
    }
    if (g_ai_chn) {
        violate("IMP_AI_Disable: channel still enabled");
    }
    g_ai_dev = 0;
    return 0;
}

int IMP_AI_SetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)
{
    count_call();
    if (chnParam == NULL) {
        return -1;
    }
    if (!g_ai_dev) {
        violate("IMP_AI_SetChnParam: AI device not enabled");
    }
    if (chnParam->usrFrmDepth < 2 || chnParam->usrFrmDepth > g_ai_attr.frmNum) {
        violate("IMP_AI_SetChnParam: usrFrmDepth %d out of range", chnParam->usrFrmDepth);
        return -1;
    }
    g_usr_depth = chnParam->usrFrmDepth;
    return 0;
}

int IMP_AI_GetChnParam(int audioDevId, int aiChn, IMPAudioIChnParam *chnParam)
{
    (void)audioDevId;
    (void)aiChn;
    if (chnParam == NULL) {
        return -1;
    }
    chnParam->usrFrmDepth = g_usr_depth;
    return 0;
}

int IMP_AI_EnableChn(int audioDevId, int aiChn)
{
    count_call();
    if (!g_ai_dev) {
        violate("IMP_AI_EnableChn: AI device not enabled");
        return -1;
    }
    if (g_ai_chn) {
        violate("IMP_AI_EnableChn: channel already enabled");
        return -1;
    }
    g_q_mic = (int16_t *)calloc((size_t)g_usr_depth * g_dev_frame, sizeof(int16_t));
    g_q_ref = (int16_t *)calloc((size_t)g_usr_depth * g_dev_frame, sizeof(int16_t));
    g_held_mic = (int16_t *)calloc((size_t)g_dev_frame, sizeof(int16_t));
    g_held_ref = (int16_t *)calloc((size_t)g_dev_frame, sizeof(int16_t));
    if (g_q_mic == NULL || g_q_ref == NULL || g_held_mic == NULL || g_held_ref == NULL) {
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    g_q_head = 0;
    g_q_count = 0;
    g_next_frame_end = g_now + g_dev_frame;
    g_ai_chn = 1;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AI_DisableChn(int audioDevId, int aiChn)
{
    count_call();
    if (!g_ai_chn) {
        violate("IMP_AI_DisableChn: channel not enabled");
        return -1;
    }
    if (g_ai_ref) {
        violate("IMP_AI_DisableChn: reference path still enabled");
    }
    if (g_held) {
        violate("IMP_AI_DisableChn: a frame was not released");
    }
    pthread_mutex_lock(&g_lock);
    g_ai_chn = 0;
    pthread_cond_broadcast(&g_frame_cond);
    pthread_mutex_unlock(&g_lock);
    free(g_q_mic);
    free(g_q_ref);
    free(g_held_mic);
    free(g_held_ref);
    g_q_mic = NULL;
    g_q_ref = NULL;
    g_held_mic = NULL;
    g_held_ref = NULL;
    return 0;
}

int IMP_AI_PollingFrame(int audioDevId, int aiChn, unsigned int timeout_ms)
{
    int ret;

    (void)timeout_ms;
    count_call();
    if (!g_ai_chn) {
        violate("IMP_AI_PollingFrame: channel not enabled");
        return -1;
    }
    if (g_poll_fail_every > 0 && ++g_poll_count % g_poll_fail_every == 0) {
        g_poll_fail_count++;
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    ret = g_q_count == 0 ? wait_frame_locked() : 0;
    pthread_mutex_unlock(&g_lock);
    return ret;
}

/* g_lock 已持有 */
static int get_frame_locked(IMPAudioFrame *frm, IMPAudioFrame *ref)
{
    int bytes = g_dev_frame * (int)sizeof(int16_t);
    int slot;

    if (wait_frame_locked() != 0) {
        return -1;
    }
    if (g_held) {
        violate("IMP_AI_GetFrame: previous frame was not released");
    }
    slot = g_q_head;
    memcpy(g_held_mic, g_q_mic + slot * g_dev_frame, (size_t)bytes);
    memset(frm, 0, sizeof(*frm));
    frm->virAddr = (uint32_t *)(void *)g_held_mic;
    frm->len = bytes;
    frm->bitwidth = AUDIO_BIT_WIDTH_16;
    frm->soundmode = AUDIO_SOUND_MODE_MONO;
    frm->seq = g_seq++;
    frm->timeStamp = (int64_t)(g_next_frame_end - (long)(g_q_count + 1) * g_dev_frame) * 1000000 / g_rate;
    if (ref != NULL) {
        memcpy(g_held_ref, g_q_ref + slot * g_dev_frame, (size_t)bytes);
        memset(ref, 0, sizeof(*ref));
        ref->virAddr = (uint32_t *)(void *)g_held_ref;
        ref->len = bytes;
        ref->bitwidth = AUDIO_BIT_WIDTH_16;
        ref->soundmode = AUDIO_SOUND_MODE_MONO;
        ref->timeStamp = frm->timeStamp;
    }
    g_q_head = (g_q_head + 1) % g_usr_depth;
    g_q_count--;
    g_held = 1;
    g_get_count++;
    return 0;
}

int IMP_AI_GetFrame(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPBlock block)
{
    int ret;

    (void)block;
    count_call();
    if (frm == NULL) {
        return -1;
    }
    if (!g_ai_chn) {
        violate("IMP_AI_GetFrame: channel not enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    ret = get_frame_locked(frm, NULL);
    pthread_mutex_unlock(&g_lock);
    return ret;
}

int IMP_AI_GetFrameAndRef(int audioDevId, int aiChn, IMPAudioFrame *frm, IMPAudioFrame *ref, IMPBlock block)
{
    int ret;

    (void)block;
    count_call();
    if (frm == NULL || ref == NULL) {
        return -1;
    }
    if (!g_ai_chn) {
        violate("IMP_AI_GetFrameAndRef: channel not enabled");
        return -1;
    }
    if (!g_ai_ref) {
        violate("IMP_AI_GetFrameAndRef: reference path not enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    ret = get_frame_locked(frm, ref);
    pthread_mutex_unlock(&g_lock);
    return ret;
}

int IMP_AI_ReleaseFrame(int audioDevId, int aiChn, IMPAudioFrame *frm)
{
    (void)audioDevId;
    (void)aiChn;
    (void)frm;
    count_call();
    if (!g_held) {
        violate("IMP_AI_ReleaseFrame: no frame is held");
        return -1;
    }
    g_held = 0;
    g_release_count++;
    return 0;
}

int IMP_AI_EnableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
{
    count_call();
    if (!g_ai_dev || !g_ai_chn) {
        violate("IMP_AI_EnableAecRefFrame: AI device/channel not enabled");
        return -1;
    }
    if (!g_ao_dev || !g_ao_chn) {
        violate("IMP_AI_EnableAecRefFrame: AO is not enabled yet");
    }
    if (g_ai_ref) {
        violate("IMP_AI_EnableAecRefFrame: already enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    g_ai_ref = 1;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AI_DisableAecRefFrame(int audioDevId, int aiChn, int audioAoDevId, int aoChn)
{
    count_call();
    if (!g_ai_ref) {
        violate("IMP_AI_DisableAecRefFrame: not enabled");
        return -1;
    }
    if (!g_ai_chn) {
        violate("IMP_AI_DisableAecRefFrame: AI channel already disabled");
    }
    pthread_mutex_lock(&g_lock);
    g_ai_ref = 0;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AI_SetVol(int audioDevId, int aiChn, int aiVol)
{
    count_call();
    if (!g_ai_chn) {
        violate("IMP_AI_SetVol: channel not enabled");
    }
    g_ai_vol = clamp_int(aiVol, -30, 120);
    return 0;
}

int IMP_AI_GetVol(int audioDevId, int aiChn, int *vol)
{
    if (vol == NULL) {
        return -1;
    }
    *vol = g_ai_vol;
    return 0;
}

int IMP_AI_SetGain(int audioDevId, int aiChn, int aiGain)
{
    count_call();
    if (!g_ai_chn) {
        violate("IMP_AI_SetGain: channel not enabled");
    }
    g_ai_gain = clamp_int(aiGain, 0, 31);
    return 0;
}

int IMP_AI_GetGain(int audioDevId, int aiChn, int *aiGain)
{
    if (aiGain == NULL) {
        return -1;
    }
    *aiGain = g_ai_gain;
    return 0;
}

/* ---------------- IMP AO ---------------- */

int IMP_AO_SetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
{
    count_call();
    if (attr == NULL || attr->numPerFrm <= 0 || attr->frmNum <= 0) {
        violate("IMP_AO_SetPubAttr: invalid attr");
        return -1;
    }
    if (g_ao_dev) {
        violate("IMP_AO_SetPubAttr: AO device already enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    g_ao_attr = *attr;
    pthread_mutex_unlock(&g_lock);
    return audioDevId == 0 ? 0 : -1;
}

int IMP_AO_GetPubAttr(int audioDevId, IMPAudioIOAttr *attr)
{
    (void)audioDevId;
    if (attr == NULL) {
        return -1;
    }
    *attr = g_ao_attr;
    return 0;
}

int IMP_AO_Enable(int audioDevId)
{
    count_call();
    if (audioDevId != 0) {
        return -1;
    }
    g_ao_dev = 1;
    return 0;
}

int IMP_AO_Disable(int audioDevId)
{
    count_call();
    if (audioDevId != 0) {
        return -1;
    }
    if (g_ao_chn) {
        violate("IMP_AO_Disable: AO channel still enabled");
    }
    if (g_ai_ref) {
        violate("IMP_AO_Disable: AI reference path still enabled");
    }
    g_ao_dev = 0;
    return 0;
}

int IMP_AO_EnableChn(int audioDevId, int aoChn)
{
    count_call();
    if (!g_ao_dev) {
        violate("IMP_AO_EnableChn: AO device not enabled");
        return -1;
    }
    if (g_ao_chn) {
        violate("IMP_AO_EnableChn: already enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    g_ao_chn = 1;
    g_ao_started = 0;
    g_ao_busy = 0;
    g_ao_busy_max = 0;
    g_ao_play_pos = 0;
    g_ao_next_pos = 0;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AO_DisableChn(int audioDevId, int aoChn)
{
    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_DisableChn: not enabled");
        return -1;
    }
    if (g_ai_ref) {
        violate("IMP_AO_DisableChn: AI reference path still enabled");
    }
    pthread_mutex_lock(&g_lock);
    g_ao_chn = 0;
    pthread_cond_broadcast(&g_space_cond);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AO_SendFrame(int audioDevId, int aoChn, IMPAudioFrame *data, IMPBlock block)
{
    const int16_t *samples;
    long earliest;
    int bytes;
    int i;
    int n;

    (void)audioDevId;
    (void)aoChn;
    (void)block;
    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_SendFrame: AO channel not enabled");
        return -1;
    }
    if (data == NULL || data->virAddr == NULL || data->len <= 0) {
        violate("IMP_AO_SendFrame: invalid frame");
        return -1;
    }
    bytes = g_ao_attr.numPerFrm * (int)sizeof(int16_t);
    if (data->len != bytes) {
        violate("IMP_AO_SendFrame: len %d != AO period %d", data->len, bytes);
    }
    samples = (const int16_t *)(void *)data->virAddr;
    n = data->len / 2;

    if (g_first_send) {
        g_first_send = 0;
        if (g_play_start_frames > 0) {
            /* 模拟放音线程启动慢：第一帧比第一帧 mic 晚到 */
            usleep((useconds_t)g_play_start_frames * (useconds_t)g_frame_us);
        }
    }

    pthread_mutex_lock(&g_lock);
    if (wait_space_locked() != 0) {
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    /* 第一帧（或队列空了很久之后的第一帧）在 AO 延迟之后开始播放 */
    earliest = g_now + (long)g_ao_latency_frames * g_dev_frame;
    if (!g_ao_started || (g_ao_busy == 0 && g_ao_next_pos < earliest)) {
        g_ao_started = 1;
        g_ao_play_pos = earliest;
        g_ao_next_pos = earliest;
    }
    for (i = 0; i < n; i++) {
        long pos = g_ao_next_pos + i;
        int32_t index = (int32_t)(pos % SPK_HIST_SAMPLES);

        g_spk[index] = samples[i];
        g_spk_pos[index] = (int32_t)pos;
    }
    g_ao_next_pos += n;
    g_ao_busy++;
    if (g_ao_busy > g_ao_busy_max) {
        g_ao_busy_max = g_ao_busy;
    }
    g_ao_frames++;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AO_QueryChnStat(int audioDevId, int aoChn, IMPAudioOChnState *status)
{
    count_call();
    if (status == NULL) {
        return -1;
    }
    if (!g_ao_chn) {
        violate("IMP_AO_QueryChnStat: AO channel not enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    status->chnTotalNum = g_ao_attr.frmNum;
    status->chnBusyNum = g_ao_busy;
    status->chnFreeNum = g_ao_attr.frmNum - g_ao_busy;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AO_FlushChnBuf(int audioDevId, int aoChn)
{
    struct timespec deadline;
    int ret = 0;

    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_FlushChnBuf: AO channel not enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += AO_WAIT_S;
    while (g_ao_busy > 0) {
        if (pthread_cond_timedwait(&g_space_cond, &g_lock, &deadline) == ETIMEDOUT) {
            ret = -1;
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return ret;
}

int IMP_AO_ClearChnBuf(int audioDevId, int aoChn)
{
    long pos;

    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_ClearChnBuf: AO channel not enabled");
        return -1;
    }
    pthread_mutex_lock(&g_lock);
    /* 还没播到的数据作废 */
    for (pos = g_ao_play_pos; pos < g_ao_next_pos; pos++) {
        int32_t index = (int32_t)(pos % SPK_HIST_SAMPLES);

        if (g_spk_pos[index] == (int32_t)pos) {
            g_spk_pos[index] = -1;
        }
    }
    g_ao_busy = 0;
    pthread_cond_broadcast(&g_space_cond);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

int IMP_AO_SetVol(int audioDevId, int aoChn, int aoVol)
{
    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_SetVol: AO channel not enabled");
    }
    g_ao_vol = clamp_int(aoVol, -30, 120);
    return 0;
}

int IMP_AO_GetVol(int audioDevId, int aoChn, int *vol)
{
    if (vol == NULL) {
        return -1;
    }
    *vol = g_ao_vol;
    return 0;
}

int IMP_AO_SetGain(int audioDevId, int aoChn, int aoGain)
{
    count_call();
    if (!g_ao_chn) {
        violate("IMP_AO_SetGain: AO channel not enabled");
    }
    g_ao_gain = clamp_int(aoGain, 0, 31);
    return 0;
}

int IMP_AO_GetGain(int audioDevId, int aoChn, int *aoGain)
{
    if (aoGain == NULL) {
        return -1;
    }
    *aoGain = g_ao_gain;
    return 0;
}

/* ---------------- MERT ---------------- */

struct mert_context {
    mert_config_t config;
    int pipelines;
};

struct mert_pipeline {
    mert_context_t *context;
    mert_pipeline_type_t type;
    int inited;
};

static int16_t g_ref_hist[REF_HIST_FRAMES * MAX_FRAME_SAMPLES];
static int16_t g_mic_hist[MIC_HIST_FRAMES * MAX_FRAME_SAMPLES];
static int g_hist_frames;

static void busy_wait_us(int us)
{
    long long end = now_us() + us;

    while (now_us() < end) {
    }
}

const char *mert_get_version(void)
{
    return g_mert_version != NULL ? g_mert_version : MERT_SDK_VERSION;
}

mert_context_t *mert_context_create(const mert_config_t *config)
{
    struct mert_context *context;

    if (config == NULL ||
        (config->sample_rate_hz != 8000 && config->sample_rate_hz != 16000) ||
        config->frame_size != config->sample_rate_hz / 25 || config->num_channels != 1) {
        violate("mert_context_create: invalid config");
        return NULL;
    }
    context = (struct mert_context *)calloc(1, sizeof(*context));
    if (context == NULL) {
        return NULL;
    }
    context->config = *config;
    g_mert_created++;
    return context;
}

int mert_context_get_config(const mert_context_t *context, mert_config_t *config)
{
    if (context == NULL || config == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    *config = ((const struct mert_context *)context)->config;
    return MERT_OK;
}

void mert_context_destroy(mert_context_t *context)
{
    struct mert_context *ctx = (struct mert_context *)context;

    if (ctx == NULL) {
        violate("mert_context_destroy: NULL context");
        return;
    }
    if (ctx->pipelines != 0) {
        violate("mert_context_destroy: %d pipeline(s) not destroyed", ctx->pipelines);
    }
    free(ctx);
}

mert_pipeline_t *mert_pipeline_create(mert_context_t *context, mert_pipeline_type_t pipeline_type)
{
    struct mert_pipeline *pipeline;

    if (context == NULL || pipeline_type > MERT_PIPELINE_TYPE_PLAYBACK) {
        violate("mert_pipeline_create: invalid argument");
        return NULL;
    }
    pipeline = (struct mert_pipeline *)calloc(1, sizeof(*pipeline));
    if (pipeline == NULL) {
        return NULL;
    }
    pipeline->context = context;
    pipeline->type = pipeline_type;
    ((struct mert_context *)context)->pipelines++;
    return pipeline;
}

int mert_pipeline_set_config(mert_pipeline_t *pipeline, const mert_pipeline_config_t *config)
{
    if (pipeline == NULL || config == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    if (config->type != ((struct mert_pipeline *)pipeline)->type) {
        return MERT_ERR_PIPELINE_INVALID;
    }
    return MERT_OK;
}

int mert_pipeline_get_config(const mert_pipeline_t *pipeline, mert_pipeline_config_t *config)
{
    static const mert_module_id_t modules[3][MERT_PIPELINE_MAX_MODULES] = {
        {MERT_MODULE_AIAEC, MERT_MODULE_AIANR, MERT_MODULE_EQ, MERT_MODULE_DRC, MERT_MODULE_AGC},
        {MERT_MODULE_AIANR, MERT_MODULE_EQ, MERT_MODULE_DRC, MERT_MODULE_AGC, 0},
        {MERT_MODULE_AIANR, MERT_MODULE_EQ, MERT_MODULE_DRC, MERT_MODULE_AGC, 0},
    };
    const struct mert_pipeline *pl = (const struct mert_pipeline *)pipeline;

    if (pl == NULL || config == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    memset(config, 0, sizeof(*config));
    config->type = pl->type;
    config->num_modules = pl->type == MERT_PIPELINE_TYPE_DUPLEX ? 5 : 4;
    memcpy(config->modules, modules[pl->type], sizeof(modules[0]));
    return MERT_OK;
}

int mert_get_default_pipeline(mert_pipeline_type_t pipeline_type, mert_pipeline_config_t *config)
{
    struct mert_pipeline fake;

    memset(&fake, 0, sizeof(fake));
    fake.type = pipeline_type;
    return mert_pipeline_get_config((mert_pipeline_t *)&fake, config);
}

int mert_pipeline_init(mert_pipeline_t *pipeline)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;
    const char *model;

    if (pl == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    if (pl->inited) {
        violate("mert_pipeline_init: already initialized");
        return MERT_ERR_BAD_STATE;
    }
    model = pl->context->config.model_path;
    if (model == NULL) {
        model = "";
    }
    if (model[0] != '\0' && model[0] != '@' && access(model, R_OK) != 0) {
        return MERT_ERR_MODULE_INIT_FAIL; /* 模型不可读：与 libmert 一样返回失败 */
    }
    if (g_process_us > 0) {
        busy_wait_us(g_process_us * 10);
    }
    pl->inited = 1;
    g_mert_init++;
    return MERT_OK;
}

int mert_pipeline_deinit(mert_pipeline_t *pipeline)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;

    if (pl == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    if (!pl->inited) {
        return MERT_ERR_BAD_STATE;
    }
    pl->inited = 0;
    return MERT_OK;
}

void mert_pipeline_destroy(mert_pipeline_t *pipeline)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;

    if (pl == NULL) {
        return;
    }
    if (!pl->inited) {
        violate("mert_pipeline_destroy: pipeline was not initialized");
    }
    pl->context->pipelines--;
    g_mert_destroyed++;
    free(pl);
}

int mert_pipeline_set_module_param(mert_pipeline_t *pipeline, mert_module_id_t module,
                                   const void *param, size_t param_size)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;
    size_t expected;

    if (pl == NULL || param == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    if (!pl->inited) {
        violate("mert_pipeline_set_module_param: called before init");
        return MERT_ERR_BAD_STATE;
    }
    switch (module) {
    case MERT_MODULE_AIAEC:
        expected = sizeof(mert_aiaec_param_t);
        break;
    case MERT_MODULE_AIANR:
        expected = sizeof(mert_aianr_param_t);
        break;
    case MERT_MODULE_EQ:
        expected = sizeof(mert_eq_param_t);
        break;
    case MERT_MODULE_DRC:
        expected = sizeof(mert_drc_param_t);
        break;
    case MERT_MODULE_AGC:
        expected = sizeof(mert_agc_param_t);
        break;
    default:
        return MERT_ERR_UNSUPPORTED;
    }
    if (param_size != expected) {
        violate("mert_pipeline_set_module_param: size %u != %u (module %d)",
                (unsigned)param_size, (unsigned)expected, module);
        return MERT_ERR_INVALID_ARG;
    }
    g_mert_set++;
    return MERT_OK;
}

int mert_pipeline_get_module_param(const mert_pipeline_t *pipeline, mert_module_id_t module,
                                   void *param, size_t param_size)
{
    (void)pipeline;
    (void)module;
    (void)param;
    (void)param_size;
    return MERT_ERR_UNSUPPORTED;
}

static int check_process_args(const struct mert_pipeline *pl, const mert_frame_t *capture,
                              const mert_frame_t *output)
{
    if (pl == NULL || capture == NULL || output == NULL) {
        return MERT_ERR_INVALID_ARG;
    }
    if (!pl->inited) {
        violate("mert process: called before init");
        return MERT_ERR_BAD_STATE;
    }
    if (capture->data == NULL || output->data == NULL) {
        violate("mert process: empty frame");
        return MERT_ERR_INVALID_ARG;
    }
    return MERT_OK;
}

int mert_duplex_pipeline_process(mert_pipeline_t *pipeline, const mert_frame_t *capture,
                                 const mert_frame_t *render, mert_frame_t *output)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;
    int frame = pl != NULL ? pl->context->config.frame_size : 0;
    long long best = LLONG_MIN;
    long long ref_energy = 0;
    int best_lag = 0;
    int status;
    int stride;
    int lag;
    int i;

    status = check_process_args(pl, capture, output);
    if (status != MERT_OK) {
        return status;
    }
    if (render == NULL || render->data == NULL) {
        violate("mert_duplex_pipeline_process: empty render frame");
        return MERT_ERR_INVALID_ARG;
    }
    if (pl->type != MERT_PIPELINE_TYPE_DUPLEX) {
        violate("mert_duplex_pipeline_process: pipeline is not duplex");
        return MERT_ERR_BAD_STATE;
    }
    if (frame <= 0 || frame > MAX_FRAME_SAMPLES) {
        violate("mert process: frame_size %d", frame);
        return MERT_ERR_INVALID_ARG;
    }
    if (g_process_us > 0) {
        busy_wait_us(g_process_us);
    }

    stride = MAX_FRAME_SAMPLES;
    memmove(g_ref_hist, g_ref_hist + stride, (REF_HIST_FRAMES - 1) * stride * sizeof(int16_t));
    memcpy(g_ref_hist + (REF_HIST_FRAMES - 1) * stride, render->data, (size_t)frame * sizeof(int16_t));
    memmove(g_mic_hist, g_mic_hist + stride, (MIC_HIST_FRAMES - 1) * stride * sizeof(int16_t));
    memcpy(g_mic_hist + (MIC_HIST_FRAMES - 1) * stride, capture->data, (size_t)frame * sizeof(int16_t));

    if (++g_hist_frames >= MIC_HIST_FRAMES) {
        /* 取 3 帧之前的 mic 帧和同一时刻的参考帧，求相关峰位置 = 回声滞后量 */
        const int16_t *mic = g_mic_hist;
        const int16_t *ref = g_ref_hist + MEASURE_SLOT * stride;

        for (i = 0; i < frame; i++) {
            ref_energy += (long long)ref[i] * ref[i];
        }
        if (ref_energy > (long long)frame * 1000000) { /* 参考信号够强才测 */
            best = LLONG_MIN;
            for (lag = -LAG_RANGE_FRAMES * frame; lag <= LAG_RANGE_FRAMES * frame; lag++) {
                long long corr = 0;

                for (i = 0; i < frame; i++) {
                    corr += (long long)mic[i] * ref[i - lag];
                }
                if (corr > best) {
                    best = corr;
                    best_lag = lag;
                }
            }
            if (best > ref_energy / 8) {
                g_lag_sum += best_lag;
                g_lag_sq_sum += (long long)best_lag * best_lag;
                g_lag_count++;
                if (g_debug_lag) {
                    fprintf(stderr, "stub: frame %d lag %d samples corr %lld ref_energy %lld\n",
                            g_hist_frames, best_lag, best, ref_energy);
                }
                for (i = 0; i < frame; i++) {
                    long value = mic[i] - (int)(ECHO_GAIN * ref[i]);

                    g_mic_energy += (long long)mic[i] * mic[i];
                    g_out_energy += value * value;
                }
            } else {
                g_lag_skipped++;
            }
        } else {
            g_lag_skipped++;
        }
    }

    /* 假 AEC：直接减去对齐的回声 */
    for (i = 0; i < frame; i++) {
        long value = capture->data[i] - (long)(ECHO_GAIN * render->data[i]);

        if (value > 32767) {
            value = 32767;
        } else if (value < -32768) {
            value = -32768;
        }
        output->data[i] = (int16_t)value;
    }
    g_process_duplex++;
    return MERT_OK;
}

int mert_record_pipeline_process(mert_pipeline_t *pipeline, const mert_frame_t *input,
                                 mert_frame_t *output)
{
    struct mert_pipeline *pl = (struct mert_pipeline *)pipeline;
    int status = check_process_args(pl, input, output);

    if (status != MERT_OK) {
        return status;
    }
    if (g_process_us > 0) {
        busy_wait_us(g_process_us);
    }
    memcpy(output->data, input->data, (size_t)pl->context->config.frame_size * sizeof(int16_t));
    g_process_record++;
    return MERT_OK;
}

int mert_playback_pipeline_process(mert_pipeline_t *pipeline, const mert_frame_t *input,
                                   mert_frame_t *output)
{
    (void)pipeline;
    (void)input;
    (void)output;
    violate("mert_playback_pipeline_process: unexpected call");
    return MERT_ERR_UNSUPPORTED;
}

/* ---------------- 初始化与报告 ---------------- */

static void write_report(void)
{
    const char *path = getenv("STUB_REPORT");
    FILE *f = stdout;
    int i;

    if (path != NULL && path[0] != '\0') {
        f = fopen(path, "w");
        if (f == NULL) {
            return;
        }
    }
    fprintf(f, "imp_calls=%ld imp_violations=%d\n", g_imp_calls, g_violations);
    for (i = 0; i < g_violations && i < MAX_VIOLATIONS; i++) {
        fprintf(f, "violation: %s\n", g_violation_text[i]);
    }
    fprintf(f, "ai_frames=%ld ai_drops=%ld get=%ld release=%ld poll_fail=%ld\n",
            g_ai_frames, g_ai_drops, g_get_count, g_release_count, g_poll_fail_count);
    fprintf(f, "ao_frames=%ld ao_played=%ld ao_busy_max=%d\n", g_ao_frames, g_ao_played, g_ao_busy_max);
    fprintf(f, "mert_created=%d mert_init=%d mert_set=%d process_duplex=%ld "
                "process_record=%ld mert_destroyed=%d\n",
            g_mert_created, g_mert_init, g_mert_set, g_process_duplex, g_process_record,
            g_mert_destroyed);
    if (g_lag_count > 0) {
        double mean = (double)g_lag_sum / g_lag_count;
        double variance = (double)g_lag_sq_sum / g_lag_count - mean * mean;

        fprintf(f, "lag_mean_ms=%.2f lag_std_ms=%.2f lag_n=%ld lag_skipped=%ld residual=%.3f\n",
                mean * 1000.0 / g_rate,
                (variance > 0.0 ? sqrt(variance) : 0.0) * 1000.0 / g_rate,
                g_lag_count, g_lag_skipped,
                g_mic_energy > 0 ? (double)g_out_energy / (double)g_mic_energy : 0.0);
    } else {
        fprintf(f, "lag_mean_ms=NA lag_std_ms=NA lag_n=0 lag_skipped=%ld residual=NA\n",
                g_lag_skipped);
    }
    if (f != stdout) {
        fclose(f);
    }
}

__attribute__((constructor)) static void stub_init(void)
{
    pthread_attr_t attr;
    pthread_t tid;
    int i;

    g_frame_us = env_int("STUB_FRAME_US", 8000);
    g_tick_us = g_frame_us / 4;
    g_sdk_frame_bytes = env_int("STUB_SDK_FRAME_BYTES", 0);
    g_ao_latency_frames = env_int("STUB_AO_LATENCY_FRAMES", 2);
    g_play_start_frames = env_int("STUB_PLAY_START_FRAMES", 0);
    g_ac_delay_samples = env_int("STUB_AC_DELAY_MS", 5) * 16;
    g_sdk_ref_err_samples = env_int("STUB_SDK_REF_ERR_MS", 0) * 16;
    g_poll_fail_every = env_int("STUB_POLL_FAIL_EVERY", 0);
    g_process_us = env_int("STUB_PROCESS_US", 0);
    g_mert_version = getenv("STUB_MERT_VERSION");
    g_debug_lag = env_int("STUB_DEBUG_LAG", 0);
    for (i = 0; i < SPK_HIST_SAMPLES; i++) {
        g_spk_pos[i] = -1;
    }
    atexit(write_report);

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&tid, &attr, device_loop, NULL) != 0) {
        fprintf(stderr, "stub: cannot start the device thread\n");
        exit(2);
    }
}
