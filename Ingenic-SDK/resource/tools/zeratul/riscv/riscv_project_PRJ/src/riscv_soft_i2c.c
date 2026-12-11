#include <stdint.h>
#include <riscv.h>
#include "log.h"
#include "riscv_common.h"
#include "riscv_gpio.h"


static uint8_t i2c_sda_pin=0,i2c_scl_pin=0;
void i2c_init(uint8_t sda_pin,uint8_t scl_pin)
{
    i2c_sda_pin = sda_pin;
    i2c_scl_pin = scl_pin;
    uint8_t da_port = sda_pin/32;
    uint8_t da_pin  = sda_pin%32;
    uint8_t cl_port = scl_pin/32;
    uint8_t cl_pin  = scl_pin%32;
    *(volatile uint32_t *)(GPIO_PXINTC(da_port))= (1U<<da_pin);
    *(volatile uint32_t *)(GPIO_PXMSKS(da_port))= (1U<<da_pin) ;

    *(volatile uint32_t *)(GPIO_PXINTC(cl_port))= (1U<<cl_pin);
    *(volatile uint32_t *)(GPIO_PXMSKS(cl_port))= (1U<<cl_pin) ;
}

void i2c_write_sda(int bit)
{
	gpio_direction_output(i2c_sda_pin,bit);
}

uint32_t i2c_read_sda()
{
    return riscv_read_gpio(i2c_sda_pin);
}


void i2c_scl(int bit)
{
    gpio_direction_output(i2c_scl_pin,bit);
}

void send_start()
{
    riscv_udelay(5);
    i2c_write_sda(1);
    riscv_udelay(5);
    i2c_scl(1);
    riscv_udelay(5);
    i2c_write_sda(0);
    riscv_udelay(5);
}

void send_stop()
{
    i2c_scl(0);
    riscv_udelay(5);
    i2c_write_sda(0);
    riscv_udelay(5);
    i2c_scl(1);
    riscv_udelay(5);
    i2c_write_sda(1);
    riscv_udelay(5);
}

void   send_reset()
{
    int j=0;
    i2c_scl(1);
    i2c_write_sda(1);

    for(j=0;j<9;j++){
        i2c_scl(0);
        riscv_udelay(10);
        i2c_scl(1);
        riscv_udelay(10);
    }

    send_stop();

}

void   send_ack(uint32_t ack)
{
    i2c_scl(0);
    riscv_udelay(5);
    i2c_write_sda(ack);
    riscv_udelay(5);
    i2c_scl(1);
    riscv_udelay(10);
    i2c_scl(0);
    riscv_udelay(5);
}

uint32_t  write_byte(uint8_t data)
{
    int j;
    int nack=0;

//    for(i=0;i<len;i++){
        for(j=0;j<8;j++){
            i2c_scl(0);
            riscv_udelay(3);
            i2c_write_sda(data&0x80);
            riscv_udelay(7);
            i2c_scl(1);
            riscv_udelay(10);
            data <<=1;
        }

        i2c_scl(0);
        i2c_write_sda(1);
        riscv_udelay(7);
        nack = i2c_read_sda();
        if(nack)
        {
           // printf("NACK\n");
        }
        riscv_udelay(3);
        i2c_scl(1);
        riscv_udelay(10);
        i2c_scl(0);
        riscv_udelay(10);
//    }

    return nack;
}

uint8_t   read_byte(int ack)
{
    int data;
    int j;

    i2c_write_sda(1);

    data=0;
    for(j=0;j<8;j++){
        i2c_scl(0);
        riscv_udelay(7);
        data <<= 1;
        data |= i2c_read_sda();
        riscv_udelay(3);
        i2c_scl(1);
        riscv_udelay(10);
    }
    send_ack(ack);
    return data;
}

/* #define DEBUG */
int  i2c_read(unsigned char chip,
		unsigned int addr, int alen, unsigned char *buffer, int len)
{
	int shift;
#ifdef DEBUG
	printf_debug("i2c_read: chip %x addr %x alen %d buffer %p len %d\n",
			chip, addr, alen, buffer, len);
#endif
	/*
	 * Do the addressing portion of a write cycle to set the
	 * chip's address pointer.  If the address length is zero,
	 * don't do the normal write cycle to set the address pointer,
	 * there is no address pointer in this chip.
	 */
	send_start();
	if(alen > 0) {
		if(write_byte(chip << 1)) {	/* write cycle */
			send_stop();
			printf("i2c_read, no chip responded %02X\n", chip);
			return(1);
		}
		shift = (alen-1) * 8;
		while(alen-- > 0) {
			if(write_byte(addr >> shift)) {
				printf("i2c_read, address not <ACK>ed\n");
				return(1);
			}
			shift -= 8;
		}

		/* Some I2C chips need a stop/start sequence here,
		 * other chips don't work with a full stop and need
		 * only a start.  Default behaviour is to send the
		 * stop/start sequence.
		 */
#ifdef CONFIG_SOFT_I2C_READ_REPEATED_START
		send_start();
#else
		send_stop();
		send_start();
#endif
	}
	/*
	 * Send the chip address again, this time for a read cycle.
	 * Then read the data.  On the last byte, we do a NACK instead
	 * of an ACK(len == 0) to terminate the read.
	 */
	write_byte((chip << 1) | 1);	/* read cycle */
	while(len-- > 0) {
		*buffer++ = read_byte(len == 0);
	}
	send_stop();
	return(0);
}

int  i2c_write(unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len)
{
	int shift, failures = 0;

#ifdef DEBUG
	printf_debug("i2c_write: chip %x addr %x alen %d buffer %p len %d\n",
		chip, addr, alen, buffer, len);
#endif
	send_start();
	if(write_byte(chip << 1)) {	/* write cycle */
		send_stop();
		printf("i2c_write, no chip responded %02X reg 0x%x\n", chip, addr);
		return(1);
	}
	shift = (alen-1) * 8;
	while(alen-- > 0) {
		if(write_byte(addr >> shift)) {
			printf("i2c_write, address not <ACK>ed\n");
			return(1);
		}
		shift -= 8;
	}

	while(len-- > 0) {
		if(write_byte(*buffer++)) {
			failures++;
		}
	}
	send_stop();
	return(failures);
}
