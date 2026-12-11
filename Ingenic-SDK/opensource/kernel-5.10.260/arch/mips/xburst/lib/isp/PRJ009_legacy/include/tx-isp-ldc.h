#ifndef __TX_ISP_LDC_H__
#define __TX_ISP_LDC_H__
#include "lib_base.h"

#define JZ_ISP_ONLINE_LDC_LUT_MODE 0x01
#define JZ_ISP_ONLINE_LDC_PARAM_MODE 0x02
#define LDC_LUT_OFFSET_SIZE  128

//i2d
struct t32_ldc_online_init {
	enum ldc_vi_num vinum;;
	uint16_t width;
	uint16_t height;
	uint16_t ldc_enable;
	uint16_t api_par_enable;
	uint32_t lut_offset;
	uint32_t lut_size;
	void    *lut_addr;
};

struct tx_isp_offline_ldc_job {
	uint16_t  width;  //当前输入的宽度
	uint16_t  height; //当前输入的高度
	uint32_t  ldc_lut_addr;
	uint32_t  ldc_lut_size;
	enum ldc_func_mode      func;
	enum ldc_lut_blocksize  size;
	uint32_t	job_hander;
};

struct tx_isp_offline_ldc_task {
	uint16_t width;     //当前输入的宽度
	uint16_t height;    //当前输入的高度
	uint32_t addr_in;
	uint32_t addr_uv_in;
	uint32_t addr_out;
	uint32_t addr_uv_out;
	uint16_t stride_in;
	uint16_t stride_out;
	uint32_t lut_addr;
	enum ldc_func_mode      func;
	enum ldc_lut_blocksize  size;
	enum ldc_isp_i2d_angle      angle;      //使用I2D时需要配置
};


typedef struct {
	int blocksize;
	double strength;
	double d0;
	double d1;
	double d2;
	double d3;
	double fx;
	double fy;
	double cx;
	double cy;
} ISPLDCCalibrationParam;  /**<Parameters used for generating the LUT table */

#define SOC_TYPE_SIZE 8
typedef struct tisp_ldc_par_header {
	unsigned int size;
	unsigned int crc;
	char soc[SOC_TYPE_SIZE];
} tisp_ldc_par_header_t;

typedef struct tisp_ldc_lut_par {
	double intrinsicMat[4];
	double distortionCeff[4];
	double ratio;
	unsigned int inWidth;
	unsigned int inHeight;
	unsigned int outWidth;
	unsigned int outHeight;
	unsigned int blockSize;
	char version[8];
	unsigned int *lut;
} tisp_ldc_lut_par_t;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t y_str;
    uint32_t uv_str;
    uint32_t k1_x;
    uint32_t k2_x;
    uint32_t k1_y;
    uint32_t k2_y;
    uint32_t r2_rep;
    uint32_t len_cofe;
    int16_t y_shift_lut[256];
    int16_t uv_shift_lut[256];
} JZ_ISP_ldc_param_cfg;

typedef struct {
    uint16_t ldc_haf_en;
    uint16_t width;
    uint16_t height;
    uint16_t k1;
    uint16_t k2;
    uint16_t ldc_back;
    JZ_ISP_ldc_param_cfg st_ldc_par_cfg;
} JZ_ISP_ldc_param;

#endif /* __TX_ISP_LDC_H__ */
