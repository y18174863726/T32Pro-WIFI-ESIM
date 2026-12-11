#include <stdint.h>
#include <riscv.h>
#include "log.h"
#include "riscv_common.h"
#include "riscv_gpio.h"
#include "riscv_hw_i2c.h"
#include "string.h"


#define SMB0_BASE       (0x10050000)
/* #define SMB1_BASE       (0x10051000) */
/* #define SMB2_BASE       (0x10052000) */

#define I2C_BASE(index) (SMB0_BASE + 0x1000*index)

#define I2C_CTRL        (0x00)
#define I2C_TAR         (0x04)
#define I2C_SAR         (0x08)
#define I2C_DC          (0x10)
#define I2C_SHCNT       (0x14)
#define I2C_SLCNT       (0x18)
#define I2C_FHCNT       (0x1C)
#define I2C_FLCNT       (0x20)
#define I2C_INTST       (0x2C)
#define I2C_INTM        (0x30)
#define I2C_RINTST      (0x34)
#define I2C_RXTL        (0x38)
#define I2C_TXTL        (0x3c)
#define I2C_CINTR       (0x40)
#define I2C_CRXUF       (0x44)
#define I2C_CRXOF       (0x48)
#define I2C_CTXOF       (0x4C)
#define I2C_CRXREQ      (0x50)
#define I2C_CTXABRT     (0x54)
#define I2C_CRXDONE     (0x58)
#define I2C_CACT        (0x5C)
#define I2C_CSTP        (0x60)
#define I2C_CSTT        (0x64)
#define I2C_CGC         (0x68)
#define I2C_ENB         (0x6C)
#define I2C_STA         (0x70)
#define I2C_TXFLR       (0x74)
#define I2C_RXFLR       (0x78)
#define I2C_SDAHD       (0x7C)
#define I2C_TXABRT      (0x80)
#define I2C_DMACR       (0x88)
#define I2C_DMATDLR     (0x8c)
#define I2C_DMARDLR     (0x90)
#define I2C_SDASU       (0x94)
#define I2C_ACKGC       (0x98)
#define I2C_ENSTA       (0x9C)
#define I2C_FLT         (0xA0)

/* #define I2C_FIFO_LEN		(CONFIG_I2C_FIFO_LEN) */
#define I2C_FIFO_LEN		64
#define TX_LEVEL		    (I2C_FIFO_LEN / 2)
#define RX_LEVEL		    (I2C_FIFO_LEN / 2 - 1)
#define TIMEOUT			    0xff
#define DEBUG_INFO		    2
#define DEBUG_WARN		    1

/* 轮询粒度 1 µs；超时预算按绝对时间 200 * 50 µs = 10 ms 折算。 */
#define I2C_POLL_UDELAY		1
#define I2C_POLL_TIMEOUT	(200 * 50 / I2C_POLL_UDELAY)

/* I2C Control Register (I2C_CTRL) */
#define I2C_CTRL_SLVDIS     (1 << 6)    /* after reset slave is disabled */
#define I2C_CTRL_REST       (1 << 5)
#define I2C_CTRL_MATP       (1 << 4)    /* 1: 10bit address 0: 7bit addressing */
#define I2C_CTRL_SATP       (1 << 3)    /* 1: 10bit address 0: 7bit address */
#define I2C_CTRL_SPDF       (2 << 1)    /* fast mode 400kbps */
#define I2C_CTRL_SPDS       (1 << 1)    /* standard mode 100kbps */
#define I2C_CTRL_MD         (1 << 0)    /* master enabled */

/* I2C Status Register (I2C_STA) */
#define I2C_STA_SLVACT      (1 << 6)    /* Slave FSM is not in IDLE state */
#define I2C_STA_MSTACT      (1 << 5)    /* Master FSM is not in IDLE state */
#define I2C_STA_RFF         (1 << 4)    /* RFIFO if full */
#define I2C_STA_RFNE        (1 << 3)    /* RFIFO is not empty */
#define I2C_STA_TFE         (1 << 2)    /* TFIFO is empty */
#define I2C_STA_TFNF        (1 << 1)    /* TFIFO is not full  */
#define I2C_STA_ACT         (1 << 0)    /* I2C Activity Status */

/* I2C DC Register (I2C_DC) */
#define I2C_DC_REST		    (1 << 10)
#define I2C_DC_STP		    (1 << 9)
#define I2C_DC_READ    		(1 << 8)
#define I2C_DC_WRITE   	    (0 << 8)

#define I2C_ENB_I2CENB		(1 << 0)	/* Enable the i2c */

/* i2c interrupt status (I2C_RINTST) */
#define I2C_RINTST_IGC           (1 << 11)
#define I2C_RINTST_ISTT          (1 << 10)
#define I2C_RINTST_ISTP          (1 << 9)
#define I2C_RINTST_IACT          (1 << 8)
#define I2C_RINTST_RXDN          (1 << 7)
#define I2C_RINTST_TXABT         (1 << 6)
#define I2C_RINTST_RDREQ         (1 << 5)
#define I2C_RINTST_TXEMP         (1 << 4)
#define I2C_RINTST_TXOF          (1 << 3)
#define I2C_RINTST_RXFL          (1 << 2)
#define I2C_RINTST_RXOF          (1 << 1)
#define I2C_RINTST_RXUF          (1 << 0)

/* i2c interrupt mask status (I2C_INTM) */
#define I2C_INTM_MIGC		(1 << 11)
#define I2C_INTM_MISTT		(1 << 10)
#define I2C_INTM_MISTP		(1 << 9)
#define I2C_INTM_MIACT		(1 << 8)
#define I2C_INTM_MRXDN		(1 << 7)
#define I2C_INTM_MTXABT		(1 << 6)
#define I2C_INTM_MRDREQ		(1 << 5)
#define I2C_INTM_MTXEMP		(1 << 4)
#define I2C_INTM_MTXOF		(1 << 3)
#define I2C_INTM_MRXFL		(1 << 2)
#define I2C_INTM_MRXOF		(1 << 1)
#define I2C_INTM_MRXUF		(1 << 0)

#define _i2c_read(index,offset)   (*(volatile unsigned int*)(I2C_BASE(index)+offset) )
#define _i2c_write(index,offset,val)  (*(volatile unsigned int*)(I2C_BASE(index)+offset)=val )

#define i2c_readl(index,offset)   _i2c_read(index,offset)
#define i2c_writel(index,offset,val)  _i2c_write(index,offset,val)
#define REG_I2C_STA(index)		(*(volatile unsigned int *)(I2C_BASE(index) + I2C_STA))

static void i2c_reset(unsigned int index)
{
	int timeout = 100;

	i2c_readl(index,I2C_CTXABRT);
	i2c_readl(index,I2C_INTST);
	i2c_writel(index,I2C_ENB, 0);
	while ((i2c_readl(index,I2C_ENSTA) & I2C_ENB_I2CENB) && (--timeout > 0))
		riscv_udelay(10);
	riscv_udelay(10);
	timeout = 100;
	i2c_writel(index,I2C_ENB, I2C_ENB_I2CENB);
	while (!(i2c_readl(index,I2C_ENSTA) & I2C_ENB_I2CENB) && (--timeout > 0))
		riscv_udelay(10);
}

int i2c_write_cpu(unsigned int index,struct i2c_msg *i2c)
{
	int i2c_tar = 0;
	unsigned short reg_tmp;
	int timeout = I2C_POLL_TIMEOUT;

	i2c_tar = i2c_readl(index,I2C_TAR);
	i2c_tar &= ~(1<<12);
	i2c_tar &= ~(0x3ff);
	i2c_tar |= i2c->device_addr;
	i2c_writel(index,I2C_TAR, i2c_tar);

	i2c_writel(index,I2C_TXTL, TX_LEVEL);
	i2c_readl(index,I2C_CSTP);	/* clear STP bit */
	i2c_readl(index,I2C_CTXOF);	/* clear TXOF bit */
	i2c_readl(index,I2C_CTXABRT);	/* clear TXABRT bit */

	while ((i2c_readl(index,I2C_STA) & I2C_STA_TFNF) && (i2c->len > 0)) {
		reg_tmp = *i2c->buf++;
		if (i2c->len == 1) {
			reg_tmp |= I2C_DC_STP;
		}
		i2c_writel(index,I2C_DC, reg_tmp);
		/* printf("reg addr: %x; reg val: %x-%x\n", i2c_readl(index,I2C_TAR), i2c_readl(index,I2C_DC), reg_tmp); */ 
		i2c->len -= 1;
	}

	if (i2c->len == 0) {
		i2c_writel(index,I2C_TXTL, 0);
	}

	while (!(i2c_readl(index,I2C_STA) & I2C_STA_TFE) && (--timeout > 0))
	{
		riscv_udelay(I2C_POLL_UDELAY);
	}
    if (!timeout) {
        //jz_i2c_dump(i2c_ctl);
        printf("timeout i2c tx fifo is full\n");
    }

#if 0
	reg_tmp = I2C_INTM_MTXEMP | I2C_INTM_MTXABT | I2C_INTM_MTXOF;
	reg_tmp |= I2C_INTM_MISTP;
	i2c_writel(index, I2C_INTM, reg_tmp);
#else
	reg_tmp = I2C_RINTST_TXEMP | I2C_RINTST_TXABT | I2C_RINTST_TXOF;
	i2c_writel(index,I2C_RINTST, reg_tmp);
#endif
    timeout=I2C_POLL_TIMEOUT;
	while (!(i2c_readl(index,I2C_RINTST) & I2C_RINTST_ISTP) && (--timeout > 0))
	{
		riscv_udelay(I2C_POLL_UDELAY);
	}

	if (!timeout) {
		printf("timeout issue\n");
		i2c_reset(index);
		return -1;
	}

	reg_tmp = i2c_readl(index,I2C_TXABRT);
	if (reg_tmp) {
        if ((reg_tmp & 0x01) == 0x01) {
            printf("I2C%d i2c address mismatch\n", index);
        } else {
            printf("I2C%d TXABRT: %x\n", index, reg_tmp);
        }
		i2c_readl(index,I2C_CTXABRT);
		i2c_reset(index);
        return -1;
	}

	return 0;
}
void i2c_read_cpu(unsigned int index,struct i2c_msg *i2c)
{
	unsigned int i2c_dc = 0;
	int i2c_tar = 0;
	unsigned int i = 0;

	//i2c_jz_reset();

	i2c_tar = i2c_readl(index,I2C_TAR);
	i2c_tar &= ~(1<<12);
	i2c_tar &= ~(0x3ff);
	i2c_tar |= i2c->device_addr;
	i2c_writel(index,I2C_TAR, i2c_tar);

	i2c_writel(index,I2C_RXTL, RX_LEVEL);

	i2c_readl(index,I2C_CSTP);	/* clear STP bit */
	i2c_readl(index,I2C_CTXOF);	/* clear TXOF bit */
	i2c_readl(index,I2C_CTXABRT);	/* clear TXABRT bit */

	for(i=0;i<(i2c->len);i++) {
		i2c_dc = 0;
		i2c_dc |= (1<<8);

		if(i==0)
		{
			i2c_dc |= I2C_DC_REST;	/*restart*/
		}
		else if(i== i2c->len - 1)
		{
			i2c_dc |= I2C_DC_STP;	/*stop*/
		}

		i2c_writel(index,I2C_DC, i2c_readl(index,I2C_DC) | i2c_dc);

		while(!(REG_I2C_STA(index) & I2C_STA_RFNE));

		i2c->buf[i] = (i2c_readl(index,I2C_DC) & 0xff);
	}
}


int  jz_i2c_write(unsigned int index, unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len)
{
	i2c_msg_t i2c;
	unsigned char buffer_dest[32];

	i2c.buf = buffer_dest;

	i2c.device_addr = chip;
	//i2c.flag = !I2C_M_RD;
	i2c.len = alen + len;
	switch(alen) {
	case 2:
		i2c.buf[0] = (addr >> 8) & 0xff;
		i2c.buf[1] = addr & 0xff;
		break;
	case 1:
		i2c.buf[0] = addr & 0xff;
		break;
	default:
		break;
	}

	memcpy(&i2c.buf[alen], buffer, len);

	return i2c_write_cpu(index,&i2c);

}


int  jz_i2c_read(unsigned int index, unsigned char chip, unsigned int addr, int alen, unsigned char *buffer, int len)
{

	i2c_msg_t i2c[2];
	unsigned char temp[2];

	i2c[0].buf = temp;
	i2c[0].device_addr = chip;
	//i2c[0].flag = !I2C_M_RD;
	i2c[0].len = alen;
	switch(alen) {
	case 2:
		i2c[0].buf[0] = (addr >> 8) & 0xff;
		i2c[0].buf[1] = addr & 0xff;
		break;
	case 1:
		i2c[0].buf[0] = addr & 0xff;
		break;
	default:
		break;
	}
	int ret =  i2c_write_cpu(index,&i2c[0]);
    if (ret != 0) {
        return -1;
    }

	i2c[1].buf = buffer;
	i2c[1].device_addr = chip;
	//i2c[1].flag = I2C_M_RD;
	i2c[1].len = len;
	i2c_read_cpu(index,&i2c[1]);

	return 0;
}

