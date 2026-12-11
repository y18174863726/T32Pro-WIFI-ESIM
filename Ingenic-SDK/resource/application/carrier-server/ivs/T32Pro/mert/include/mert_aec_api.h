#ifndef MERT_AEC_H
#define MERT_AEC_H

#define MERT_FUNC_EXPORT __attribute__((visibility("default")))

#ifdef __cplusplus
extern "C" {
#endif

typedef void MertAecHandle;

typedef struct eq_param {
    int enable;
    int band_num;
    float freq_low;
    float freq_high;
    float *band_value;
    int mode;
} eq_param_t;

typedef struct drc_param {
    int enable;
    float thd_low;
    float thd_high;
    float ratio;
} drc_param_t;

typedef struct agc_param {
    int enable;
    int mode;
    int gain_maxdb;
    int limi_enable;
    int target_dbfs;
} agc_param_t;

MERT_FUNC_EXPORT MertAecHandle *mert_aec_create(int sample_rate, float suppression_ratio,
                                                 char *dir_bin, int memsize);
MERT_FUNC_EXPORT void mert_aec_process(MertAecHandle *handle, short *input_mic, short *input_far,
                                       short *output, int size);
MERT_FUNC_EXPORT void mert_aec_free(MertAecHandle *handle);
MERT_FUNC_EXPORT void mert_aec_suspend(MertAecHandle *handle);
MERT_FUNC_EXPORT void mert_aec_resume(MertAecHandle *handle);
MERT_FUNC_EXPORT void mert_aec_eq_set(MertAecHandle *handle, eq_param_t eq_param);
MERT_FUNC_EXPORT void mert_aec_drc_set(MertAecHandle *handle, drc_param_t drc_param);
MERT_FUNC_EXPORT void mert_aec_agc_set(MertAecHandle *handle, agc_param_t agc_param);

#ifdef __cplusplus
}
#endif

#endif
