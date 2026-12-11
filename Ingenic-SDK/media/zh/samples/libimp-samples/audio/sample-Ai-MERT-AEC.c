/*
 * sample-Ai-MERT-AEC.c
 *
 * 板端 MERT 0.2.x 录音 sample：从 IMP AI 采集模拟 mic，送 MERT pipeline 处理后保存为 PCM。
 * 流程仿照 SDK 的 samples/libimp-samples/audio/sample-Ai-AEC.c，
 * 用 MERT（AIAEC -> AIANR -> EQ -> DRC -> AGC）替换 IMP 内置的 webrtc AEC/NS/AGC。
 *
 * Board sample for MERT 0.2.x: capture the analog mic through IMP AI, run the MERT
 * pipeline on the TNPU and save the result as PCM. The flow follows
 * sample-Ai-AEC.c; the IMP built-in webrtc AEC/NS/AGC are replaced by MERT.
 *
 *   duplex (default)  1. record ./test_for_play.pcm from the mic (skipped with --play)
 *                     2. play it on AO while AI captures mic + reference frames,
 *                        MERT duplex pipeline -> ./test_aec_record.pcm
 *   record            mic -> MERT record pipeline (AIANR -> EQ -> DRC -> AGC)
 *                                -> ./test_aec_record.pcm
 *
 * PCM: mono, s16le, 40 ms per MERT frame (640 samples at 16 kHz, 320 at 8 kHz).
 *
 * 编译：在本目录执行 make sample-Ai-MERT-AEC。MERT 的头文件和静态库在 mert/ 下，
 * 由 Makefile 里的规则链入；模型和运行方法见 README-MERT.md。
 */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <imp/imp_audio.h>

#include "mert.h"
#include "version.h"

#define TAG "sample-Ai-MERT-AEC"

#define SAMPLE_LOGE(fmt, ...) fprintf(stderr, "[ERROR] " TAG ": " fmt, ##__VA_ARGS__)
#define SAMPLE_LOGW(fmt, ...) fprintf(stdout, "[WARN] " TAG ": " fmt, ##__VA_ARGS__)
#define SAMPLE_LOGS(fmt, ...) fprintf(stdout, "[INFO] " fmt, ##__VA_ARGS__)

#ifndef MERT_AEC_16K_FRAME_MS
#define MERT_AEC_16K_FRAME_MS 40
#endif

#if MERT_AEC_16K_FRAME_MS != 40
#error "Unsupported MERT_AEC_16K_FRAME_MS. Only 40 is supported."
#endif

/* 模拟麦克风 audioDevId = 1；AO 只支持设备 0 通道 0 */
#define AI_DEV_ID 1
#define AI_CHN_ID 0
#define AO_DEV_ID 0
#define AO_CHN_ID 0

#define AI_FRM_NUM 40
#define AI_USR_FRM_DEPTH 40
#define AO_FRM_NUM 20

#define AUDIO_RECORD_NUM 400 /* 40 ms 一帧，400 帧 = 16 s，与 sample-Ai-AEC.c 相同 */
#define AUDIO_RECORD_FILE_FOR_PLAY "./test_for_play.pcm"
#define AUDIO_RECORD_FILE "./test_aec_record.pcm"

#define FRAME_MS 40
#define MAX_FRAME_SAMPLES 640 /* 16000 Hz * 40 ms */

#define DEFAULT_MODEL_FILE "model_16k_1280.mgk"
#define FALLBACK_MODEL_PATH "./model.mgk"
/* 下面两个宏只在主机侧自测（hosttest/ 目录下执行 make）时被覆盖 */
#ifndef TNPU_DEV_NODE
#define TNPU_DEV_NODE "/dev/ingenic-npu"
#endif

#define AI_VOL_DEFAULT 60
#define AI_GAIN_DEFAULT 31
#define AO_VOL_DEFAULT 60
#define AO_GAIN_DEFAULT 31

#define POLL_TIMEOUT_MS 1000
#ifndef AI_TEARDOWN_SETTLE_S
#define AI_TEARDOWN_SETTLE_S 3 /* 与 sample-Ai-AEC.c 相同，DisableChn 前的等待 */
#endif
#define STATS_INTERVAL_FRAMES 25 /* 每秒打印一次处理耗时 */
#define PLAY_TAIL_MS 1000 /* --frames 0：放音结束后再录 1 s */
#define FAR_RING_FRAMES 64
#define FAR_WAIT_MS 1000 /* --ref ao：等放音线程送来参考帧的最长时间 */
#define READY_WAIT_MS 500

typedef enum {
    MODE_DUPLEX = 0,
    MODE_RECORD,
} sample_mode_t;

typedef enum {
    REF_SOURCE_SDK = 0, /* IMP_AI_GetFrameAndRef 返回的参考帧 */
    REF_SOURCE_AO, /* 本 sample 送往 AO 的 PCM */
} ref_source_t;

typedef struct {
    mert_context_t *context;
    mert_pipeline_t *pipeline;
} mert_runtime_t;

typedef struct {
    int dev_enabled;
    int chn_enabled;
    int ref_enabled;
} ai_state_t;

typedef struct {
    int dev_enabled;
    int chn_enabled;
} ao_state_t;

typedef struct {
    int result;
} thread_result_t;

/* 任意长度的 SDK 帧拼成 g_frame_samples 点的 MERT 帧 */
typedef struct {
    int16_t *mic;
    int16_t *ref;
    int filled;
} frame_acc_t;

typedef struct {
    int16_t *buf;
    int length; /* 采样点数 */
    int pos;
} ref_delay_t;

typedef struct {
    const mert_runtime_t *mert;
    FILE *out_file;
    FILE *mic_file;
    FILE *ref_file;
    ref_delay_t ref_delay;
    frame_acc_t acc;
    int16_t *out_data;
    int bypass;
    unsigned long frame_index;
    long long proc_sum_us;
    long long proc_max_us;
    unsigned long overruns;
    long long win_sum_us;
    long long win_max_us;
    unsigned long win_overruns;
} capture_ctx_t;

typedef struct {
    thread_result_t result;
    const mert_runtime_t *mert;
} capture_arg_t;

static int g_sample_rate = 16000;
static int g_frame_samples = MAX_FRAME_SAMPLES;
static sample_mode_t g_mode = MODE_DUPLEX;
static ref_source_t g_ref_source = REF_SOURCE_SDK;
static int g_ref_delay_ms;
static const char *g_model_path;
static int g_model_path_given;
static const char *g_play_path = AUDIO_RECORD_FILE_FOR_PLAY;
static int g_play_given;
static const char *g_out_path = AUDIO_RECORD_FILE;
static const char *g_mic_dump_path;
static const char *g_ref_dump_path;
static int g_frames = AUDIO_RECORD_NUM;
static int g_eq_enable;
static int g_drc_enable;
static int g_agc_enable;
static int g_ai_vol = AI_VOL_DEFAULT;
static int g_ai_gain = AI_GAIN_DEFAULT;
static int g_ao_vol = AO_VOL_DEFAULT;
static int g_ao_gain = AO_GAIN_DEFAULT;
static int g_no_wait;
static int g_verbose;

/* 线程之间、以及信号处理函数与线程之间共享的标志。
 * MIPS32 上 FLAG_LOAD/FLAG_STORE 就是普通的 32 位读写，不产生锁和函数调用。 */
typedef sig_atomic_t flag_t;
#define FLAG_LOAD(flag) __atomic_load_n(&(flag), __ATOMIC_RELAXED)
#define FLAG_STORE(flag, value) __atomic_store_n(&(flag), (value), __ATOMIC_RELAXED)

static flag_t g_stop; /* Ctrl+C */
static flag_t g_capture_ready; /* AI 已使能，可以开始放音 */
static pthread_mutex_t g_ready_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_ready_cond = PTHREAD_COND_INITIALIZER;
static flag_t g_capture_done; /* 录音结束，放音线程收尾 */
static flag_t g_play_done;

/* --ref ao：放音线程写入、录音线程读取的参考帧环形队列。
 * mic 第 k 帧固定配对第 k 个送往 AO 的帧，二者相差的时间由第一帧开始播放的时刻决定，
 * 用 --ref-delay-ms 校正。 */
static int16_t *g_far_ring;
static int g_far_head;
static int g_far_count;
static unsigned long g_far_dropped;
static flag_t g_far_finished; /* 放音线程已结束，不会再有参考帧 */
static unsigned long g_far_missing; /* 仅录音线程访问 */
static pthread_mutex_t g_far_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_far_cond = PTHREAD_COND_INITIALIZER;

/* 与 sample/new/sample_aec.c 相同的 EQ 示例曲线 */
static const float gain_db[20] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -2, -3, -3, -3, -3, -2, 0, 0
};

static void print_usage(const char *prog_name)
{
    SAMPLE_LOGS("usage: %s [options]\n"
          "  --mode duplex|record          duplex: play the --play file on AO while MERT AEC records (default)\n"
          "                                record: MERT AIANR -> EQ -> DRC -> AGC only, no AO\n"
          "  --play <pcm>                  PCM played through AO, default %s;\n"
          "                                without this option the file is recorded from the mic first\n"
          "  --out <pcm>                   output PCM, default %s\n"
          "  --frames <n>                  40 ms frames to record, default %d (16 s);\n"
          "                                0 = until Ctrl+C (duplex stops 1 s after playback)\n"
          "  --sample-rate 8000|16000      default 16000\n"
          "  --model-path <file|@resv|@resv:name>\n"
          "                                default %s next to this program, else ./model.mgk;\n"
          "                                \"\" bypasses AEC/AIANR\n"
          "  --ref sdk|ao                  far-end reference of the duplex pipeline:\n"
          "                                sdk: reference frames from IMP_AI_GetFrameAndRef (default)\n"
          "                                ao : the PCM this program sends to AO\n"
          "  --ref-delay-ms <n>            extra delay applied to the reference, default 0\n"
          "  --save-mic <pcm>              also save the raw mic PCM fed to MERT\n"
          "  --save-ref <pcm>              also save the reference PCM fed to MERT (duplex only)\n"
          "  --eq-enable 0|1 --drc-enable 0|1 --agc-enable 0|1     default 0\n"
          "  --ai-vol n  --ai-gain n       default %d / %d\n"
          "  --ao-vol n --ao-gain n        default %d / %d\n"
          "  --no-wait                     do not wait for a key before each step\n"
          "  --verbose                     print every frame's process time and the AO queue state\n"
          "  -h, --help\n",
          prog_name, AUDIO_RECORD_FILE_FOR_PLAY, AUDIO_RECORD_FILE, AUDIO_RECORD_NUM,
          DEFAULT_MODEL_FILE, AI_VOL_DEFAULT, AI_GAIN_DEFAULT, AO_VOL_DEFAULT,
          AO_GAIN_DEFAULT);
}

static int parse_int(const char *text, int min, int max, int *value)
{
    char *end = NULL;
    long parsed;

    if (text == NULL || value == NULL) {
        return -1;
    }

    parsed = strtol(text, &end, 10);
    if (text[0] == '\0' || end == NULL || *end != '\0' || parsed < min || parsed > max) {
        return -1;
    }

    *value = (int)parsed;
    return 0;
}

/* 返回 0 成功，1 显示帮助，-1 参数错误 */
static int parse_args(int argc, char **argv)
{
    int argi;

    for (argi = 1; argi < argc; ++argi) {
        const char *arg = argv[argi];
        const char *value = argi + 1 < argc ? argv[argi + 1] : NULL;

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            return 1;
        } else if (strcmp(arg, "--mode") == 0) {
            if (value == NULL) {
                break;
            }
            ++argi;
            if (strcmp(value, "duplex") == 0) {
                g_mode = MODE_DUPLEX;
            } else if (strcmp(value, "record") == 0) {
                g_mode = MODE_RECORD;
            } else {
                break;
            }
        } else if (strcmp(arg, "--ref") == 0) {
            if (value == NULL) {
                break;
            }
            ++argi;
            if (strcmp(value, "sdk") == 0) {
                g_ref_source = REF_SOURCE_SDK;
            } else if (strcmp(value, "ao") == 0) {
                g_ref_source = REF_SOURCE_AO;
            } else {
                break;
            }
        } else if (strcmp(arg, "--play") == 0 || strcmp(arg, "--out") == 0 ||
                   strcmp(arg, "--model-path") == 0 || strcmp(arg, "--save-mic") == 0 ||
                   strcmp(arg, "--save-ref") == 0) {
            if (value == NULL) {
                break;
            }
            ++argi;
            if (strcmp(arg, "--play") == 0) {
                g_play_path = value;
                g_play_given = 1;
            } else if (strcmp(arg, "--out") == 0) {
                g_out_path = value;
            } else if (strcmp(arg, "--model-path") == 0) {
                g_model_path = value;
                g_model_path_given = 1;
            } else if (strcmp(arg, "--save-mic") == 0) {
                g_mic_dump_path = value;
            } else {
                g_ref_dump_path = value;
            }
        } else if (strcmp(arg, "--frames") == 0) {
            if (parse_int(value, 0, 100000000, &g_frames) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--sample-rate") == 0) {
            if (parse_int(value, 1, 192000, &g_sample_rate) != 0 ||
                (g_sample_rate != 8000 && g_sample_rate != 16000)) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--ref-delay-ms") == 0) {
            if (parse_int(value, 0, 10000, &g_ref_delay_ms) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--eq-enable") == 0) {
            if (parse_int(value, 0, 1, &g_eq_enable) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--drc-enable") == 0) {
            if (parse_int(value, 0, 1, &g_drc_enable) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--agc-enable") == 0) {
            if (parse_int(value, 0, 1, &g_agc_enable) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--ai-vol") == 0) {
            if (parse_int(value, -30, 120, &g_ai_vol) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--ai-gain") == 0) {
            if (parse_int(value, 0, 31, &g_ai_gain) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--ao-vol") == 0) {
            if (parse_int(value, -30, 120, &g_ao_vol) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--ao-gain") == 0) {
            if (parse_int(value, 0, 31, &g_ao_gain) != 0) {
                break;
            }
            ++argi;
        } else if (strcmp(arg, "--no-wait") == 0) {
            g_no_wait = 1;
        } else if (strcmp(arg, "--verbose") == 0) {
            g_verbose = 1;
        } else {
            break;
        }
    }

    if (argi < argc) {
        if (argi > 0 && strncmp(argv[argi], "--", 2) != 0) {
            SAMPLE_LOGE("invalid value for %s: %s\n", argv[argi - 1], argv[argi]);
        } else {
            SAMPLE_LOGE("invalid or incomplete option: %s\n", argv[argi]);
        }
        return -1;
    }

    g_frame_samples = g_sample_rate * FRAME_MS / 1000;
    return 0;
}

static void stop_handler(int signo)
{
    (void)signo;
    FLAG_STORE(g_stop, 1);
}

/* 不带 SA_RESTART：Ctrl+C 可以打断 getchar() 和 IMP 的阻塞调用 */
static void install_signal_handlers(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = stop_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

static long long sample_time_us(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }

    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

static int version_check(void)
{
    const char *runtime_version = mert_get_version();

    if (runtime_version == NULL || strcmp(runtime_version, MERT_SDK_VERSION) != 0) {
        SAMPLE_LOGE("MERT version mismatch: header=%s runtime=%s\n",
                    MERT_SDK_VERSION,
                    runtime_version != NULL ? runtime_version : "(null)");
        return -1;
    }

    SAMPLE_LOGS("MERT version: %s\n", runtime_version);
    return 0;
}

static const char *sample_status_to_string(int status)
{
    switch (status) {
    case MERT_OK:
        return "MERT_OK";
    case MERT_ERR_INVALID_ARG:
        return "MERT_ERR_INVALID_ARG";
    case MERT_ERR_NO_MEMORY:
        return "MERT_ERR_NO_MEMORY";
    case MERT_ERR_BAD_STATE:
        return "MERT_ERR_BAD_STATE";
    case MERT_ERR_UNSUPPORTED:
        return "MERT_ERR_UNSUPPORTED";
    case MERT_ERR_PIPELINE_INVALID:
        return "MERT_ERR_PIPELINE_INVALID";
    case MERT_ERR_MODULE_INIT_FAIL:
        return "MERT_ERR_MODULE_INIT_FAIL";
    case MERT_ERR_MODULE_RUN_FAIL:
        return "MERT_ERR_MODULE_RUN_FAIL";
    default:
        return "MERT_ERR_UNKNOWN";
    }
}

/* 未指定 --model-path 时优先用可执行文件同目录的模型 */
static const char *resolve_model_path(char *buf, size_t size)
{
    char *slash;
    ssize_t len;

    if (g_model_path_given) {
        return g_model_path; /* 空字符串表示 bypass */
    }
    if (g_sample_rate != 16000) {
        return FALLBACK_MODEL_PATH; /* 包内只有 16k 模型 */
    }

    len = readlink("/proc/self/exe", buf, size - 1);
    if (len > 0) {
        buf[len] = '\0';
        slash = strrchr(buf, '/');
        if (slash != NULL) {
            snprintf(slash + 1, size - (size_t)(slash + 1 - buf), "%s", DEFAULT_MODEL_FILE);
            if (access(buf, R_OK) == 0) {
                return buf;
            }
        }
    }

    return FALLBACK_MODEL_PATH;
}

static int check_model_ready(const char *model_path)
{
    if (model_path[0] == '\0') {
        SAMPLE_LOGW("model_path is empty: AIAEC/AIANR run in bypass\n");
        return 0;
    }

    if (access(TNPU_DEV_NODE, R_OK | W_OK) != 0) {
        SAMPLE_LOGE("%s is not accessible: %s. Load the TNPU driver first, e.g. insmod /lib/tnpu.ko\n",
                    TNPU_DEV_NODE, strerror(errno));
        return -1;
    }

    if (model_path[0] != '@' && access(model_path, R_OK) != 0) {
        SAMPLE_LOGE("model file is not readable: %s (use --model-path)\n", model_path);
        return -1;
    }

    return 0;
}

static void mert_release(mert_runtime_t *runtime)
{
    if (runtime->pipeline != NULL) {
        mert_pipeline_destroy(runtime->pipeline);
        runtime->pipeline = NULL;
    }
    if (runtime->context != NULL) {
        mert_context_destroy(runtime->context);
        runtime->context = NULL;
    }
}

/* 模块参数与 sample/new/sample_aec.c 相同 */
static int mert_setup(mert_runtime_t *runtime, const char *model_path)
{
    mert_config_t config;
    mert_drc_param_t drc_param;
    mert_eq_param_t eq_param;
    mert_agc_param_t agc_param;
    long long start_us;
    int status;
    int i;

    memset(runtime, 0, sizeof(*runtime));
    memset(&config, 0, sizeof(config));
    config.sample_rate_hz = g_sample_rate;
    config.frame_size = g_frame_samples;
    config.num_channels = 1;
    config.model_path = model_path;

    runtime->context = mert_context_create(&config);
    if (runtime->context == NULL) {
        SAMPLE_LOGE("mert_context_create failed\n");
        goto fail;
    }

    runtime->pipeline = mert_pipeline_create(runtime->context,
        g_mode == MODE_DUPLEX ? MERT_PIPELINE_TYPE_DUPLEX : MERT_PIPELINE_TYPE_RECORD);
    if (runtime->pipeline == NULL) {
        SAMPLE_LOGE("mert_pipeline_create failed\n");
        goto fail;
    }

    start_us = sample_time_us();
    status = mert_pipeline_init(runtime->pipeline);
    if (status != MERT_OK) {
        SAMPLE_LOGE("mert_pipeline_init failed: %s\n", sample_status_to_string(status));
        goto fail;
    }
    SAMPLE_LOGS("MERT pipeline init: %lld ms (model: %s)\n",
                (sample_time_us() - start_us) / 1000, model_path[0] != '\0' ? model_path : "(bypass)");

    memset(&drc_param, 0, sizeof(drc_param));
    drc_param.enable = g_drc_enable;
    drc_param.threshold_low = 500;
    drc_param.threshold_high = 30000;
    drc_param.ratio = 0.7f;
    status = mert_pipeline_set_module_param(runtime->pipeline, MERT_MODULE_DRC,
                                            &drc_param, sizeof(drc_param));
    if (status != MERT_OK) {
        SAMPLE_LOGE("set DRC param failed: %s\n", sample_status_to_string(status));
        goto fail;
    }

    memset(&eq_param, 0, sizeof(eq_param));
    eq_param.enable = g_eq_enable;
    eq_param.type = MERT_EQ_TYPE_LINEAR;
    eq_param.gain_count = 20;
    eq_param.freq_low_hz = 5000;
    eq_param.freq_high_hz = 8000;
    for (i = 0; i < 20; ++i) {
        eq_param.gain_db[i] = gain_db[i];
    }
    status = mert_pipeline_set_module_param(runtime->pipeline, MERT_MODULE_EQ,
                                            &eq_param, sizeof(eq_param));
    if (status != MERT_OK) {
        SAMPLE_LOGE("set EQ param failed: %s\n", sample_status_to_string(status));
        goto fail;
    }

    memset(&agc_param, 0, sizeof(agc_param));
    agc_param.enable = g_agc_enable;
    agc_param.mode = MERT_AGC_MODE_ADAPTIVE_DIGITAL;
    agc_param.max_gain_db = 40;
    agc_param.limiter_enabled = 1;
    agc_param.target_level_dbfs = 3;
    status = mert_pipeline_set_module_param(runtime->pipeline, MERT_MODULE_AGC,
                                            &agc_param, sizeof(agc_param));
    if (status != MERT_OK) {
        SAMPLE_LOGE("set AGC param failed: %s\n", sample_status_to_string(status));
        goto fail;
    }

    return 0;

fail:
    mert_release(runtime);
    return -1;
}

static void ai_teardown(ai_state_t *state)
{
    if (state->ref_enabled) {
        if (IMP_AI_DisableAecRefFrame(AI_DEV_ID, AI_CHN_ID, AO_DEV_ID, AO_CHN_ID) != 0) {
            SAMPLE_LOGE("IMP_AI_DisableAecRefFrame failed\n");
        }
        state->ref_enabled = 0;
    }
    if (state->chn_enabled) {
        sleep(AI_TEARDOWN_SETTLE_S);
        if (IMP_AI_DisableChn(AI_DEV_ID, AI_CHN_ID) != 0) {
            SAMPLE_LOGE("Audio channel disable error\n");
        }
        state->chn_enabled = 0;
    }
    if (state->dev_enabled) {
        if (IMP_AI_Disable(AI_DEV_ID) != 0) {
            SAMPLE_LOGE("Audio device disable error\n");
        }
        state->dev_enabled = 0;
    }
}

static int ai_setup(ai_state_t *state, int with_ref)
{
    IMPAudioIOAttr attr;
    IMPAudioIChnParam chn_param;
    int vol = g_ai_vol;
    int gain = g_ai_gain;
    int ret;

    /* Step.1 设置AI设备的公共属性 */
    /* Step.1 set public attribute of AI device */
    memset(&attr, 0, sizeof(attr));
    attr.samplerate = (IMPAudioSampleRate)g_sample_rate;
    attr.bitwidth = AUDIO_BIT_WIDTH_16;
    attr.soundmode = AUDIO_SOUND_MODE_MONO;
    attr.frmNum = AI_FRM_NUM;
    attr.numPerFrm = g_frame_samples; /* 与 MERT 帧长一致：640 / 320 点 */
    attr.chnCnt = 1;
    ret = IMP_AI_SetPubAttr(AI_DEV_ID, &attr);
    if (ret != 0) {
        SAMPLE_LOGE("set ai %d attr err: %d\n", AI_DEV_ID, ret);
        return -1;
    }

    memset(&attr, 0, sizeof(attr));
    if (IMP_AI_GetPubAttr(AI_DEV_ID, &attr) == 0) {
        SAMPLE_LOGS("Audio In GetPubAttr samplerate : %d\n", (int)attr.samplerate);
        SAMPLE_LOGS("Audio In GetPubAttr   bitwidth : %d\n", (int)attr.bitwidth);
        SAMPLE_LOGS("Audio In GetPubAttr  soundmode : %d\n", (int)attr.soundmode);
        SAMPLE_LOGS("Audio In GetPubAttr     frmNum : %d\n", attr.frmNum);
        SAMPLE_LOGS("Audio In GetPubAttr  numPerFrm : %d\n", attr.numPerFrm);
        SAMPLE_LOGS("Audio In GetPubAttr     chnCnt : %d\n", attr.chnCnt);
    }

    /* Step.2 启用AI设备 */
    /* Step.2 enable AI device */
    ret = IMP_AI_Enable(AI_DEV_ID);
    if (ret != 0) {
        SAMPLE_LOGE("enable ai %d err: %d\n", AI_DEV_ID, ret);
        return -1;
    }
    state->dev_enabled = 1;

    /* Step.3 设置AI设备的音频通道属性 */
    /* Step.3 set audio channel attribute of AI device */
    memset(&chn_param, 0, sizeof(chn_param));
    chn_param.usrFrmDepth = AI_USR_FRM_DEPTH;
    chn_param.aecChn = AUDIO_AEC_CHANNEL_FIRST_LEFT;
    ret = IMP_AI_SetChnParam(AI_DEV_ID, AI_CHN_ID, &chn_param);
    if (ret != 0) {
        SAMPLE_LOGE("set ai %d channel %d attr err: %d\n", AI_DEV_ID, AI_CHN_ID, ret);
        goto fail;
    }

    memset(&chn_param, 0, sizeof(chn_param));
    if (IMP_AI_GetChnParam(AI_DEV_ID, AI_CHN_ID, &chn_param) == 0) {
        SAMPLE_LOGS("Audio In GetChnParam usrFrmDepth : %d\n", chn_param.usrFrmDepth);
    }

    /* Step.4 启用AI通道 */
    /* Step.4 enable AI channel */
    ret = IMP_AI_EnableChn(AI_DEV_ID, AI_CHN_ID);
    if (ret != 0) {
        SAMPLE_LOGE("Audio Record enable channel failed\n");
        goto fail;
    }
    state->chn_enabled = 1;

    /* Step.5 使能参考帧获取：SDK 返回与 mic 帧对齐的播放参考帧 */
    /* Step.5 enable AEC reference frame path */
    if (with_ref) {
        ret = IMP_AI_EnableAecRefFrame(AI_DEV_ID, AI_CHN_ID, AO_DEV_ID, AO_CHN_ID);
        if (ret != 0) {
            SAMPLE_LOGE("IMP_AI_EnableAecRefFrame failed: %d\n", ret);
            goto fail;
        }
        state->ref_enabled = 1;
    }

    /* Step.6 设置音频通道音量 */
    /* Step.6 Set the audio channel volume */
    ret = IMP_AI_SetVol(AI_DEV_ID, AI_CHN_ID, g_ai_vol);
    if (ret != 0) {
        SAMPLE_LOGE("Audio Record set volume failed\n");
        goto fail;
    }
    if (IMP_AI_GetVol(AI_DEV_ID, AI_CHN_ID, &vol) != 0) {
        SAMPLE_LOGE("Audio Record get volume failed\n");
        goto fail;
    }
    SAMPLE_LOGS("Audio In GetVol    vol : %d\n", vol);

    /* Step.7 设置音频通道增益 */
    /* Step.7 Set the audio channel gain */
    ret = IMP_AI_SetGain(AI_DEV_ID, AI_CHN_ID, g_ai_gain);
    if (ret != 0) {
        SAMPLE_LOGE("Audio Record Set Gain failed\n");
        goto fail;
    }
    if (IMP_AI_GetGain(AI_DEV_ID, AI_CHN_ID, &gain) != 0) {
        SAMPLE_LOGE("Audio Record Get Gain failed\n");
        goto fail;
    }
    SAMPLE_LOGS("Audio In GetGain    gain : %d\n", gain);

    return 0;

fail:
    ai_teardown(state);
    return -1;
}

static void ao_teardown(ao_state_t *state)
{
    if (state->chn_enabled) {
        if (IMP_AO_DisableChn(AO_DEV_ID, AO_CHN_ID) != 0) {
            SAMPLE_LOGE("Audio channel disable error\n");
        }
        state->chn_enabled = 0;
    }
    if (state->dev_enabled) {
        if (IMP_AO_Disable(AO_DEV_ID) != 0) {
            SAMPLE_LOGE("Audio device disable error\n");
        }
        state->dev_enabled = 0;
    }
}

static int ao_setup(ao_state_t *state)
{
    IMPAudioIOAttr attr;
    int vol = g_ao_vol;
    int gain = g_ao_gain;
    int ret;

    /* Step.1 设置AO设备的公共属性 */
    /* Step.1 set public attribute of AO device */
    memset(&attr, 0, sizeof(attr));
    attr.samplerate = (IMPAudioSampleRate)g_sample_rate;
    attr.bitwidth = AUDIO_BIT_WIDTH_16;
    attr.soundmode = AUDIO_SOUND_MODE_MONO;
    attr.frmNum = AO_FRM_NUM;
    attr.numPerFrm = g_frame_samples;
    attr.chnCnt = 1;
    ret = IMP_AO_SetPubAttr(AO_DEV_ID, &attr);
    if (ret != 0) {
        SAMPLE_LOGE("set ao %d attr err: %d\n", AO_DEV_ID, ret);
        return -1;
    }

    memset(&attr, 0, sizeof(attr));
    if (IMP_AO_GetPubAttr(AO_DEV_ID, &attr) == 0) {
        SAMPLE_LOGS("Audio Out GetPubAttr samplerate:%d\n", (int)attr.samplerate);
        SAMPLE_LOGS("Audio Out GetPubAttr   bitwidth:%d\n", (int)attr.bitwidth);
        SAMPLE_LOGS("Audio Out GetPubAttr  soundmode:%d\n", (int)attr.soundmode);
        SAMPLE_LOGS("Audio Out GetPubAttr     frmNum:%d\n", attr.frmNum);
        SAMPLE_LOGS("Audio Out GetPubAttr  numPerFrm:%d\n", attr.numPerFrm);
        SAMPLE_LOGS("Audio Out GetPubAttr     chnCnt:%d\n", attr.chnCnt);
    }

    /* Step.2 启用AO设备 */
    /* Step.2 enable AO device */
    ret = IMP_AO_Enable(AO_DEV_ID);
    if (ret != 0) {
        SAMPLE_LOGE("enable ao %d err\n", AO_DEV_ID);
        return -1;
    }
    state->dev_enabled = 1;

    /* Step.3 启用AO通道 */
    /* Step.3 enable AO channel */
    ret = IMP_AO_EnableChn(AO_DEV_ID, AO_CHN_ID);
    if (ret != 0) {
        SAMPLE_LOGE("Audio play enable channel failed\n");
        goto fail;
    }
    state->chn_enabled = 1;

    /* Step.4 设置音频通道音量 */
    /* Step.4 Set the audio channel volume */
    ret = IMP_AO_SetVol(AO_DEV_ID, AO_CHN_ID, g_ao_vol);
    if (ret != 0) {
        SAMPLE_LOGE("Audio Play set volume failed\n");
        goto fail;
    }
    if (IMP_AO_GetVol(AO_DEV_ID, AO_CHN_ID, &vol) != 0) {
        SAMPLE_LOGE("Audio Play get volume failed\n");
        goto fail;
    }
    SAMPLE_LOGS("Audio Out GetVol    vol:%d\n", vol);

    /* Step.5 设置音频通道增益 */
    /* Step.5 Set the audio channel gain */
    ret = IMP_AO_SetGain(AO_DEV_ID, AO_CHN_ID, g_ao_gain);
    if (ret != 0) {
        SAMPLE_LOGE("Audio Play Set Gain failed\n");
        goto fail;
    }
    if (IMP_AO_GetGain(AO_DEV_ID, AO_CHN_ID, &gain) != 0) {
        SAMPLE_LOGE("Audio Play Get Gain failed\n");
        goto fail;
    }
    SAMPLE_LOGS("Audio Out GetGain    gain : %d\n", gain);

    return 0;

fail:
    ao_teardown(state);
    return -1;
}

/* 录音线程：AI 就绪后唤醒放音线程。放音相对录音的起点由此确定，--ref ao 的对齐可复现 */
static void signal_capture_ready(void)
{
    pthread_mutex_lock(&g_ready_lock);
    FLAG_STORE(g_capture_ready, 1);
    pthread_cond_broadcast(&g_ready_cond);
    pthread_mutex_unlock(&g_ready_lock);
}

/* 放音线程：等待录音线程就绪。返回 0 就绪，1 录音已结束或用户中止 */
static int wait_capture_ready(void)
{
    struct timespec deadline;
    int ready;

    pthread_mutex_lock(&g_ready_lock);
    while (!FLAG_LOAD(g_capture_ready) && !FLAG_LOAD(g_stop) && !FLAG_LOAD(g_capture_done)) {
        /* 定时醒来重新检查 g_stop（信号处理函数不能唤醒条件变量） */
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_nsec += READY_WAIT_MS * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_nsec -= 1000000000L;
            deadline.tv_sec++;
        }
        pthread_cond_timedwait(&g_ready_cond, &g_ready_lock, &deadline);
    }
    ready = FLAG_LOAD(g_capture_ready) ? 0 : 1;
    pthread_mutex_unlock(&g_ready_lock);
    return ready;
}

static int far_ring_init(void)
{
    g_far_head = 0;
    g_far_count = 0;
    g_far_dropped = 0;
    g_far_missing = 0;
    FLAG_STORE(g_far_finished, 0);
    g_far_ring = (int16_t *)malloc((size_t)FAR_RING_FRAMES * g_frame_samples * sizeof(int16_t));
    if (g_far_ring == NULL) {
        SAMPLE_LOGE("malloc far ring failed\n");
        return -1;
    }
    return 0;
}

static void far_ring_release(void)
{
    free(g_far_ring);
    g_far_ring = NULL;
}

static void far_ring_push(const int16_t *frame)
{
    int tail;

    pthread_mutex_lock(&g_far_lock);
    if (g_far_count == FAR_RING_FRAMES) {
        /* 录音线程落后太多：丢弃最旧的一帧 */
        g_far_head = (g_far_head + 1) % FAR_RING_FRAMES;
        g_far_count--;
        g_far_dropped++;
    }
    tail = (g_far_head + g_far_count) % FAR_RING_FRAMES;
    memcpy(g_far_ring + (size_t)tail * g_frame_samples, frame,
           (size_t)g_frame_samples * sizeof(int16_t));
    g_far_count++;
    pthread_cond_broadcast(&g_far_cond);
    pthread_mutex_unlock(&g_far_lock);
}

/* 放音线程结束（放完、出错或没能启动）后调用：唤醒还在等参考帧的录音线程 */
static void far_ring_finish(void)
{
    pthread_mutex_lock(&g_far_lock);
    FLAG_STORE(g_far_finished, 1);
    pthread_cond_broadcast(&g_far_cond);
    pthread_mutex_unlock(&g_far_lock);
}

static unsigned long far_ring_dropped(void)
{
    unsigned long dropped;

    pthread_mutex_lock(&g_far_lock);
    dropped = g_far_dropped;
    pthread_mutex_unlock(&g_far_lock);
    return dropped;
}

/* 取下一个送往 AO 的帧。放音线程启动得比第一帧 mic 晚时先等它，否则参考帧会整体错后；
 * 放音已结束（或等待超时）时输出静音。 */
static void far_ring_pop(int16_t *frame)
{
    struct timespec deadline;
    int got = 0;

    pthread_mutex_lock(&g_far_lock);
    if (g_far_count == 0 && !FLAG_LOAD(g_far_finished) && !FLAG_LOAD(g_stop)) {
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_sec += FAR_WAIT_MS / 1000;
        deadline.tv_nsec += (long)(FAR_WAIT_MS % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_nsec -= 1000000000L;
            deadline.tv_sec++;
        }
        while (g_far_count == 0 && !FLAG_LOAD(g_far_finished) && !FLAG_LOAD(g_stop)) {
            if (pthread_cond_timedwait(&g_far_cond, &g_far_lock, &deadline) == ETIMEDOUT) {
                break;
            }
        }
        if (g_far_count == 0 && !FLAG_LOAD(g_far_finished) && !FLAG_LOAD(g_stop) &&
            g_far_missing++ % STATS_INTERVAL_FRAMES == 0) {
            SAMPLE_LOGW("no far-end frame within %d ms, far-end is fed with silence\n",
                        FAR_WAIT_MS);
        }
    }
    if (g_far_count > 0) {
        memcpy(frame, g_far_ring + (size_t)g_far_head * g_frame_samples,
               (size_t)g_frame_samples * sizeof(int16_t));
        g_far_head = (g_far_head + 1) % FAR_RING_FRAMES;
        g_far_count--;
        got = 1;
    }
    pthread_mutex_unlock(&g_far_lock);
    if (!got) {
        memset(frame, 0, (size_t)g_frame_samples * sizeof(int16_t));
    }
}

static int ref_delay_init(ref_delay_t *delay, int delay_ms)
{
    delay->length = g_sample_rate * delay_ms / 1000;
    delay->pos = 0;
    delay->buf = NULL;
    if (delay->length <= 0) {
        delay->length = 0;
        return 0;
    }

    delay->buf = (int16_t *)calloc((size_t)delay->length, sizeof(int16_t));
    if (delay->buf == NULL) {
        SAMPLE_LOGE("malloc ref delay failed\n");
        return -1;
    }
    return 0;
}

/* 就地延时：frame 变为 length 个采样点之前的那一段 */
static void ref_delay_apply(ref_delay_t *delay, int16_t *frame, int samples)
{
    int i;

    if (delay->buf == NULL) {
        return;
    }

    for (i = 0; i < samples; ++i) {
        int16_t delayed = delay->buf[delay->pos];

        delay->buf[delay->pos] = frame[i];
        delay->pos = (delay->pos + 1) % delay->length;
        frame[i] = delayed;
    }
}

/* 处理一帧 MERT 数据并保存 */
static int process_frame(capture_ctx_t *ctx)
{
    mert_frame_t capture;
    mert_frame_t render;
    mert_frame_t output;
    size_t frame_bytes = (size_t)g_frame_samples * sizeof(int16_t);
    long long cost_us;
    int status;

    if (g_mode == MODE_DUPLEX) {
        if (g_ref_source == REF_SOURCE_AO) {
            far_ring_pop(ctx->acc.ref);
        }
        ref_delay_apply(&ctx->ref_delay, ctx->acc.ref, g_frame_samples);
    }

    if (ctx->bypass) {
        memcpy(ctx->out_data, ctx->acc.mic, frame_bytes);
    } else {
        memset(&capture, 0, sizeof(capture));
        memset(&render, 0, sizeof(render));
        memset(&output, 0, sizeof(output));
        capture.data = ctx->acc.mic;
        render.data = ctx->acc.ref;
        output.data = ctx->out_data;

        cost_us = sample_time_us();
        if (g_mode == MODE_DUPLEX) {
            status = mert_duplex_pipeline_process(ctx->mert->pipeline, &capture, &render, &output);
        } else {
            status = mert_record_pipeline_process(ctx->mert->pipeline, &capture, &output);
        }
        cost_us = sample_time_us() - cost_us;

        if (status != MERT_OK) {
            SAMPLE_LOGE("pipeline process failed at frame %lu: %s\n",
                        ctx->frame_index, sample_status_to_string(status));
            return -1;
        }

        if (g_verbose) {
            SAMPLE_LOGS("frame %lu process time: %lld us\n", ctx->frame_index, cost_us);
        }
        ctx->proc_sum_us += cost_us;
        ctx->win_sum_us += cost_us;
        if (cost_us > ctx->proc_max_us) {
            ctx->proc_max_us = cost_us;
        }
        if (cost_us > ctx->win_max_us) {
            ctx->win_max_us = cost_us;
        }
        if (cost_us > FRAME_MS * 1000LL) {
            ctx->overruns++;
            ctx->win_overruns++;
        }
    }

    if (fwrite(ctx->out_data, 1, frame_bytes, ctx->out_file) != frame_bytes) {
        SAMPLE_LOGE("write output pcm failed\n");
        return -1;
    }
    if (ctx->mic_file != NULL &&
        fwrite(ctx->acc.mic, 1, frame_bytes, ctx->mic_file) != frame_bytes) {
        SAMPLE_LOGE("write mic pcm failed\n");
        return -1;
    }
    if (ctx->ref_file != NULL &&
        fwrite(ctx->acc.ref, 1, frame_bytes, ctx->ref_file) != frame_bytes) {
        SAMPLE_LOGE("write ref pcm failed\n");
        return -1;
    }

    ctx->frame_index++;
    if (!ctx->bypass && ctx->frame_index % STATS_INTERVAL_FRAMES == 0) {
        SAMPLE_LOGS("frame %lu: process avg %lld us, max %lld us, overrun %lu/%d (budget %d us)\n",
                    ctx->frame_index, ctx->win_sum_us / STATS_INTERVAL_FRAMES, ctx->win_max_us,
                    ctx->win_overruns, STATS_INTERVAL_FRAMES, FRAME_MS * 1000);
        ctx->win_sum_us = 0;
        ctx->win_max_us = 0;
        ctx->win_overruns = 0;
    }

    return 0;
}

/* 把 SDK 帧拆分/拼接到 MERT 帧；每凑满一帧调用 process_frame()。
 * ref 为 NULL 时参考帧补 0（--ref ao 时由 far ring 提供）。 */
static int feed_sdk_frame(capture_ctx_t *ctx, const IMPAudioFrame *mic, const IMPAudioFrame *ref)
{
    const uint8_t *mic_data = (const uint8_t *)mic->virAddr;
    const uint8_t *ref_data = ref != NULL ? (const uint8_t *)ref->virAddr : NULL;
    size_t mic_left = (size_t)mic->len;
    size_t ref_left = ref != NULL ? (size_t)ref->len : 0;

    while (mic_left >= sizeof(int16_t)) {
        size_t room = (size_t)(g_frame_samples - ctx->acc.filled) * sizeof(int16_t);
        size_t chunk = mic_left < room ? mic_left : room;
        size_t ref_chunk = chunk < ref_left ? chunk : ref_left;

        memcpy(ctx->acc.mic + ctx->acc.filled, mic_data, chunk);
        if (ref != NULL) {
            memcpy(ctx->acc.ref + ctx->acc.filled, ref_data, ref_chunk);
            memset((uint8_t *)(ctx->acc.ref + ctx->acc.filled) + ref_chunk, 0, chunk - ref_chunk);
        }
        ctx->acc.filled += (int)(chunk / sizeof(int16_t));
        mic_data += chunk;
        mic_left -= chunk;
        ref_data += ref_chunk;
        ref_left -= ref_chunk;

        if (ctx->acc.filled == g_frame_samples) {
            ctx->acc.filled = 0;
            if (process_frame(ctx) != 0) {
                return -1;
            }
        }
    }

    return 0;
}

/* --frames 为 0 时一直录到 Ctrl+C；duplex 模式下放音结束再录 PLAY_TAIL_MS 就停止 */
static int capture_should_continue(unsigned long frame_index, long long *play_done_us)
{
    if (g_frames != 0) {
        return frame_index < (unsigned long)g_frames;
    }
    if (g_mode == MODE_DUPLEX && FLAG_LOAD(g_play_done)) {
        if (*play_done_us == 0) {
            *play_done_us = sample_time_us();
        }
        return (sample_time_us() - *play_done_us) < (long long)PLAY_TAIL_MS * 1000;
    }
    return 1;
}

/* bypass = 1：不经过 MERT，原样保存 mic（用于先录一段播放素材） */
static int capture_run(const mert_runtime_t *mert, int bypass, const char *out_path)
{
    capture_ctx_t ctx;
    ai_state_t ai;
    size_t frame_bytes = (size_t)g_frame_samples * sizeof(int16_t);
    unsigned long poll_failures = 0;
    unsigned long ref_missing = 0;
    long long play_done_us = 0;
    int with_ref = 0;
    int ret = -1;
    int sdk_ret;

    memset(&ctx, 0, sizeof(ctx));
    memset(&ai, 0, sizeof(ai));

    if (!bypass && g_mode == MODE_DUPLEX && g_ref_source == REF_SOURCE_SDK) {
        with_ref = 1;
    }

    ctx.mert = mert;
    ctx.bypass = bypass;
    ctx.out_file = fopen(out_path, "wb");
    if (ctx.out_file == NULL) {
        SAMPLE_LOGE("fopen %s failed: %s\n", out_path, strerror(errno));
        return -1;
    }

    ctx.acc.mic = (int16_t *)malloc(frame_bytes);
    ctx.acc.ref = (int16_t *)malloc(frame_bytes);
    ctx.out_data = (int16_t *)malloc(frame_bytes);
    if (ctx.acc.mic == NULL || ctx.acc.ref == NULL || ctx.out_data == NULL) {
        SAMPLE_LOGE("malloc failed\n");
        goto cleanup;
    }

    if (!bypass) {
        if (g_mic_dump_path != NULL) {
            ctx.mic_file = fopen(g_mic_dump_path, "wb");
            if (ctx.mic_file == NULL) {
                SAMPLE_LOGE("fopen %s failed: %s\n", g_mic_dump_path, strerror(errno));
                goto cleanup;
            }
        }
        if (g_ref_dump_path != NULL && g_mode == MODE_DUPLEX) {
            ctx.ref_file = fopen(g_ref_dump_path, "wb");
            if (ctx.ref_file == NULL) {
                SAMPLE_LOGE("fopen %s failed: %s\n", g_ref_dump_path, strerror(errno));
                goto cleanup;
            }
        }
        if (ref_delay_init(&ctx.ref_delay, g_ref_delay_ms) != 0) {
            goto cleanup;
        }
    }

    /* Step.1 ~ Step.7 设置并启用 AI 通道 */
    /* Step.1 ~ Step.7 set up and enable the AI channel */
    if (ai_setup(&ai, with_ref) != 0) {
        goto cleanup;
    }
    signal_capture_ready();

    /* g_capture_done 由放音线程在出错时置位：没有放音，duplex 录音也随之结束 */
    while (!FLAG_LOAD(g_stop) && !FLAG_LOAD(g_capture_done) &&
           capture_should_continue(ctx.frame_index, &play_done_us)) {
        IMPAudioFrame frm;
        IMPAudioFrame ref;
        const IMPAudioFrame *ref_frame = NULL;

        memset(&frm, 0, sizeof(frm));
        memset(&ref, 0, sizeof(ref));

        /* Step.8 等待录音帧就绪 */
        /* Step.8 wait for an audio record frame */
        sdk_ret = IMP_AI_PollingFrame(AI_DEV_ID, AI_CHN_ID, POLL_TIMEOUT_MS);
        if (sdk_ret != 0) {
            if (poll_failures++ % STATS_INTERVAL_FRAMES == 0) {
                SAMPLE_LOGW("Audio Polling Frame Data error: %d\n", sdk_ret);
            }
        } else {
            poll_failures = 0;
        }

        /* Step.9 获取录音帧（duplex + --ref sdk 时同时取参考帧） */
        /* Step.9 get the audio record frame and its reference */
        if (with_ref) {
            sdk_ret = IMP_AI_GetFrameAndRef(AI_DEV_ID, AI_CHN_ID, &frm, &ref, BLOCK);
        } else {
            sdk_ret = IMP_AI_GetFrame(AI_DEV_ID, AI_CHN_ID, &frm, BLOCK);
        }
        if (sdk_ret != 0) {
            if (FLAG_LOAD(g_stop)) {
                break;
            }
            SAMPLE_LOGE("Audio Get Frame Data error: %d\n", sdk_ret);
            goto cleanup;
        }

        if (frm.virAddr == NULL || frm.len <= 0 || (frm.len % (int)sizeof(int16_t)) != 0) {
            SAMPLE_LOGE("invalid AI frame: virAddr=%p len=%d\n", (const void *)frm.virAddr, frm.len);
            IMP_AI_ReleaseFrame(AI_DEV_ID, AI_CHN_ID, &frm);
            goto cleanup;
        }
        if (with_ref) {
            if (ref.virAddr != NULL && ref.len > 0) {
                ref_frame = &ref;
            } else if (ref_missing++ % STATS_INTERVAL_FRAMES == 0) {
                SAMPLE_LOGW("reference frame is empty, far-end is fed with silence\n");
            }
        }

        /* Step.10 送 MERT 处理并保存 */
        /* Step.10 process the frame with MERT and save it */
        ret = feed_sdk_frame(&ctx, &frm, ref_frame);
        if (ret != 0) {
            ret = -1;
        }

        /* Step.11 释放录音帧 */
        /* Step.11 release the audio record frame */
        if (IMP_AI_ReleaseFrame(AI_DEV_ID, AI_CHN_ID, &frm) != 0) {
            SAMPLE_LOGE("Audio release frame data error\n");
            ret = -1;
        }
        if (ret != 0) {
            goto cleanup;
        }
    }
    ret = 0;

cleanup:
    FLAG_STORE(g_capture_done, 1);
    /* Step.12 ~ Step.14 关闭参考帧、AI 通道和 AI 设备 */
    /* Step.12 ~ Step.14 disable the reference path, the AI channel and the AI device */
    ai_teardown(&ai);

    if (ret != 0) {
        SAMPLE_LOGE("record failed after %lu frames\n", ctx.frame_index);
    } else {
        SAMPLE_LOGS("Record end: %lu frames, %lu ms -> %s\n",
                    ctx.frame_index, ctx.frame_index * FRAME_MS, out_path);
    }
    if (!bypass && ctx.frame_index > 0) {
        SAMPLE_LOGS("MERT process time: avg %lld us, max %lld us, overrun %lu of %lu frames (budget %d us)\n",
                    ctx.proc_sum_us / (long long)ctx.frame_index, ctx.proc_max_us, ctx.overruns,
                    ctx.frame_index, FRAME_MS * 1000);
    }
    if (g_mode == MODE_DUPLEX && g_ref_source == REF_SOURCE_AO && far_ring_dropped() > 0) {
        SAMPLE_LOGW("%lu far-end frames were dropped (recording fell behind playback)\n",
                    far_ring_dropped());
    }

    free(ctx.ref_delay.buf);
    free(ctx.acc.mic);
    free(ctx.acc.ref);
    free(ctx.out_data);
    if (ctx.mic_file != NULL) {
        fclose(ctx.mic_file);
    }
    if (ctx.ref_file != NULL) {
        fclose(ctx.ref_file);
    }
    fclose(ctx.out_file);
    return ret;
}

static void *capture_thread(void *arg)
{
    capture_arg_t *args = (capture_arg_t *)arg;

    args->result.result = capture_run(args->mert, 0, g_out_path);
    return NULL;
}

static void *play_thread(void *arg)
{
    thread_result_t *result = (thread_result_t *)arg;
    IMPAudioOChnState play_status;
    IMPAudioFrame frm;
    unsigned char *buf = NULL;
    FILE *play_file = NULL;
    size_t frame_bytes = (size_t)g_frame_samples * sizeof(int16_t);
    int played_any = 0;
    int ret = -1;

    result->result = -1;

    /* 先开始录音再开始放音 */
    if (wait_capture_ready() != 0) {
        if (g_ref_source == REF_SOURCE_AO) {
            far_ring_finish();
        }
        result->result = 0; /* 录音没能启动，错误由录音线程报告 */
        return NULL;
    }

    buf = (unsigned char *)malloc(frame_bytes);
    if (buf == NULL) {
        SAMPLE_LOGE("malloc audio buf error\n");
        goto out;
    }

    play_file = fopen(g_play_path, "rb");
    if (play_file == NULL) {
        SAMPLE_LOGE("fopen %s failed: %s\n", g_play_path, strerror(errno));
        goto out;
    }

    while (!FLAG_LOAD(g_stop) && !FLAG_LOAD(g_capture_done)) {
        size_t size = fread(buf, 1, frame_bytes, play_file);
        int last = 0;
        int sdk_ret;

        if (size == 0) {
            if (ferror(play_file)) {
                SAMPLE_LOGE("read %s failed\n", g_play_path);
                goto out;
            }
            if (!played_any) {
                SAMPLE_LOGE("play file %s is empty\n", g_play_path);
                goto out;
            }
            break;
        }
        played_any = 1;
        if (size < frame_bytes) {
            /* 文件末尾不足一帧时补 0 */
            memset(buf + size, 0, frame_bytes - size);
            last = 1;
        }

        /* Step.6 发送帧数据 */
        /* Step.6 send frame data */
        memset(&frm, 0, sizeof(frm));
        frm.bitwidth = AUDIO_BIT_WIDTH_16;
        frm.soundmode = AUDIO_SOUND_MODE_MONO;
        frm.virAddr = (uint32_t *)buf;
        frm.len = (int)frame_bytes;
        sdk_ret = IMP_AO_SendFrame(AO_DEV_ID, AO_CHN_ID, &frm, BLOCK);
        if (sdk_ret != 0) {
            if (!FLAG_LOAD(g_stop) && !FLAG_LOAD(g_capture_done)) {
                SAMPLE_LOGE("send Frame Data error: %d\n", sdk_ret);
                goto out;
            }
            break;
        }

        if (g_ref_source == REF_SOURCE_AO) {
            far_ring_push((const int16_t *)buf);
        }

        /* Step.7 查看播放帧状态 */
        /* Step.7 view playback frame status */
        if (g_verbose && IMP_AO_QueryChnStat(AO_DEV_ID, AO_CHN_ID, &play_status) == 0) {
            SAMPLE_LOGS("Play: TotalNum %d, FreeNum %d, BusyNum %d\n",
                        play_status.chnTotalNum, play_status.chnFreeNum, play_status.chnBusyNum);
        }

        if (last) {
            break;
        }
    }

    ret = 0;

out:
    /* Step.8 等待最后音频数据播放完成；录音已结束或 Ctrl+C 时直接丢弃 */
    /* Step.8 wait for the last audio data to finish playing */
    if (ret != 0 || FLAG_LOAD(g_stop) || FLAG_LOAD(g_capture_done)) {
        IMP_AO_ClearChnBuf(AO_DEV_ID, AO_CHN_ID);
    } else if (IMP_AO_FlushChnBuf(AO_DEV_ID, AO_CHN_ID) != 0) {
        SAMPLE_LOGE("IMP_AO_FlushChnBuf error\n");
        ret = -1;
    }
    if (ret != 0) {
        FLAG_STORE(g_capture_done, 1); /* 播放出错：让录音线程一起结束 */
    }
    if (g_ref_source == REF_SOURCE_AO) {
        far_ring_finish();
    }

    if (play_file != NULL) {
        fclose(play_file);
    }
    free(buf);
    FLAG_STORE(g_play_done, 1);
    result->result = ret;
    return NULL;
}

/* 与 sample-Ai-AEC.c 一样，每步开始前等待按键；--no-wait 跳过 */
static void wait_for_key(void)
{
    int ch;

    if (g_no_wait) {
        return;
    }

    SAMPLE_LOGS("Please input any key to continue.\n");
    /* 读掉整行，下一次等待不会立刻返回 */
    do {
        ch = getchar();
    } while (ch != '\n' && ch != EOF);
}

int main(int argc, char **argv)
{
    pthread_t tid_capture;
    pthread_t tid_play;
    capture_arg_t capture_arg;
    thread_result_t play_result;
    ao_state_t ao;
    mert_runtime_t mert;
    char model_path_buf[PATH_MAX];
    const char *model_path;
    int ret;

    memset(&capture_arg, 0, sizeof(capture_arg));
    memset(&play_result, 0, sizeof(play_result));
    memset(&ao, 0, sizeof(ao));

    setvbuf(stdout, NULL, _IOLBF, 0);

    ret = parse_args(argc, argv);
    if (ret != 0) {
        if (ret > 0) {
            print_usage(argv[0]);
            return 0;
        }
        print_usage(argv[0]);
        return -1;
    }

    install_signal_handlers();

    if (g_mode == MODE_RECORD &&
        (g_ref_source != REF_SOURCE_SDK || g_ref_delay_ms != 0 || g_ref_dump_path != NULL)) {
        SAMPLE_LOGW("--ref, --ref-delay-ms and --save-ref are ignored in record mode\n");
    }
    if (g_mode == MODE_DUPLEX) {
        if (!g_play_given) {
            if (g_frames == 0) {
                SAMPLE_LOGE("--frames 0 needs --play in duplex mode: the play source is recorded first\n");
                return -1;
            }
        } else if (access(g_play_path, R_OK) != 0) {
            SAMPLE_LOGE("play file is not readable: %s\n", g_play_path);
            return -1;
        }
    }

    model_path = resolve_model_path(model_path_buf, sizeof(model_path_buf));
    if (version_check() != 0 || check_model_ready(model_path) != 0) {
        return -1;
    }

    SAMPLE_LOGS("mode=%s sample_rate=%d frame=%d samples frames=%d model_path=%s "
                "ref=%s ref_delay_ms=%d eq=%d drc=%d agc=%d\n",
                g_mode == MODE_DUPLEX ? "duplex" : "record", g_sample_rate, g_frame_samples,
                g_frames, model_path[0] != '\0' ? model_path : "(bypass)",
                g_ref_source == REF_SOURCE_SDK ? "sdk" : "ao", g_ref_delay_ms,
                g_eq_enable, g_drc_enable, g_agc_enable);

    /* 先录一段裸 mic 数据作为后续播放素材（对应 sample-Ai-AEC.c 的第一步） */
    if (g_mode == MODE_DUPLEX && !g_play_given) {
        SAMPLE_LOGS("Start audio record test.\n");
        SAMPLE_LOGS("Can create the %s file.\n", g_play_path);
        wait_for_key();
        if (!FLAG_LOAD(g_stop) && capture_run(NULL, 1, g_play_path) != 0) {
            return -1;
        }
        SAMPLE_LOGS("Record end.\n");
    }
    if (FLAG_LOAD(g_stop)) {
        SAMPLE_LOGS("Stopped by user.\n");
        return 0;
    }

    /* MERT 在启用音频设备之前初始化：模型加载失败时不会动到 AI/AO */
    if (mert_setup(&mert, model_path) != 0) {
        return -1;
    }

    ret = -1;
    if (g_mode == MODE_DUPLEX) {
        SAMPLE_LOGS("Start audio record aec test.\n");
        SAMPLE_LOGS("Can create the %s file.\n", g_out_path);
        SAMPLE_LOGS(" Start audio play test.\n");
        SAMPLE_LOGS(" Play the %s file.\n", g_play_path);
        wait_for_key();
        if (FLAG_LOAD(g_stop)) {
            ret = 0;
            goto cleanup;
        }

        /* 先使能 AO，再使能 AI 的参考帧通路 */
        if (ao_setup(&ao) != 0) {
            goto cleanup;
        }
        if (g_ref_source == REF_SOURCE_AO && far_ring_init() != 0) {
            goto cleanup;
        }
    } else {
        SAMPLE_LOGS("Start audio record test.\n");
        SAMPLE_LOGS("Can create the %s file.\n", g_out_path);
        wait_for_key();
        if (FLAG_LOAD(g_stop)) {
            ret = 0;
            goto cleanup;
        }
    }

    /* 复位第一阶段（录播放素材）用过的线程间标志 */
    FLAG_STORE(g_capture_ready, 0);
    FLAG_STORE(g_capture_done, 0);
    FLAG_STORE(g_play_done, 0);

    capture_arg.mert = &mert;
    ret = pthread_create(&tid_capture, NULL, capture_thread, &capture_arg);
    if (ret != 0) {
        SAMPLE_LOGE("main: pthread_create Audio Record failed\n");
        ret = -1;
        goto cleanup;
    }

    if (g_mode == MODE_DUPLEX) {
        ret = pthread_create(&tid_play, NULL, play_thread, &play_result);
        if (ret != 0) {
            SAMPLE_LOGE("main: pthread_create Audio Play failed\n");
        if (g_ref_source == REF_SOURCE_AO) {
            far_ring_finish(); /* 没有放音线程：别让录音线程等参考帧 */
        }
        FLAG_STORE(g_stop, 1);
        pthread_join(tid_capture, NULL);
            ret = -1;
            goto cleanup;
        }
    }

    pthread_join(tid_capture, NULL);
    if (g_mode == MODE_DUPLEX) {
        FLAG_STORE(g_capture_done, 1); /* 录音结束，通知放音线程收尾 */
        pthread_join(tid_play, NULL);
    }
    ret = capture_arg.result.result != 0 || play_result.result != 0 ? -1 : 0;

cleanup:
    if (g_far_ring != NULL) {
        far_ring_release();
    }
    ao_teardown(&ao);
    mert_release(&mert);

    if (ret == 0 && FLAG_LOAD(g_stop)) {
        SAMPLE_LOGS("Stopped by user.\n");
    }
    return ret;
}
