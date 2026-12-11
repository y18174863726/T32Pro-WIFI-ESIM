#ifndef __ACTUAL_SENSOR_H
#define __ACTUAL_SENSOR_H

#include "stdint.h"
#include "tx-isp-common.h"


// Sensor RGB 排列顺序
#define BAYER_TYPE_RGGB 0x0
#define BAYER_TYPE_BGGR 0x1
#define BAYER_TYPE_GRBG 0x2
#define BAYER_TYPE_GBRG 0x3
#define BAYER_TYPE_RGIRB 0x8
#define BAYER_TYPE_BGIRR 0x9
#define BAYER_TYPE_RIRGB 0xa
#define BAYER_TYPE_BIRGR 0xb
#define BAYER_TYPE_GRBIR 0xc
#define BAYER_TYPE_GBRIR 0xd
#define BAYER_TYPE_IRRBG 0xe
#define BAYER_TYPE_IRBRG 0xf
#define BAYER_TYPE_RGGIR 0x10
#define BAYER_TYPE_BGGIR 0x11
#define BAYER_TYPE_GRIRG 0x12
#define BAYER_TYPE_GBIRG 0x13
#define BAYER_TYPE_GIRRG 0x14
#define BAYER_TYPE_GIRBG 0x15
#define BAYER_TYPE_IRGGR 0x16
#define BAYER_TYPE_IRGGB 0x17



struct regval_list {
	uint16_t reg_num;
	uint16_t value;
};

/* typedef int (*sensor_w_array_func_p)(unsigned int vinum,unsigned int index,struct regval_list*); */
typedef int (*sensor_w_array_func_p)(unsigned int vinum, void*);
typedef int (*set_integration_time_func)(int value);
typedef int (*set_analog_gain_func)(int value);
typedef void (*small_to_large_func)(void);
typedef void (*set_deboot_func)(int deboot);
typedef void (*stream_ctrl_func_p)();


typedef int (*set_hvflip_func)(unsigned int vinum, struct tx_isp_hvflip_par *par);

typedef struct
{
    sensor_w_array_func_p     array_func;
    set_integration_time_func set_intt_common;
    set_analog_gain_func      set_again_common;
    small_to_large_func       small_to_large_common;
    set_deboot_func           set_deboot_common;
	stream_ctrl_func_p        sensor_stream_on;
	stream_ctrl_func_p        sensor_stream_off;
    stream_ctrl_func_p        sensor_stream_on_delay;
    set_hvflip_func           set_hvflip_common;   /* NULL = 这个 sensor 没移植翻转 */
} sensor_common_func;

extern sensor_common_func g_sensorCommonF[4];

struct sensor_tag_info {
    struct sensor_init_info * setting_info;
    struct sensor_timming_control *stime ;
};

typedef struct riscv_g_sensorInfo
{
    struct sensor_tag_info tag;
    uint8_t default_boot; //default boot in tag
    uint8_t i2c_index;
    uint8_t i2c_addr;
    uint8_t reg_addr_size;
    uint8_t reg_value_size;
    uint8_t stream_on_delay_ms; // <=10 ms
    uint8_t is_support_to_large; //sensor to large mode
    uint8_t to_large_deboot; //sensor to large mode
    int switch_gpio; //sensor switch gpio
} riscv_sensor_info_t;

extern riscv_sensor_info_t g_sensorInfo[4];

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common);
struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common);
struct tx_isp_video_in *init_sensor2(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common);
struct tx_isp_video_in *init_sensor3(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common);

uint32_t get_sensor_type();
uint32_t get_mips_para_addr();
/* uint32_t get_riscv_para_addr(); */
/* uint32_t get_ae_dma_addr(); */
/* uint32_t get_awb_dma_addr(); */
/* uint32_t get_logread_addr(); */
uint32_t get_switch_max_integration_time();
uint32_t get_switch_max_again();
uint32_t get_switch_isp_max_dgain();


const char *get_sensor_name(int32_t vinum);
uint8_t set_actual_i2c_index(uint8_t vinum, uint8_t val);
uint8_t set_actual_i2c_addr(uint8_t vinum, uint8_t val);
uint8_t set_actual_reg_addr_size(uint8_t vinum, uint8_t val);
uint8_t set_actual_reg_value_size(uint8_t vinum, uint8_t val);
void set_actual_deboot(uint8_t vinum, uint8_t val);

uint32_t get_sensor_width(int32_t vinum);
uint32_t get_sensor_height(int32_t vinum);
uint8_t get_sensor_bayer(int32_t vinum);
uint8_t get_sensor_sony_mode(int32_t vinum);
uint32_t get_sensor_dbus_type(int32_t vinum);
uint32_t get_sensor_lanes(int32_t vinum);
uint8_t get_sensor_csi_fmt(int32_t vinum);
uint32_t get_sensor_max_again(int32_t vinum);
uint32_t get_sensor_log2_max_again(int32_t vinum);
uint32_t get_sensor_min_intt(int32_t vinum);
uint32_t get_isp_max_dgain(int32_t vinum);
uint32_t get_isp_max_dgain_night();
uint32_t get_sensor_max_integration_time();

/* uint32_t get_stop_count(); */
/* uint32_t get_discard_count(); */
uint32_t get_sensor_mipi_clk(int32_t vinum);
uint32_t get_sensor_mipi_index(int32_t vinum);
uint8_t get_sensor_adaptor_active(int32_t vinum);
/* uint32_t get_sensor_fps(); */
/* uint32_t get_sensor_total_height(); */
/* uint32_t get_sensor_total_width(); */


int actual_innophy_write(unsigned int index, uint8_t i2c_addr, uint16_t reg, uint16_t val);
int actual_innophy_read(unsigned int index, uint8_t i2c_addr, uint16_t reg);

int actual_sensor_write(unsigned int vinum, uint16_t reg,uint16_t val);
int actual_sensor_read(unsigned int vinum, uint16_t reg);
int actual_sensor_setting(int32_t vinum, void *sensor_write_bytes_addr);
int actual_sensor_set_hvflip(int32_t vinum, struct tx_isp_hvflip_par *par);
void tiziano_ae_s_ev_sensor_start(int32_t vinum, uint32_t start_ev);
extern uint32_t g_startIntt;
extern uint32_t g_startAgain;
extern uint32_t g_startDgain;

#endif
