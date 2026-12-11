#ifndef MERGEMOVE_H
#define MERGEMOVE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <string.h>

#include "../core/mxu_types_c.h"

#ifndef MXU_MERGEMOVE_V1V_API
#define MXU_MERGEMOVE_V1V_API 0
#endif

#ifndef MXU_MERGEMOVE_V1V_LIB_PATH
#define MXU_MERGEMOVE_V1V_LIB_PATH "./libmxu_merge.so"
#endif

#if MXU_MERGEMOVE_V1V_API
#include "tnpu_base.h"
#endif

/* ======== 常量定义 ======== */
#define JZ_MXU_IMG_ADDR_NUM 3
#define JZ_MXU_IMG_STRIDE_NUM 3

/* ======== 枚举类型定义 ======== */

/**
 * @brief 图像类型枚举
 */
typedef enum {
    JZ_MXU_IMG_TYPE_U8C1           =  0x0,    /**< 单通道8位无符号整型 */
    JZ_MXU_IMG_TYPE_S8C1           =  0x1,    /**< 单通道8位有符号整型 */
    JZ_MXU_IMG_TYPE_YUV420SP       =  0x2,    /**< YUV420 SemiPlanar */
    JZ_MXU_IMG_TYPE_YUV422SP       =  0x3,    /**< YUV422 SemiPlanar */
    JZ_MXU_IMG_TYPE_YUV420P        =  0x4,    /**< YUV420 Planar */
    JZ_MXU_IMG_TYPE_YUV422P        =  0x5,    /**< YUV422 planar */
    JZ_MXU_IMG_TYPE_S8C2_PACKAGE   =  0x6,    /**< 双通道8位有符号整型打包格式 */
    JZ_MXU_IMG_TYPE_S8C2_PLANAR    =  0x7,    /**< 双通道8位有符号整型平面格式 */
    JZ_MXU_IMG_TYPE_S16C1          =  0x8,    /**< 单通道16位有符号整型 */
    JZ_MXU_IMG_TYPE_U16C1          =  0x9,    /**< 单通道16位无符号整型 */
    JZ_MXU_IMG_TYPE_U8C3_PACKAGE   =  0xa,    /**< 三通道8位无符号整型打包格式 */
    JZ_MXU_IMG_TYPE_U8C3_PLANAR    =  0xb,    /**< 三通道8位无符号整型平面格式 */
    JZ_MXU_IMG_TYPE_S32C1          =  0xc,    /**< 单通道32位有符号整型 */
    JZ_MXU_IMG_TYPE_U32C1          =  0xd,    /**< 单通道32位无符号整型 */
    JZ_MXU_IMG_TYPE_S64C1          =  0xe,    /**< 单通道64位有符号整型 */
    JZ_MXU_IMG_TYPE_U64C1          =  0xf,    /**< 单通道64位无符号整型 */
    JZ_MXU_IMG_TYPE_BUTT                      /**< 结束标记 */
} jz_mxu_img_type;

/**
 * @brief 形态学操作类型枚举
 */
typedef enum {
    MXU_OPEN_MAX           = 0,    /**< 开运算最大值 (腐蚀2次，膨胀1次) */
    MXU_OPEN_MIN           = 1,    /**< 开运算最小值 (腐蚀1次，膨胀2次) */
    MXU_CLOSE_MAX          = 2,    /**< 闭运算最大值 (膨胀2次，腐蚀1次) */
    MXU_CLOSE_MIN          = 3,    /**< 闭运算最小值 (膨胀1次，腐蚀2次) */
    MXU_SINGLE_OPEN        = 4,    /**< 单次开运算 (腐蚀1次，膨胀1次) */
    MXU_SINGLE_CLOSE       = 5,    /**< 单次闭运算 (膨胀1次，腐蚀1次) */
    MERGEMOVE_OPEN_MAX     = MXU_OPEN_MAX,
    MERGEMOVE_OPEN_MIN     = MXU_OPEN_MIN,
    MERGEMOVE_CLOSE_MAX    = MXU_CLOSE_MAX,
    MERGEMOVE_CLOSE_MIN    = MXU_CLOSE_MIN,
    MERGEMOVE_SINGLE_OPEN  = MXU_SINGLE_OPEN,
    MERGEMOVE_SINGLE_CLOSE = MXU_SINGLE_CLOSE
} mergemove_op_t;

typedef enum {
    MXU_THRESH_BINARY = 0,
    MXU_THRESH_BINARY_INV = 1,
    MXU_THRESH_TRUNC = 2,
    MXU_THRESH_TOZERO = 3,
    MXU_THRESH_TOZERO_INV = 4
} mxu_threshold_type_t;

/* ======== 数据结构定义 ======== */

/**
 * @brief jz_mxu图像结构体
 */
typedef struct {
    unsigned long long phys_addr[JZ_MXU_IMG_ADDR_NUM];    /**< 物理地址数组 */
    unsigned long long virt_addr[JZ_MXU_IMG_ADDR_NUM];    /**< 虚拟地址数组 */
    int stride[JZ_MXU_IMG_STRIDE_NUM];                    /**< 步长数组 */
    int width;                                            /**< 图像宽度 */
    int height;                                           /**< 图像高度 */
    jz_mxu_img_type type;                                 /**< 图像类型 */
} jz_mxu_img;

#if MXU_MERGEMOVE_V1V_API
typedef struct {
    unsigned long long img_data_phys[5];
    unsigned long long img_data_virt[5];
    unsigned char threshold_val;
    unsigned char max_val;
    int threshold_type;
    int op;
} jz_mxu_move_param_t;

typedef struct {
    unsigned long long img_data_phys[3];
    unsigned long long img_data_virt[3];
    unsigned char timestamp;
    int duration;
} jz_mxu_mhi_threshold_param_t;

typedef struct {
    unsigned long long data_phys;
    unsigned long long valid_mask_phys;
    unsigned long long stats_phys;
    unsigned long long centroids_phys;
    unsigned long long num_labels_phys;
    unsigned long long parent_phys;
    unsigned long long rank_phys;
    unsigned long long root_map_phys;
    unsigned long long run_x0_phys;
    unsigned long long run_x1_phys;
    unsigned long long run_y_phys;
    unsigned long long run_label_phys;
    unsigned long long row_offset_phys;
    unsigned long long fg_row_phys;
    unsigned long long silh_data_phys;
    unsigned long long silh_counts_phys;
    int width;
    int height;
    int connectivity;
    int max_labels;
    int run_capacity;
} jz_mxu_ccstats_param_t;

typedef struct {
    unsigned long long mask_data_phys;
    unsigned long long silh_data_phys;
    unsigned long long rects_phys;
    unsigned long long num_rects_phys;
    unsigned long long stack_phys;
    int width;
    int height;
    int max_rects;
    int min_width;
    int min_height;
    int min_fill_area_times100;
} jz_mxu_contour_rects_param_t;

typedef struct {
    jz_mxu_move_param_t move_param;
    jz_mxu_mhi_threshold_param_t mhi_param;
    jz_mxu_contour_rects_param_t contour_param;
} jz_mxu_move_mhi_contour_rects_param_t;

typedef struct {
    jz_mxu_move_param_t move_param;
    jz_mxu_contour_rects_param_t contour_param;
} jz_mxu_move_contour_rects_param_t;

typedef struct {
    unsigned int kfile;
    int tpc;
    int tpc_mergemove;
    int tpc_mhi_threshold;
    int tpc_ccstats;
    int tpc_contour_rects;
    int tpc_fused;
    int tpc_move_contour_rects;
    int height;
    int width;
    int max_labels;
    int run_capacity;
    int contour_rect_capacity;
    int fused_mhi_valid;
    tnpu_bo_t ctrl_bo;
    tnpu_bo_t data_bo;
    tnpu_bo_t work_bo;
    tnpu_bo_t move_param_bo;
    tnpu_bo_t mhi_param_bo;
    tnpu_bo_t ccstats_param_bo;
    tnpu_bo_t fused_param_bo;
    tnpu_bo_t jz_mxu_img_bo[7];
    tnpu_bo_t jz_mxu_img_data_bo[7];
    tnpu_bo_t ccstats_stats_bo;
    tnpu_bo_t ccstats_centroids_bo;
    tnpu_bo_t ccstats_num_labels_bo;
    tnpu_bo_t ccstats_parent_bo;
    tnpu_bo_t ccstats_rank_bo;
    tnpu_bo_t ccstats_root_map_bo;
    tnpu_bo_t ccstats_run_x0_bo;
    tnpu_bo_t ccstats_run_x1_bo;
    tnpu_bo_t ccstats_run_y_bo;
    tnpu_bo_t ccstats_run_label_bo;
    tnpu_bo_t ccstats_row_offset_bo;
    tnpu_bo_t ccstats_fg_row_bo;
    tnpu_bo_t ccstats_silh_counts_bo;
    tnpu_bo_t contour_rects_bo;
    tnpu_bo_t contour_num_rects_bo;
    tnpu_bo_t contour_stack_bo;
    tnpu_bo_t contour_mask_work_bo;
    tnpu_submit_t nnjob;
} jz_mxu_move_handle_t;
#endif

/* ======== 内联Helper函数 ======== */

/**
 * @brief 获取图像数据指针
 * @param img 图像指针
 * @return 数据指针
 */
static inline unsigned char* get_image_data(jz_mxu_img* img) {
    return (unsigned char*)img->virt_addr[0];
}

static inline void set_image_data(jz_mxu_img* img, unsigned char* data) {
    img->virt_addr[0] = (unsigned long long)data;
}

/**
 * @brief 获取图像通道数
 * @param img 图像指针
 * @return 通道数
 */
static inline int get_image_channels(jz_mxu_img* img) {
    switch(img->type) {
        case JZ_MXU_IMG_TYPE_U8C1: return 1;
        case JZ_MXU_IMG_TYPE_U8C3_PACKAGE: return 3;
        default: return 1;
    }
}

/**
 * @brief 获取图像步长
 * @param img 图像指针
 * @return 步长值
 */
static inline int get_image_step(jz_mxu_img* img) {
    return img->stride[0];
}

/**
 * @brief 饱和转换为无符号字符型
 * @param val 输入值
 * @return 饱和转换后的值
 */
static inline unsigned char saturate_cast_uchar(int val) {
    return (val < 0) ? 0 : ((val > 255) ? 255 : (unsigned char)val);
}

/* ======== 公共API函数声明 ======== */

/**
 * @brief 创建jz_mxu图像
 * @param width 图像宽度
 * @param height 图像高度
 * @param channels 图像通道数
 * @return 图像指针，失败返回NULL
 */
jz_mxu_img* create_c_image(int width, int height, int channels);

#if MXU_MERGEMOVE_V1V_API
jz_mxu_img* create_c_image_from_data(int width, int height, int channels, unsigned char* data);
#endif

/**
 * @brief 释放jz_mxu图像
 * @param img 图像指针
 */
void free_c_image(jz_mxu_img* img);

#if MXU_MERGEMOVE_V1V_API
void free_c_image_from_data(jz_mxu_img* img);
#endif

/**
 * @brief 计算两个图像的绝对差值
 * @param src1 源图像1
 * @param src2 源图像2
 * @param dst 目标图像
 */
void absdiff_c_exact(const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst);

/**
 * @brief 图像阈值处理
 * @param src 源图像
 * @param dst 目标图像
 * @param thresh 阈值
 * @param max_val 最大值
 * @param type 阈值类型 (0: THRESH_BINARY)
 */
void threshold_c_exact(const jz_mxu_img* src, jz_mxu_img* dst,
                      unsigned char thresh, unsigned char max_val, int type);

/**
 * @brief 形态学腐蚀操作
 * @param src 源图像
 * @param dst 目标图像
 * @param iterations 迭代次数
 */
void erode_c_exact(const jz_mxu_img* src, jz_mxu_img* dst, int iterations);

/**
 * @brief 形态学膨胀操作
 * @param src 源图像
 * @param dst 目标图像
 * @param iterations 迭代次数
 */
void dilate_c_exact(const jz_mxu_img* src, jz_mxu_img* dst, int iterations);

/**
 * @brief mergemove主函数 - 融合移动操作
 * @param src1 源图像1
 * @param src2 源图像2
 * @param dst 目标图像
 * @param threshold_val 阈值
 * @param max_val 最大值
 * @param threshold_type 阈值类型 (0: THRESH_BINARY)
 * @param op 形态学操作类型
 */
void mergemove_c_exact(const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst,
                      unsigned char threshold_val, unsigned char max_val,
                      int threshold_type, int op);

void mxuMergeMorphologyExC(const jz_mxu_img* src, jz_mxu_img* dst, int op);
void mxuMergeMoveC(const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst,
                   unsigned char threshold_val, unsigned char max_val,
                   int threshold_type, int op);
void mxuMergeMoveCopyC(const jz_mxu_img* src1, const jz_mxu_img* src2,
                       jz_mxu_img* dst1, jz_mxu_img* dst2,
                       unsigned char threshold_val, unsigned char max_val,
                       int threshold_type, int op);
void mxuMergeLineC(const jz_mxu_img* src1, const jz_mxu_img* src2,
                   jz_mxu_img* dst1, jz_mxu_img* dst2,
                   unsigned char threshold_val, unsigned char max_val,
                   int threshold_type, unsigned char timestamp,
                   unsigned char duration, int op);

/**
 * @brief mergemove优化版本 - 融合移动操作（可分离滤波器+行缓存优化）
 * @param src1 源图像1
 * @param src2 源图像2
 * @param dst 目标图像
 * @param threshold_val 阈值
 * @param max_val 最大值
 * @param threshold_type 阈值类型 (0: THRESH_BINARY)
 * @param op 形态学操作类型
 */
void mergemove_c_exact_v2(const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst,
                          unsigned char threshold_val, unsigned char max_val,
                          int threshold_type, int op);

/**
 * @brief 性能和正确性测试函数
 * @param width 图像宽度
 * @param height 图像高度
 * @param channels 图像通道数
 * @param test_count 测试次数
 */
void test_mergemove_performance(int width, int height, int channels, int test_count);

#if MXU_MERGEMOVE_V1V_API
int mergemove_c_v1v_init(jz_mxu_move_handle_t* move_handle, int height, int width);
int mxu_move_contour_rects_v1v_init(jz_mxu_move_handle_t* move_handle, int height, int width);
void mergemove_c_v1v(jz_mxu_move_handle_t* move_handle,
                     const jz_mxu_img* src1, const jz_mxu_img* src2, jz_mxu_img* dst,
                     unsigned char threshold_val, unsigned char max_val,
                     int threshold_type, int op);
int mxuUpdateMotionHistoryThresholdV1V(jz_mxu_move_handle_t* move_handle,
                                       const jz_mxu_img* silh,
                                       jz_mxu_img* mhi,
                                       jz_mxu_img* mask,
                                       unsigned char timestamp,
                                       int duration);
int mxuConnectedComponentsWithStatsU8V1V(jz_mxu_move_handle_t* move_handle,
                                         const unsigned char* data,
                                         const unsigned char* valid_mask,
                                         int width,
                                         int height,
                                         int connectivity,
                                         int max_labels,
                                         int* stats,
                                         double* centroids,
                                         int* num_labels_out);
int mxu_move_mhi_contour_rects_v1v(jz_mxu_move_handle_t* move_handle,
                                   const jz_mxu_img* src1,
                                   const jz_mxu_img* src2,
                                   jz_mxu_img* silh,
                                   jz_mxu_img* mhi,
                                   jz_mxu_img* mask,
                                   unsigned char threshold_val,
                                   unsigned char max_val,
                                   int threshold_type,
                                   int op,
                                   unsigned char timestamp,
                                   int duration,
                                   int max_rects,
                                   MxuRect* rects,
                                   int rect_capacity,
                                   int* num_rects_out);
int mxu_move_contour_rects_v1v(jz_mxu_move_handle_t* move_handle,
                               const jz_mxu_img* src1,
                               const jz_mxu_img* src2,
                               jz_mxu_img* silh,
                               unsigned char threshold_val,
                               unsigned char max_val,
                               int threshold_type,
                               int op,
                               int max_rects,
                               int min_width,
                               int min_height,
                               float min_fill_ratio,
                               MxuRect* rects,
                               int rect_capacity,
                               int* num_rects_out);
void mxu_move_mhi_contour_rects_v1v_reset(jz_mxu_move_handle_t* move_handle);
void mergemove_c_v1v_deinit(jz_mxu_move_handle_t* move_handle);
void mxu_move_contour_rects_v1v_deinit(jz_mxu_move_handle_t* move_handle);
#endif

#ifdef __cplusplus
}
#endif

#endif /* MERGEMOVE_H */
