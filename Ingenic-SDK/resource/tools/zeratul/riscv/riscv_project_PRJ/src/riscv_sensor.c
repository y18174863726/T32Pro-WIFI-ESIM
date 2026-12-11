#include <log.h>
#include <stdint.h>
#include <riscv.h>
#include <string.h>
#include "riscv_common.h"
#include "riscv_gpio.h"
#include "riscv_soft_i2c.h"
#include "riscv_hw_i2c.h"
#include "riscv_sensor.h"
#include "riscv_timer.h"
#include "config.h"

#include "sensor_common.h"

#if SOC_PRJ008
extern int g_useNumSensor;
#endif

struct sensor_init_info
{
	uint32_t head;
	uint32_t version;	/*<SENSOR_INIT_VERSION*/
	int32_t len;
	uint32_t crc;
	uint32_t mclk_freq;
	uint32_t mclk_index;
	uint32_t index;
	uint32_t index_max_len;
	uint32_t pin_mask;
	uint32_t i2c_addr;
	uint32_t i2c_index;
	uint32_t reg_addr_size;
	uint32_t reg_value_size;
	uint16_t i2c_speed; /* 单位K */
	uint8_t sensor_interface;
	uint8_t reserved[1]; 	/*预留备用*/
	uint8_t data[0]; /* Just a way for get data */
};

static void sensor_pwdn(struct sensor_timming_control *setting_timming)
{
	if(-1 != setting_timming->pwdn_gpio_num){
		gpio_direction_output(setting_timming->pwdn_gpio_num, setting_timming->pwdn_gpio_status);
		riscv_mdelay(setting_timming->pwdn_delay);
		gpio_direction_output(setting_timming->pwdn_gpio_num, !setting_timming->pwdn_gpio_status);
	}

}

void sensor_reset(struct sensor_timming_control *setting_timming)
{
	if(-1 != setting_timming->reset_gpio_num){
		if(setting_timming->reset_pre_enable_time){
			gpio_direction_output(setting_timming->reset_gpio_num, !setting_timming->reset_gpio_status);
			riscv_mdelay(setting_timming->reset_pre_enable_time);
		}
		gpio_direction_output(setting_timming->reset_gpio_num, setting_timming->reset_gpio_status);
		riscv_mdelay(setting_timming->reset_delay);
		gpio_direction_output(setting_timming->reset_gpio_num, !setting_timming->reset_gpio_status);
		riscv_mdelay(setting_timming->end_delay);
	}
}

int g_sensorArrayInitPhase = 0;

struct sensor_calibration_head *g_scHead = NULL;
uint32_t g_iqDataAddr = 0;

int riscv_tag_init()
{
//	printf("RISCV PARAM ADDR:0x%X sensor_init_addr=0x%x\n", (uint32_t)riscv_param_t[0], (uint32_t)(riscv_param_t[0]->sensor_init_addr));
	int i = 0;
#if SOC_PRJ008
	if(g_sensorNum == 1 && g_useNumSensor > 0){
		g_sensorInfo[0].tag.setting_info = (struct sensor_init_info *)( (uint32_t)(riscv_param_t[g_useNumSensor -1]->sensor_init_addr) & (~0x80000000));
		g_sensorInfo[0].tag.stime = (struct sensor_timming_control *)g_sensorInfo[0].tag.setting_info->data;
	}else{
		for(;i<g_sensorNum;i++){
			g_sensorInfo[i].tag.setting_info = (struct sensor_init_info *)( (uint32_t)(riscv_param_t[i]->sensor_init_addr) & (~0x80000000));
			g_sensorInfo[i].tag.stime = (struct sensor_timming_control *)g_sensorInfo[i].tag.setting_info->data;
		}
	}
#else
	for(;i<g_sensorNum;i++){
		g_sensorInfo[i].tag.setting_info = (struct sensor_init_info *)( (uint32_t)(riscv_param_t[i]->sensor_init_addr) & (~0x80000000));
		g_sensorInfo[i].tag.stime = (struct sensor_timming_control *)g_sensorInfo[i].tag.setting_info->data;
	}
#endif

	g_scHead = (struct sensor_calibration_head *)((uint32_t)(riscv_param_t[0]->iq_attr) & (~0x80000000));
	g_iqDataAddr = (uint32_t)(riscv_param_t[0]->iq_data) & (~0x80000000);
	printf_debug("====slz iq_data=0x%x iq_attr=0x%x sc_head=0x%x iq_data_addr=0x%x\n", (uint32_t)riscv_param_t[0]->iq_data, (uint32_t)riscv_param_t[0]->iq_attr, (uint32_t)g_scHead, (uint32_t)g_iqDataAddr);
	char head[32]={0};
	memcpy(head,(uint8_t*)&g_sensorInfo[0].tag.setting_info->head,4);
	printf_debug("get tag section:%s\n",head);
	if(0!=strcmp(head,"SENS")){
		return -1;
	}

	for(i=0;i<g_sensorNum;i++){
		if(g_sensorInfo[i].tag.stime->pr_order == 0){
			sensor_pwdn(g_sensorInfo[i].tag.stime);
			/* riscv_mdelay(stime->pr_interval); */
			sensor_reset(g_sensorInfo[i].tag.stime);
		}else if(g_sensorInfo[i].tag.stime->pr_order == 1){
			sensor_reset(g_sensorInfo[i].tag.stime);
			/* riscv_mdelay(stime->pr_interval); */
			sensor_pwdn(g_sensorInfo[i].tag.stime);
		}
	}

	return 0;
}

int riscv_sensor_init(uint32_t vinum)
{
	if(NULL == g_sensorInfo[vinum].tag.setting_info || NULL == g_sensorInfo[vinum].tag.stime){
		printf("setting_info or stime is null\n");
		return -1;
	}
	g_riscvFastControlPara->sensor_info[vinum].i2c_addr         = (int8_t)g_sensorInfo[vinum].tag.setting_info->i2c_addr;
	g_riscvFastControlPara->sensor_info[vinum].i2c_index        = (int8_t)g_sensorInfo[vinum].tag.setting_info->i2c_index;
	g_riscvFastControlPara->sensor_info[vinum].mclk_index       = (int8_t)g_sensorInfo[vinum].tag.setting_info->mclk_index;
	g_riscvFastControlPara->sensor_info[vinum].sensor_interface = -1;
	g_riscvFastControlPara->sensor_info[vinum].reset_gpio       = (int16_t)g_sensorInfo[vinum].tag.stime->reset_gpio_num;
	g_riscvFastControlPara->sensor_info[vinum].pwdn_gpio        = (int16_t)g_sensorInfo[vinum].tag.stime->pwdn_gpio_num;
	/* switch_gpio 的多摄取值在 main.c 配，这里只给缺省。 */
	g_riscvFastControlPara->sensor_info[vinum].switch_gpio       = -1;
	g_riscvFastControlPara->sensor_info[vinum].switch_gpio_state = -1;
	g_riscvFastControlPara->sensor_info[vinum].power_gpio        = -1;

	set_actual_i2c_addr(vinum, g_sensorInfo[vinum].tag.setting_info->i2c_addr);
	set_actual_i2c_index(vinum, g_sensorInfo[vinum].tag.setting_info->i2c_index);
	set_actual_reg_addr_size(vinum, g_sensorInfo[vinum].tag.setting_info->reg_addr_size);
	set_actual_reg_value_size(vinum, g_sensorInfo[vinum].tag.setting_info->reg_value_size);

	printf_debug("sensor %d riscv set sensor:%s %dx%d pr_order=%d pr_interval=%d pwdn:%d status:%d delay:%d reset:%d status:%d delay:%d end_delay=%d\n",
		   vinum,get_sensor_name(vinum),get_sensor_width(vinum),get_sensor_height(vinum), g_sensorInfo[vinum].tag.stime->pr_order, g_sensorInfo[vinum].tag.stime->pr_interval,
		   g_sensorInfo[vinum].tag.stime->pwdn_gpio_num, g_sensorInfo[vinum].tag.stime->pwdn_gpio_status, g_sensorInfo[vinum].tag.stime->pwdn_delay,
		   g_sensorInfo[vinum].tag.stime->reset_gpio_num, g_sensorInfo[vinum].tag.stime->reset_gpio_status, g_sensorInfo[vinum].tag.stime->reset_delay,
		   g_sensorInfo[vinum].tag.stime->end_delay);
	printf_debug("tag::i2c_addr:0x%x i2c_index:%d reg_addr_size:%d reg_value_size:%d\n", set_actual_i2c_addr(vinum, g_sensorInfo[vinum].tag.setting_info->i2c_addr),
										set_actual_i2c_index(vinum, g_sensorInfo[vinum].tag.setting_info->i2c_index),
										set_actual_reg_addr_size(vinum, g_sensorInfo[vinum].tag.setting_info->reg_addr_size),
										set_actual_reg_value_size(vinum, g_sensorInfo[vinum].tag.setting_info->reg_value_size));
	return 0;
}

int sensor_array_init(int32_t vinum)
{
	int ret = 0;
	if(NULL == g_sensorInfo[vinum].tag.setting_info || NULL == g_sensorInfo[vinum].tag.stime){
		printf("setting_info0 or stime is null\n");
		return -1;
	}
	g_sensorArrayInitPhase = 1;
	ret =  actual_sensor_setting(vinum, g_sensorInfo[vinum].tag.stime->data);
	g_sensorArrayInitPhase = 0;
	if(ret!=0){
		return -1;
	}

	return 0;
}

static const char *section_name[] __attribute__((unused)) = {"day","night","day-wdr","unknow"};

static struct tx_isp_iq_attr tx_isp_bin[VI_MAX];
int sensor_iq_bin_init(int s, int it, int st)
{
	struct sensor_calibration_head *head = NULL;
	struct sensor_calibration_info *sc_info = NULL;

	uint32_t iq_paddr = 0;
	uint32_t iq_size = 0;
	struct tx_isp_iq_groups *iq_tx_isp = NULL;
	IQ *iq_ft = NULL;
	iq_tx_isp = &(tx_isp_bin[s].iq_groups[it]);
	if(iq_tx_isp->iq.section[st].ready_init){
		return 0;
	}
	head = g_scHead;
	sc_info = &head->info;
	if(sc_info->sensor_cnt > MAX_SECTIONS_NUMS){
		return -1;
	}else if(sc_info->sensor[s].iq_cnt == 0){
		return -2;
	}else if(st > sc_info->sensor[s].iq_groups[it].sections_cnt){
		return -3;
	}

	iq_ft = &(sc_info->sensor[s].iq_groups[it]);
	if(iq_ft->sections_cnt > 0){
		iq_paddr = g_iqDataAddr + iq_ft->vmap.section[st].offset;
		iq_size = iq_ft->vmap.section[st].size;
		iq_tx_isp->iq.section[st].vaddr = (uint8_t *)iq_paddr,
		iq_tx_isp->iq.section[st].size = iq_size;
		iq_tx_isp->iq.section[st].ready_init = 1;
		iq_tx_isp->iq.section[st].crc = iq_ft->vmap.section[st].crc;
	}else{
		return -4;
	}

	return 0;
}

int sensor_setting_init(void)
{
	memset(tx_isp_bin, 0, sizeof(tx_isp_bin));
	return 0;
}

void *get_sensor_iq_data(int sensor_t, int iq_t, int section_t)
{
	int ret = 0;
	if(section_t > MAX_SENSOR_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return NULL;
	}else if(iq_t > MAX_SECTIONS_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return NULL;
	}else if(sensor_t > MAX_SENSOR_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return NULL;
	}

	ret = sensor_iq_bin_init(sensor_t, iq_t, section_t);
	if(ret != 0){
		printf("[%s %d]ERROR Init IQ ret=%d\n",__func__,__LINE__, ret);
		return NULL;
	}else{
		return tx_isp_bin[sensor_t].iq_groups[iq_t].iq.section[section_t].vaddr;
	}

}

uint32_t get_sensor_iq_size(int sensor_t, int iq_t, int section_t)
{
	int ret = 0;
	if(section_t > MAX_SENSOR_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return 0;
	}else if(iq_t > MAX_SECTIONS_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return 0;
	}else if(sensor_t > MAX_SENSOR_NUMS - 1){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return 0;
	}

	ret = sensor_iq_bin_init(sensor_t, iq_t, section_t);
	if(ret != 0){
		printf("[%s %d]ERROR Init IQ \n",__func__,__LINE__);
		return 0;
	}else{
		return tx_isp_bin[sensor_t].iq_groups[iq_t].iq.section[section_t].size;
	}
	return 0;
}
uint8_t *get_sensor_setting(int sensor_index, int iq_index, int iq_section)
{
	uint8_t *data = get_sensor_iq_data(sensor_index,iq_index,iq_section);
	if(data == NULL) {
		printf("[%s %d][ERROR]sensor calibration setting addr is invalid\n", __func__,__LINE__);
		return NULL;
	}
	return data;
}

int32_t get_sensor_section_num(int sensor_index, int iq_index)
{
	int num = 0;
	struct sensor_calibration_head *head = NULL;
	struct sensor_calibration_info *sc_info = NULL;
	head = g_scHead;
	sc_info = &head->info;
	if(sc_info->sensor_cnt > MAX_SECTIONS_NUMS){
		return 0;
	}else if(sc_info->sensor[sensor_index].iq_cnt == 0){
		return 0;
	}
	num = sc_info->sensor[sensor_index].iq_groups[iq_index].sections_cnt;
	return num;
}
/*
 *
 * Select the default startup IQ file index based on sensor_index
 * Default is 0, reserved for extended interfaces
 *
 * */
int8_t get_sensor_start_iq_index(int sensor_index)
{
	return 0;
}

uint32_t get_sensor_setting_len(int sensor_index, int iq_index, int iq_section)
{
	return get_sensor_iq_size(sensor_index,iq_index,iq_section);
}

void get_sensor_setting_md5(int sensor_index, int iq_index, int iq_section)
{
/*	// 与下面同义，只多一句 crc 打印
	if(tx_isp_bin[sensor_index].iq_groups[iq_index].iq.section[iq_section].ready_init)
		printf_debug("Sensor%d-IQ%d-%s calibration crc %u\n",sensor_index,iq_index,section_name[iq_section],
		       tx_isp_bin[sensor_index].iq_groups[iq_index].iq.section[iq_section].crc);
	else
*/
	if(!tx_isp_bin[sensor_index].iq_groups[iq_index].iq.section[iq_section].ready_init){
		printf("ERROR:The IQ file buffer has not been initialized.");
	}
}

int riscv_sensor_iq_init(uint32_t vinum, tisp_init_par_t *pstTispInitPar)
{
	int i = 0;
	int iq_index = 0;
	iq_index = get_sensor_start_iq_index(vinum);
	pstTispInitPar->stBinAttr.binMode = TISP_BIN_MODE_ADDR;
	pstTispInitPar->stBinAttr.binNum = get_sensor_section_num(vinum,iq_index);
	if(pstTispInitPar->stBinAttr.binNum < 0){
		printf("TIZIANO ISP binNum get  Failed!\n");
		return -1;
	}
	for( i = 0; i < pstTispInitPar->stBinAttr.binNum; i++){
		// TO DO
		pstTispInitPar->stBinAttr.vaddr[i] = (uint32_t)get_sensor_setting(vinum,iq_index,i);
		pstTispInitPar->stBinAttr.binSize[i] = get_sensor_setting_len(vinum,iq_index,i);
#if SOC_PRJ009
		get_sensor_setting_md5(vinum,iq_index,i);
#endif
	}
	return 0;
}
/* uint32_t sensor_alloc_analog_gain(uint32_t isp_gain,uint8_t shift,uint32_t* sensor_again) */
/* { */
/*     return actual_sensor_alloc_analog_gain(isp_gain,shift,sensor_again); */
/* } */

/* uint8_t sensor_set_integration_time(uint16_t value) */
/* { */
/*    actual_sensor_set_integration_time(value); */
/*    return 0; */
/* } */

/* uint8_t sensor_set_analog_gain(int value) */
/* { */
/*    actual_sensor_set_analog_gain(value); */
/*    return 0; */
/* } */
