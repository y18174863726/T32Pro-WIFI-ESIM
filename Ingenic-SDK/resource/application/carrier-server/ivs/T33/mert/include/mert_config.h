#ifndef MERT_CONFIG_H
#define MERT_CONFIG_H

#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__) && __GNUC__ >= 4
#define MERT_API __attribute__((visibility("default")))
#else
#define MERT_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mert_context mert_context_t;
typedef struct mert_pipeline mert_pipeline_t;

typedef enum MERT_API {
    MERT_OK = 0,
    MERT_ERR_INVALID_ARG = -1,
    MERT_ERR_NO_MEMORY = -2,
    MERT_ERR_BAD_STATE = -3,
    MERT_ERR_UNSUPPORTED = -4,
    MERT_ERR_PIPELINE_INVALID = -5,
    MERT_ERR_MODULE_INIT_FAIL = -6,
    MERT_ERR_MODULE_RUN_FAIL = -7
} mert_status_t;

typedef enum MERT_API {
    MERT_PIPELINE_TYPE_DUPLEX = 0,
    MERT_PIPELINE_TYPE_RECORD = 1,
    MERT_PIPELINE_TYPE_PLAYBACK = 2
} mert_pipeline_type_t;

#define MERT_PIPELINE_MAX_MODULES 5
#define MERT_EQ_MAX_BANDS 20

typedef enum MERT_API {
    MERT_MODULE_AIAEC = 1,
    MERT_MODULE_AIANR = 2,
    MERT_MODULE_EQ = 3,
    MERT_MODULE_DRC = 4,
    MERT_MODULE_AGC = 5,
    MERT_MODULE_USER_BASE = 1000
} mert_module_id_t;

typedef struct MERT_API {
    int sample_rate_hz;
    int frame_size;      /* 8000 Hz: 320 samples, 16000 Hz: 640 samples. */
    int num_channels;    /* Current implementation supports mono only. */
    const char *model_path;
} mert_config_t;

typedef struct MERT_API {
    mert_pipeline_type_t type;
    uint32_t num_modules;
    mert_module_id_t modules[MERT_PIPELINE_MAX_MODULES];
} mert_pipeline_config_t;

typedef struct MERT_API {
    int16_t *data;       /* One frame. Sample count comes from mert_config_t. */
    uint32_t reserved[4];
} mert_frame_t;

typedef struct MERT_API {
    int enable;
    float residual_echo_suppression;
} mert_aiaec_param_t;

typedef struct MERT_API {
    int enable;
    float noise_suppression;
} mert_aianr_param_t;

typedef enum MERT_API {
    MERT_EQ_TYPE_LINEAR = 0,
    MERT_EQ_TYPE_MEL_HTK = 1
} mert_eq_type_t;

typedef struct MERT_API {
    int enable;
    mert_eq_type_t type;
    int freq_low_hz;
    int freq_high_hz;
    int gain_count;
    float gain_db[MERT_EQ_MAX_BANDS];
} mert_eq_param_t;

typedef struct MERT_API {
    int enable;
    float threshold_low;
    float threshold_high;
    float ratio;
} mert_drc_param_t;

typedef enum MERT_API {
    MERT_AGC_MODE_FIXED_DIGITAL = 0,
    MERT_AGC_MODE_ADAPTIVE_DIGITAL = 1
} mert_agc_mode_t;

typedef struct MERT_API {
    int enable;
    mert_agc_mode_t mode;
    int max_gain_db;
    int limiter_enabled;
    int target_level_dbfs;
} mert_agc_param_t;

#ifdef __cplusplus
}
#endif

#endif
