#ifndef __RISCV_SOFTI2C_H
#define __RISCV_SOFTI2C_H

#include <stdint.h>

struct i2c {
	unsigned int scl;
	unsigned int sda;
};

void i2c_init(uint8_t sda_pin,uint8_t scl_pin);

void riscv_gpio_out(uint8_t pin, uint8_t bit);
uint32_t riscv_read_gpio(uint8_t pin);

void i2c_write_sda(int bit);
uint32_t i2c_read_sda();
void i2c_scl(int bit);
void send_start();
void send_stop();
void send_reset();
void send_ack(uint32_t ack);
uint32_t write_byte(uint8_t data);
uint8_t read_byte(int ack);

int i2c_read(unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len);
int i2c_write(unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len);
#endif
