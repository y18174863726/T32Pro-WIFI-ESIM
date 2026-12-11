#ifndef __RISCV_SENSOR_H
#define __RISCV_SENSOR_H

#include <riscv.h>
#include "riscv_cpm.h"
#include "riscv_gpio.h"
#include "lib_tisp.h"

/* extern struct sensor_init_info * setting_info[4]; */
/* extern struct sensor_timming_control *stime[4]; */
extern uint32_t g_iqDataAddr;

struct sensor_timming_control
{
	uint32_t version;		/*SENSOR_TIME_VERSION*/
	uint32_t pr_order;
	uint32_t pr_interval;

	uint32_t pwdn_pre_enable_time;
	int32_t pwdn_gpio_num;
	uint32_t pwdn_gpio_status;
	uint32_t pwdn_delay;

	uint32_t reset_pre_enable_time;
	int32_t reset_gpio_num;
	uint32_t reset_gpio_status;
	uint32_t reset_delay;

	uint32_t end_delay;
	uint8_t data[0]; /* Just a way for get data */
};

/*Maximum number of IQ files supported per sensor.*/
#define MAX_SENSOR_NUMS		4
#define MAX_IQ_NUMS		4
#define MAX_SECTIONS_NUMS	4
#define TAG_BLOCK_HEAD_ALIG	64

/*The definitions related to the header information of the sensor IQ file.*/
typedef struct {
	uint32_t size;				/*<*/
	uint32_t offset;			/*<*/
	uint32_t crc;				/*<*/
}Sections;
typedef union {
	Sections section[MAX_SECTIONS_NUMS];
	struct {
		uint32_t size;
		uint32_t offset;
		uint32_t crc;
	} attrs;
}VMAP;
typedef struct {
	uint8_t sections_cnt;
	VMAP vmap;
}IQ;
typedef struct {
	uint8_t iq_cnt;				/*<Number of IQ files corresponding to the sensor*/
	IQ iq_groups[MAX_IQ_NUMS];
}Sensor;
struct  __attribute__((aligned(1024))) sensor_calibration_info {
	uint32_t head;				/*<IQ file header identifier. SSET*/
	uint32_t version;			/*<IQ_CFG_VERSION*/
	uint32_t head_crc;			/*<Header structure verification*/
	uint32_t uncomp_fw_crc;			/*<Uncompressed data verification*/
	uint32_t comp_fw_crc;			/*<Compressed data verification*/
	uint32_t uncomp_len;			/*<Uncompressed data length*/
	uint32_t com_len;			/*<Compressed data length*/
	uint32_t sensor_cnt;			/*<Number of effective sensors.*/
	uint32_t per_max_size;			/*<Maximum length of each IQ file.*/
	Sensor sensor[MAX_SENSOR_NUMS];
};
struct sensor_calibration_head {
	struct sensor_calibration_info info;
	uint8_t data[0]; /* Just a way for get data */
};
#define SENSOR_CALIBRATION_HEAD_SIZE	sizeof(struct sensor_calibration_head)

/*To ISP drivers*/
struct tx_isp_sections{
	uint8_t *vaddr;
	uint32_t size;
	uint32_t crc;
	uint8_t ready_init;
};
typedef union{
	struct tx_isp_sections section[MAX_SECTIONS_NUMS];
	struct {
		uint8_t *vaddr;
		uint32_t size;
		uint32_t crc;
	} attrs;
}IQData;
struct tx_isp_iq_groups{
	uint8_t sections_cnt;
	IQData iq;
};
struct tx_isp_iq_attr {
	struct tx_isp_iq_groups iq_groups[MAX_IQ_NUMS];
};

/* int sensor_write(uint32_t reg,uint8_t* val); */
/* int sensor_read(uint32_t reg,uint8_t* val); */

int riscv_tag_init();
int riscv_sensor_init(uint32_t vinum);
int sensor_array_init(int32_t vinum);

int sensor_setting_init(void);
uint8_t *get_sensor_setting(int sensor_index, int iq_index, int iq_section);
uint32_t get_sensor_setting_len(int sensor_index, int iq_index, int iq_section);
void get_sensor_setting_md5(int sensor_index, int iq_index, int iq_section);
int riscv_sensor_iq_init(uint32_t vinum, tisp_init_par_t *pstTispInitPar);

void sensor_reset(struct sensor_timming_control *setting_timming);
#endif
