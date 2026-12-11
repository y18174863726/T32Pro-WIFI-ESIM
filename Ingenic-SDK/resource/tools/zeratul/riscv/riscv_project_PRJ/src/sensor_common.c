#include "log.h"
#include <stdint.h>
#include <stdbool.h>
#include "riscv.h"
#include "lib_tisp.h"
#include "riscv_fast_control_para.h"
#include "riscv_hw_i2c.h"
#include "sensor_common.h"
#include "riscv_common.h"
#include "tx-isp-core.h"

sensor_common_func g_sensorCommonF[4] = {0};
riscv_sensor_info_t g_sensorInfo[4] = {};

uint8_t set_actual_i2c_index(uint8_t vinum, uint8_t val)
{
    g_sensorInfo[vinum].i2c_index = val;
    return g_sensorInfo[vinum].i2c_index;
}

uint8_t set_actual_i2c_addr(uint8_t vinum, uint8_t val)
{
    g_sensorInfo[vinum].i2c_addr = val;
    return g_sensorInfo[vinum].i2c_addr;
}

uint8_t set_actual_reg_addr_size(uint8_t vinum, uint8_t val)
{
    g_sensorInfo[vinum].reg_addr_size = val;
    return g_sensorInfo[vinum].reg_addr_size;
}

uint8_t set_actual_reg_value_size(uint8_t vinum, uint8_t val)
{
    g_sensorInfo[vinum].reg_value_size = val;
    return g_sensorInfo[vinum].reg_value_size;
}

void set_actual_deboot(uint8_t vinum, uint8_t val)
{
    g_riscvFastControlPara->sensor_info[vinum].default_boot = val;
}

/* uint32_t get_sensor_type() */
/* { */
/*     return sensor_type; */
/* } */

/* uint32_t get_mips_para_addr() */
/* { */
/*     return mips_para_addr; */
/* } */

/* uint32_t get_riscv_para_addr() */
/* { */
/*     return riscv_param_addr; */
/* } */

/* uint32_t get_ae_dma_addr() */
/* { */
/*     return ae_dma_addr; */
/* } */

/* uint32_t get_awb_dma_addr() */
/* { */
/*     return awb_dma_addr; */
/* } */

/* uint32_t get_logread_addr() */
/* { */
/*     return logread_addr; */
/* } */

const char *get_sensor_name(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->name;
}

uint32_t get_sensor_width(int32_t vinum)
{
    return g_ispcore->vin[vinum]->vi_max_width;
}

uint32_t get_sensor_height(int32_t vinum)
{
    return g_ispcore->vin[vinum]->vi_max_height;
}

/* uint8_t get_sensor_bayer() */
/* { */
/*     return bayer_type; */
/* } */

/* uint8_t get_sensor_sony_mode(int32_t vinum) */
/* { */
/*     return g_ispcore->vin[vinum].vi_max_width; */
/* } */

uint32_t get_sensor_dbus_type(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->dbus_type;
}

uint32_t get_sensor_lanes(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->mipi.lans;
}

uint8_t get_sensor_csi_fmt(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->mipi.mipi_sc.sensor_csi_fmt;
}

uint32_t get_sensor_max_integration_time(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->integration_time.max;
}

/* uint32_t get_sensor_log2_max_again() */
/* { */
/*     return log2_max_again; */
/* } */

uint32_t get_sensor_max_again(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->again.max;
}

uint32_t get_isp_max_dgain(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->dgain.max;
}

/* uint32_t get_isp_max_dgain_night() */
/* { */
/*     return isp_max_dgain_night; */
/* } */

/* uint32_t get_stop_count() */
/* { */
/*     return stop_count; */
/* } */

/* uint32_t get_discard_count() */
/* { */
/*     return discard_count; */
/* } */

uint32_t get_sensor_mipi_clk(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->mipi.clk;
}

uint32_t get_sensor_mipi_index(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->mipi.index;
}

uint8_t get_sensor_adaptor_active(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->mipi.settle_time_apative_en;
}

uint32_t get_sensor_min_intt(int32_t vinum)
{
    return g_ispcore->vin[vinum]->attr->integration_time.min;
}

/* uint32_t get_sensor_fps() */
/* { */
/* 	return fps; */
/* } */

/* uint32_t get_sensor_total_height() */
/* { */
/* 	return total_height; */
/* } */

/* uint32_t get_sensor_total_width() */
/* { */
/* 	return total_width; */
/* } */

int actual_innophy_write(unsigned int index, uint8_t i2c_addr, uint16_t reg, uint16_t val)
{
	uint8_t i2c_addr_size = 1;
	uint8_t value_size = 1;
	int ret = jz_i2c_write(index,i2c_addr,
                           reg,
                           i2c_addr_size,
                           (unsigned char*)&val,
                           value_size);
    if(ret){
        printf("i2c%d addr:0x%x reg_num:0x%x addrSize=%d valueSize=%d\n",
							 index, i2c_addr, reg, i2c_addr_size, value_size);
        return -1;
    }
    return 0;
}

int actual_sensor_write(unsigned int  vinum, uint16_t reg, uint16_t val)
{
	uint8_t i2c_index = 0;
	uint8_t i2c_addr = 0;
	uint8_t i2c_addr_size = 0;
	uint8_t value_size = 0;
	i2c_index = g_sensorInfo[vinum].i2c_index;
	i2c_addr = g_sensorInfo[vinum].i2c_addr;
	i2c_addr_size = g_sensorInfo[vinum].reg_addr_size;
	value_size = g_sensorInfo[vinum].reg_value_size;

	int ret = -1;
	int retry = 0;

	for(retry = 0; retry < 3; retry++){
		ret = jz_i2c_write(i2c_index,i2c_addr,
                           reg,
                           i2c_addr_size,
                           (unsigned char*)&val,
                           value_size);
		if(ret == 0){
			return 0;
		}
		riscv_mdelay(1);
	}
    printf("jz_i2c_write err vinum:%d i2c%d addr:0x%x reg_num:0x%x addrSize=%d valueSize=%d\n",
							vinum, i2c_index, i2c_addr, reg, i2c_addr_size, value_size);
    return -1;
}

int actual_innophy_read(unsigned int index, uint8_t i2c_addr, uint16_t reg)
{
	int val=0;
	uint8_t i2c_addr_size = 1;
	uint8_t value_size = 1;
	int ret = jz_i2c_read(index,i2c_addr,
			reg,
			i2c_addr_size,
			(unsigned char*)&val,
			value_size);
	if(ret){
		printf("i2c%d addr:0x%x reg_num:0x%x addrSize=%d valueSize=%d\n",
				index, i2c_addr, reg, i2c_addr_size, value_size);
		return -1;
	}
	return val;
}

int actual_sensor_read(unsigned int vinum,uint16_t reg)
{
	int val = 0;
	uint8_t i2c_index = 0;
	uint8_t i2c_addr = 0;
	uint8_t i2c_addr_size = 0;
	uint8_t value_size = 0;

	i2c_index = g_sensorInfo[vinum].i2c_index;
	i2c_addr = g_sensorInfo[vinum].i2c_addr;
	i2c_addr_size = g_sensorInfo[vinum].reg_addr_size;
	value_size = g_sensorInfo[vinum].reg_value_size;

    int ret = jz_i2c_read(i2c_index,i2c_addr,
                           reg,
                           i2c_addr_size,
                           (unsigned char*)&val,
                           value_size);
    if(ret){
        printf("jz_i2c_read err\n");
        return -1;
    }
    return val;
}

int actual_sensor_setting(int32_t vinum, void *sensor_write_bytes_addr)
{
    int ret = 0;
    struct regval_list* sensor_write_bytes = (struct regval_list*)(sensor_write_bytes_addr);
//    printf("vinum:%d call write array func 0x%x\n",vinum, (uint32_t)(g_sensorCommonF[vinum].array_func));
    ret = g_sensorCommonF[vinum].array_func(vinum,sensor_write_bytes);
	return ret;
}

int actual_sensor_set_hvflip(int32_t vinum, struct tx_isp_hvflip_par *par)
{
	if (g_sensorCommonF[vinum].set_hvflip_common == NULL)
		return -1;

	return g_sensorCommonF[vinum].set_hvflip_common(vinum, par);
}

#define STREAM_ON_AHEAD_US	10000

extern uint32_t fix_point_div_32(uint32_t pointpos, uint32_t a, uint32_t b);
extern uint32_t fix_point_mult2_32(uint32_t pointpos, uint32_t a, uint32_t b);
extern uint32_t tisp_log2_fixed_to_fixed(const uint32_t val, const int in_fix_point, const uint8_t out_fix_point);
extern uint32_t tisp_math_exp2(uint32_t val, const unsigned char shift_in, const unsigned char shift_out);
void tiziano_ae_ev_to_gain(int32_t vinum, int32_t ev, int32_t *intt, int32_t *again, int32_t *dgain)
{
    int32_t max_it    = get_sensor_max_integration_time(vinum);
    int32_t max_again = get_sensor_max_again(vinum);
    int32_t max_dgain = get_isp_max_dgain(vinum);

#if SOC_PRJ008
    /* PRJ008 及之前的 attr->again.max 是 log2 16.16，下面按 22.10 比 */
    max_again = (tisp_math_exp2(max_again, 16, 16)) >> (16 - 10);
#endif

    uint32_t AePointPos = 10;
    uint32_t min_ag = 1024;
	ev = fix_point_div_32(AePointPos, ev << AePointPos, min_ag)>>10;
    if(ev > max_it) {
        uint32_t a = fix_point_div_32(AePointPos, ev << AePointPos, max_it << AePointPos);
        if(a > max_again) {
            uint32_t d = fix_point_div_32(AePointPos, a, max_again);
            if(d>max_dgain)
                d=max_dgain;
            *again = max_again;
            *dgain = d;
        } else {
            *again = a;
            *dgain = 1024;
        }
        *intt = max_it;
    } else {
        *intt = ev;
        *again = 1024;
        *dgain = 1024;

    }
     uint32_t fps = g_ispcore->vin[vinum]->fps.value >> 16;
     int line_time = fps ? (1000000/fps)/max_it : 0;
     int it_delay = line_time*(*intt);
     printf_info("--------it_delay=%d-----------\n",it_delay);
     if(0 == vinum)
         g_sensorInfo[vinum].stream_on_delay_ms=(STREAM_ON_AHEAD_US-it_delay)/1000;
	*again = fix_point_mult2_32(AePointPos, *again, min_ag);
}

struct tx_isp_video_in * __attribute__((weak)) init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	return 0;
}

struct tx_isp_video_in * __attribute__((weak)) init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	return 0;
}

struct tx_isp_video_in * __attribute__((weak)) init_sensor2(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	return 0;
}

struct tx_isp_video_in * __attribute__((weak)) init_sensor3(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	return 0;
}

void __attribute__((weak)) sensor0_stream_on()
{
	return ;
}

void __attribute__((weak)) sensor0_stream_off()
{
	return ;
}
void __attribute__((weak)) sensor1_stream_on()
{
	return ;
}

void __attribute__((weak)) sensor1_stream_off()
{
	return ;
}
uint32_t riscv_set_sensor_analog_gain(int32_t vinum, uint32_t value)
{
    /* value is 22.10 fix point */

    uint32_t realgain;
    unsigned int again=0;
#if SOC_PRJ008
    /* PRJ008 及之前的表是 log2 16.16，进出去各转一次；之后都是 22.10 */
    uint32_t realgaindb;
    realgaindb = g_ispcore->vin[vinum]->attr->sensor_ctrl.alloc_again(
                     tisp_log2_fixed_to_fixed(value << (16 - 10), 16, 16), 16, &again);
    realgain = (tisp_math_exp2(realgaindb, 16, 16)) >> (16 - 10);
#else
	realgain = g_ispcore->vin[vinum]->attr->sensor_ctrl.alloc_again(value,10,&again);
#endif
	g_ispcore->vin[vinum]->attr->sensor_ctrl.set_analog_gain(again);
    /* printf("%s,%d: value = %d, wantgaindb=%d realgaindb=%d again=%d realgain = %d\n", __func__, __LINE__, value, wantgaindb, realgaindb, again ,realgain); */

    return realgain;
}

uint32_t g_startIntt = 0;
uint32_t g_startAgain = 0;
uint32_t g_startDgain = 0;
void tiziano_ae_s_ev_sensor_start(int32_t vinum, uint32_t start_ev)
{
    tiziano_ae_ev_to_gain(vinum, start_ev, (int32_t *)&g_startIntt, (int32_t *)&g_startAgain, (int32_t *)&g_startDgain);

	g_ispcore->vin[vinum]->attr->sensor_ctrl.set_integration_time(g_startIntt);

	riscv_set_sensor_analog_gain(vinum, g_startAgain);
    uint32_t isp_max_dgain = 0;
	isp_max_dgain = get_isp_max_dgain(vinum);
    if (g_startDgain > isp_max_dgain){
        g_startDgain = isp_max_dgain;
	}

    printf_debug("g_startIntt=%d,g_startAgain=%d,g_startDgain=%d\n",g_startIntt,g_startAgain,g_startDgain);
	mips_para_t[vinum]->aeResult[0] = g_startIntt;
	mips_para_t[vinum]->aeResult[1] = g_startAgain;
	mips_para_t[vinum]->aeResult[2] = g_startDgain;
    //if(stream_on_delay_ms>=0)
   // {
      //  riscv_udelay(stream_on_delay_ms);
   // }
}
