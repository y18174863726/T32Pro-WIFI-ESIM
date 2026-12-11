#ifndef MXU_TRACKER_V1V_H
#define MXU_TRACKER_V1V_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MXU_TRACKER_V1V_MAGIC 0x4b434631U
#define MXU_TRACKER_V1V_ABI_VERSION 1U
#define MXU_TRACKER_V1V_UPDATE_SYMBOL "mxu_tracker_update_c_exact"
#define MXU_TRACKER_V1V_PATCH_SIZE 64
#define MXU_TRACKER_V1V_EXP_LUT_SIZE 8192
#define MXU_TRACKER_V1V_EXP_LUT_MAX 32.0f

typedef struct {
    float re;
    float im;
} MxuTrackerV1VComplex;

typedef struct {
    uint32_t magic;
    uint32_t abi_version;
    int32_t ret;
    int32_t initialized;
    int32_t has_model;
    int32_t model_fft_valid;
    int32_t frame;
    int32_t source_width;
    int32_t source_height;
    int32_t source_stride;
    int32_t roi_width;
    int32_t roi_height;
    int32_t is_learning;
    float sigma;
    float lambda;
    float interp_factor;
    float scale_x;
    float scale_y;
    float roi_x;
    float roi_y;
    float model_norm_sq;
    float confidence;
    float bbox_x;
    float bbox_y;
    float bbox_width;
    float bbox_height;
    uint32_t image_addr;
    uint32_t hann_addr;
    uint32_t yf_addr;
    uint32_t model_addr;
    uint32_t model_fft_addr;
    uint32_t alphaf_addr;
    uint32_t alphaf_den_addr;
    uint32_t feat_addr;
    uint32_t response_addr;
    uint32_t temp_real1_addr;
    uint32_t temp_real2_addr;
    uint32_t temp_complex1_addr;
    uint32_t temp_complex2_addr;
    uint32_t temp_complex3_addr;
    uint32_t fft_buffer_addr;
    uint32_t bitrev_addr;
    uint32_t roots_forward_addr;
    uint32_t roots_inverse_addr;
    uint32_t exp_lut_addr;
} MxuTrackerV1VParam;

#ifdef __cplusplus
}
#endif

#endif
