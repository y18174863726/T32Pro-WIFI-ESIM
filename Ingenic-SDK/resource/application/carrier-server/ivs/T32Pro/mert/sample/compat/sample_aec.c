#include "mert_aec_api.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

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

static void print_usage(const char *prog_name)
{
    SAMPLE_LOGS("usage: %s <mic.pcm> [far.pcm] [--null-far] "
          "[--model-path <file|@resv|@resv:name>] "
          "[--sample-rate 8000|16000]\n",
          prog_name);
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

int main(int argc, char **argv)
{
    const char *mic_path = NULL;
    const char *far_path = NULL;
    char *model_path = (char *)"./model.mgk";
    /* FASTAI: use "@resv" or "@resv:<name>" via --model-path. */
    int ret = -1;
    int force_null_far = 0;
    int use_null_far = 0;
    int sample_rate = 16000;
    int input_size = 0;
    int far_warned = 0;
    int argi;
    size_t frame_bytes;
    FILE *pcm_mic = NULL;
    FILE *pcm_far = NULL;
    FILE *pcm_save = NULL;
    MertAecHandle *handle = NULL;
    short *data_mic = NULL;
    short *data_far = NULL;
    short *save_data = NULL;
    float *eq_band_value = NULL;
    unsigned long frame_index = 0;

    if (argc < 2) {
        print_usage(argv[0]);
        return -1;
    }

    for (argi = 1; argi < argc; ++argi) {
        if (strcmp(argv[argi], "--null-far") == 0) {
            force_null_far = 1;
        } else if (strcmp(argv[argi], "--model-path") == 0 && argi + 1 < argc) {
            model_path = argv[++argi];
        } else if (strcmp(argv[argi], "--sample-rate") == 0 && argi + 1 < argc) {
            sample_rate = atoi(argv[++argi]);
        } else if (mic_path == NULL) {
            mic_path = argv[argi];
        } else if (far_path == NULL) {
            far_path = argv[argi];
        } else {
            print_usage(argv[0]);
            return -1;
        }
    }

    if (mic_path == NULL || (sample_rate != 8000 && sample_rate != 16000)) {
        print_usage(argv[0]);
        return -1;
    }

    input_size = get_frame_size(sample_rate);
    frame_bytes = (size_t)input_size * sizeof(short);
    use_null_far = (far_path == NULL) || force_null_far;

    if (use_null_far) {
        SAMPLE_LOGS("sample mode: input_far=NULL\n");
    } else {
        SAMPLE_LOGS("sample mode: input_far=%s\n", far_path);
    }

    pcm_mic = fopen(mic_path, "rb");
    if (pcm_mic == NULL) {
        SAMPLE_LOGE("fopen %s failed: %s\n", mic_path, strerror(errno));
        goto cleanup;
    }

    if (far_path != NULL && !use_null_far) {
        pcm_far = fopen(far_path, "rb");
        if (pcm_far == NULL) {
            SAMPLE_LOGE("fopen %s failed: %s\n", far_path, strerror(errno));
            goto cleanup;
        }
    }

    pcm_save = fopen("output_aec.pcm", "wb");
    if (pcm_save == NULL) {
        SAMPLE_LOGE("fopen output_aec.pcm failed: %s\n", strerror(errno));
        goto cleanup;
    }

    data_mic = (short *)malloc(frame_bytes);
    data_far = (short *)malloc(frame_bytes);
    save_data = (short *)malloc(frame_bytes);
    eq_band_value = (float *)malloc(20 * sizeof(float));
    if (data_mic == NULL || data_far == NULL || save_data == NULL || eq_band_value == NULL) {
        SAMPLE_LOGE("malloc failed\n");
        goto cleanup;
    }

    handle = mert_aec_create(sample_rate, 0.0f, model_path, 0);
    if (handle == NULL) {
        SAMPLE_LOGE("mert_aec_create failed\n");
        goto cleanup;
    }

    {
        drc_param_t drc_param;
        eq_param_t eq_param;
        agc_param_t agc_param;
        int i;

        drc_param.enable = 0;
        drc_param.thd_low = 500;
        drc_param.thd_high = 30000;
        drc_param.ratio = 0.7f;
        mert_aec_drc_set(handle, drc_param);

        eq_param.enable = 0;
        eq_param.mode = 0;
        eq_param.band_num = 20;
        eq_param.freq_low = 5000;
        eq_param.freq_high = 8000;
        eq_param.band_value = eq_band_value;
        for (i = 0; i < 20; ++i) {
            eq_band_value[i] = gain_db[i];
        }
        mert_aec_eq_set(handle, eq_param);

        agc_param.enable = 1;
        agc_param.mode = 0;
        agc_param.gain_maxdb = 25;
        agc_param.limi_enable = 1;
        agc_param.target_dbfs = 3;
        mert_aec_agc_set(handle, agc_param);
    }

    while (1) {
        size_t mic_read_bytes;
        short *far_input = NULL;

        mic_read_bytes = fread(data_mic, 1, frame_bytes, pcm_mic);
        if (mic_read_bytes == 0) {
            if (ferror(pcm_mic)) {
                SAMPLE_LOGE("read %s failed\n", mic_path);
                goto cleanup;
            }
            break;
        }

        if (mic_read_bytes < frame_bytes) {
            memset((unsigned char *)data_mic + mic_read_bytes, 0, frame_bytes - mic_read_bytes);
        }

        if (!use_null_far) {
            size_t far_read_bytes;

            far_input = data_far;
            memset(data_far, 0, frame_bytes);
            far_read_bytes = fread(data_far, 1, frame_bytes, pcm_far);
            if (far_read_bytes > 0) {
                if (far_read_bytes < frame_bytes) {
                    memset((unsigned char *)data_far + far_read_bytes, 0,
                           frame_bytes - far_read_bytes);
                    if (!far_warned) {
                        SAMPLE_LOGW("far pcm shorter than mic, remaining frames use zero far data\n");
                        far_warned = 1;
                    }
                }
            } else {
                if (ferror(pcm_far)) {
                    SAMPLE_LOGE("read %s failed\n", far_path);
                    goto cleanup;
                }
                if (!far_warned) {
                    SAMPLE_LOGW("far pcm shorter than mic, remaining frames use zero far data\n");
                    far_warned = 1;
                }
            }
        }

        {
            long long process_start_us = sample_time_us();
            long long process_end_us;

            mert_aec_process(handle, data_mic, far_input, save_data, input_size);
            process_end_us = sample_time_us();
            SAMPLE_LOGS("frame %lu process time: %lld us\n",
                        frame_index, process_end_us - process_start_us);
            frame_index++;
        }

        if (fwrite(save_data, 1, mic_read_bytes, pcm_save) != mic_read_bytes) {
            SAMPLE_LOGE("write output_aec.pcm failed\n");
            goto cleanup;
        }

        if (mic_read_bytes < frame_bytes) {
            break;
        }
    }

    ret = 0;

cleanup:
    if (handle != NULL) {
        mert_aec_free(handle);
    }
    free(data_mic);
    free(data_far);
    free(save_data);
    free(eq_band_value);
    if (pcm_mic != NULL) {
        fclose(pcm_mic);
    }
    if (pcm_far != NULL) {
        fclose(pcm_far);
    }
    if (pcm_save != NULL) {
        fclose(pcm_save);
    }
    return ret;
}
