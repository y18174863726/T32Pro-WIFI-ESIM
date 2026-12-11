#ifndef __RISCV_HW_I2C_H
#define __RISCV_HW_I2C_H

#include <stdint.h>


typedef struct i2c_msg{
	unsigned int device_addr;
	unsigned int flag;
//#define I2C_M_RD 0x0001
	unsigned int len;
	unsigned char *buf;
} i2c_msg_t;


int  jz_i2c_write(unsigned int index, unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len);
int  jz_i2c_read(unsigned int index, unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len);
#endif
