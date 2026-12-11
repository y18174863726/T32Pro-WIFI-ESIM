#include "mert.h"
#include "version.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#define SAMPLE_LOGE(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define SAMPLE_LOGW(fmt, ...) fprintf(stdout, fmt, ##__VA_ARGS__)
#define SAMPLE_LOGS(fmt, ...) fprintf(stdout, fmt, ##__VA_ARGS__)

#ifndef MERT_AEC_16K_FRAME_MS
#define MERT_AEC_16K_FRAME_MS 40
#endif

#if MERT_AEC_16K_FRAME_MS != 40
#error "Unsupported MERT_AEC_16K_FRAME_MS. Only 40 is supported."
#endif

static const float gain_db[20] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -2, -3, -3, -3, -3, -2, 0, 0
};

static off_t get_file_size(const char *file_name)
{
    int ret;
    int fd = -1;
    struct stat file_stat;

    fd = open(file_name, O_RDONLY); // 打开文件
    if (fd == -1)
    {
        SAMPLE_LOGE("Open file %s failed : %s\n", file_name, strerror(errno));
        return -1;
    }
    ret = fstat(fd, &file_stat); // 获取文件状态
    if (ret == -1)
    {
        SAMPLE_LOGE("Get file %s stat failed:%s\n", file_name, strerror(errno));
        close(fd);
        return -1;
    }
    close(fd);
    return file_stat.st_size;
}
static void print_usage(const char *prog_name)
{
    SAMPLE_LOGS("usage: %s <input.pcm> [far.pcm] [--null-far] "
          "[--model-path <file|@resv|@resv:name>] "
          "[--sample-rate 8000|16000] [--pipeline duplex|record|playback] "
          "[--eq-enable 0|1] [--drc-enable 0|1] [--agc-enable 0|1]\n",
          prog_name);
}

static int parse_pipeline_type(const char *name, mert_pipeline_type_t *pipeline_type)
{
    if (name == NULL || pipeline_type == NULL) {
        return -1;
    }

    if (strcmp(name, "duplex") == 0) {
        *pipeline_type = MERT_PIPELINE_TYPE_DUPLEX;
        return 0;
    }
    if (strcmp(name, "record") == 0) {
        *pipeline_type = MERT_PIPELINE_TYPE_RECORD;
        return 0;
    }
    if (strcmp(name, "playback") == 0) {
        *pipeline_type = MERT_PIPELINE_TYPE_PLAYBACK;
        return 0;
    }

    return -1;
}

static int get_frame_size(int sample_rate)
{
    if (sample_rate == 8000) {
        return 320;
    }

    return 640;
}

static long long sample_time_us(void)
{
    struct timeval tv;

    if (gettimeofday(&tv, NULL) != 0) {
        return 0;
    }

    return (long long)tv.tv_sec * 1000000LL + (long long)tv.tv_usec;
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

int main(int argc, char **argv)
{
    const char *mic_path = NULL;
    const char *far_path = NULL;
    const char *model_path = "./model.mgk";
    /* FASTAI: use "@resv" or "@resv:<name>" via --model-path. */
    int ret = -1;
    int force_null_far = 0;
    int use_null_far = 0;
    int sample_rate = 16000;
    int input_size = 0;
    int far_warned = 0;
    int eq_enable = 0;
    int drc_enable = 0;
    int agc_enable = 0;
    int argi;
    mert_pipeline_type_t pipeline_type = MERT_PIPELINE_TYPE_DUPLEX;
    size_t frame_bytes;
    off_t mic_file_size;
    FILE *pcm_mic = NULL;
    FILE *pcm_far = NULL;
    FILE *pcm_save = NULL;
    mert_context_t *context = NULL;
    mert_pipeline_t *pipeline = NULL;
    short *data_mic = NULL;
    short *data_far = NULL;
    short *save_data = NULL;
    unsigned long frame_index = 0;

    if (argc < 2)
    {
        print_usage(argv[0]);
        return -1;
    }

    for (argi = 1; argi < argc; ++argi)
    {
        if (strcmp(argv[argi], "--null-far") == 0)
        {
            force_null_far = 1;
        }
        else if (strcmp(argv[argi], "--model-path") == 0 && argi + 1 < argc)
        {
            model_path = argv[++argi];
        }
        else if (strcmp(argv[argi], "--sample-rate") == 0 && argi + 1 < argc)
        {
            sample_rate = atoi(argv[++argi]);
        }
        else if (strcmp(argv[argi], "--pipeline") == 0 && argi + 1 < argc)
        {
            if (parse_pipeline_type(argv[++argi], &pipeline_type) != 0)
            {
                print_usage(argv[0]);
                return -1;
            }
        }
        else if (strcmp(argv[argi], "--eq-enable") == 0 && argi + 1 < argc)
        {
            eq_enable = atoi(argv[++argi]) != 0;
        }
        else if (strcmp(argv[argi], "--drc-enable") == 0 && argi + 1 < argc)
        {
            drc_enable = atoi(argv[++argi]) != 0;
        }
        else if (strcmp(argv[argi], "--agc-enable") == 0 && argi + 1 < argc)
        {
            agc_enable = atoi(argv[++argi]) != 0;
        }
        else if (mic_path == NULL)
        {
            mic_path = argv[argi];
        }
        else if (far_path == NULL)
        {
            far_path = argv[argi];
        }
        else
        {
            print_usage(argv[0]);
            return -1;
        }
    }

    if (mic_path == NULL)
    {
        print_usage(argv[0]);
        return -1;
    }

    if (sample_rate != 8000 && sample_rate != 16000)
    {
        print_usage(argv[0]);
        return -1;
    }

    if (version_check() != 0)
    {
        return -1;
    }

    input_size = get_frame_size(sample_rate); //sample_rate == 8000 ? 320 : 640;
    frame_bytes = (size_t)input_size * sizeof(short);
    use_null_far = pipeline_type != MERT_PIPELINE_TYPE_DUPLEX ||
                   (far_path == NULL) || force_null_far;

    mic_file_size = get_file_size(mic_path);
    if (mic_file_size < 0)
    {
        return -1;
    }

    if (pipeline_type == MERT_PIPELINE_TYPE_DUPLEX && use_null_far)
    {
        SAMPLE_LOGS("sample mode: input_far=NULL\n");
    }
    else if (pipeline_type == MERT_PIPELINE_TYPE_DUPLEX)
    {
        SAMPLE_LOGS("sample mode: input_far=%s\n", far_path);
    }

    pcm_mic = fopen(mic_path, "rb");
    if (pcm_mic == NULL)
    {
        SAMPLE_LOGE("fopen %s failed\n", mic_path);
        goto cleanup;
    }

    if (far_path != NULL && !use_null_far)
    {
        pcm_far = fopen(far_path, "rb");
        if (pcm_far == NULL)
        {
            SAMPLE_LOGE("fopen %s failed\n", far_path);
            goto cleanup;
        }
    }

    pcm_save = fopen("output_aec.pcm", "wb");
    if (pcm_save == NULL)
    {
        SAMPLE_LOGE("fopen output_aec.pcm failed\n");
        goto cleanup;
    }

    data_mic = (short *)malloc(frame_bytes);
    data_far = (short *)malloc(frame_bytes);
    save_data = (short *)malloc(frame_bytes);
    if (data_mic == NULL || data_far == NULL || save_data == NULL)
    {
        SAMPLE_LOGE("malloc failed\n");
        goto cleanup;
    }

    {
        mert_config_t config;
        mert_drc_param_t drc_param;
        mert_eq_param_t eq_param;
        mert_agc_param_t agc_param;
        int i;
        int status;

        memset(&config, 0, sizeof(config));
        config.sample_rate_hz = sample_rate;
        config.frame_size = input_size;
        config.num_channels = 1;
        config.model_path = model_path;

        context = mert_context_create(&config);
        if (context == NULL)
        {
            SAMPLE_LOGE("mert_context_create failed\n");
            goto cleanup;
        }

        pipeline = mert_pipeline_create(context, pipeline_type);
        if (pipeline == NULL)
        {
            SAMPLE_LOGE("mert_pipeline_create failed\n");
            goto cleanup;
        }

        status = mert_pipeline_init(pipeline);
        if (status != MERT_OK)
        {
            SAMPLE_LOGE("mert_pipeline_init failed: %s\n", sample_status_to_string(status));
            goto cleanup;
        }

        memset(&drc_param, 0, sizeof(drc_param));
        drc_param.enable = drc_enable;
        drc_param.threshold_low = 500;
        drc_param.threshold_high = 30000;
        drc_param.ratio = 0.7f;
        status = mert_pipeline_set_module_param(pipeline, MERT_MODULE_DRC,
                                                &drc_param, sizeof(drc_param));
        if (status != MERT_OK)
        {
            SAMPLE_LOGE("set DRC param failed: %s\n", sample_status_to_string(status));
            goto cleanup;
        }

        memset(&eq_param, 0, sizeof(eq_param));
        eq_param.enable = eq_enable;
        eq_param.type = MERT_EQ_TYPE_LINEAR;
        eq_param.gain_count = 20;
        eq_param.freq_low_hz = 5000;
        eq_param.freq_high_hz = 8000;
        for (i = 0; i < 20; ++i)
        {
            eq_param.gain_db[i] = gain_db[i];
        }
        status = mert_pipeline_set_module_param(pipeline, MERT_MODULE_EQ,
                                                &eq_param, sizeof(eq_param));
        if (status != MERT_OK)
        {
            SAMPLE_LOGE("set EQ param failed: %s\n", sample_status_to_string(status));
            goto cleanup;
        }

        memset(&agc_param, 0, sizeof(agc_param));
        agc_param.enable = agc_enable;
        agc_param.mode = MERT_AGC_MODE_ADAPTIVE_DIGITAL;
        agc_param.max_gain_db = 40;
        agc_param.limiter_enabled = 1;
        agc_param.target_level_dbfs = 3;
        status = mert_pipeline_set_module_param(pipeline, MERT_MODULE_AGC,
                                                &agc_param, sizeof(agc_param));
        if (status != MERT_OK)
        {
            SAMPLE_LOGE("set AGC param failed: %s\n", sample_status_to_string(status));
            goto cleanup;
        }
    }

    while (1)
    {
        size_t mic_read_bytes;
        short *far_input = NULL;

        mic_read_bytes = fread(data_mic, 1, frame_bytes, pcm_mic);
        if (mic_read_bytes == 0)
        {
            if (ferror(pcm_mic))
            {
                SAMPLE_LOGE("read %s failed\n", mic_path);
                goto cleanup;
            }
            break;
        }

        if (mic_read_bytes < frame_bytes)
        {
            memset((unsigned char *)data_mic + mic_read_bytes, 0, frame_bytes - mic_read_bytes);
        }

        if (!use_null_far)
        {
            size_t far_read_bytes;

            far_input = data_far;
            memset(data_far, 0, frame_bytes);
            far_read_bytes = fread(data_far, 1, frame_bytes, pcm_far);

            if (far_read_bytes > 0)
            {
                if (far_read_bytes < frame_bytes)
                {
                    memset((unsigned char *)data_far + far_read_bytes, 0,
                           frame_bytes - far_read_bytes);
                    if (!far_warned)
                    {
                        SAMPLE_LOGW("far pcm shorter than mic, remaining frames use zero far data\n");
                        far_warned = 1;
                    }
                }
            }
            else
            {
                if (ferror(pcm_far))
                {
                    SAMPLE_LOGE("read %s failed\n", far_path);
                    goto cleanup;
                }
                if (!far_warned)
                {
                    SAMPLE_LOGW("far pcm shorter than mic, remaining frames use zero far data\n");
                    far_warned = 1;
                }
            }
        }

        {
            mert_frame_t capture;
            mert_frame_t render;
            mert_frame_t output;
            int process_status;
            long long process_start_us;
            long long process_end_us;

            memset(&capture, 0, sizeof(capture));
            memset(&render, 0, sizeof(render));
            memset(&output, 0, sizeof(output));
            capture.data = data_mic;
            render.data = far_input;
            output.data = save_data;

            process_start_us = sample_time_us();
            if (pipeline_type == MERT_PIPELINE_TYPE_DUPLEX) {
                process_status = mert_duplex_pipeline_process(pipeline, &capture,
                                                              far_input != NULL ? &render : NULL,
                                                              &output);
            } else if (pipeline_type == MERT_PIPELINE_TYPE_RECORD) {
                process_status = mert_record_pipeline_process(pipeline, &capture, &output);
            } else {
                process_status = mert_playback_pipeline_process(pipeline, &capture, &output);
            }
            process_end_us = sample_time_us();

            if (process_status != MERT_OK)
            {
                SAMPLE_LOGE("pipeline process failed\n");
                goto cleanup;
            }

            SAMPLE_LOGS("frame %lu process time: %lld us\n",
                        frame_index, process_end_us - process_start_us);
            frame_index++;

            if (fwrite(save_data, 1, mic_read_bytes, pcm_save) != mic_read_bytes)
            {
                SAMPLE_LOGE("write output_aec.pcm failed\n");
                goto cleanup;
            }
        }

        if (mic_read_bytes < frame_bytes)
        {
            break;
        }
    }

    ret = 0;

cleanup:
    if (pipeline != NULL)
    {
        mert_pipeline_destroy(pipeline);
    }
    if (context != NULL)
    {
        mert_context_destroy(context);
    }
    free(data_mic);
    free(data_far);
    free(save_data);
    if (pcm_mic != NULL)
    {
        fclose(pcm_mic);
    }
    if (pcm_far != NULL)
    {
        fclose(pcm_far);
    }
    if (pcm_save != NULL)
    {
        fclose(pcm_save);
    }
    return ret;
}
