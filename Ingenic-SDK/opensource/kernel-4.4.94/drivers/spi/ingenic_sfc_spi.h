#ifndef __LINUX_SPI_INGENIC_SFC_H
#define __LINUX_SPI_INGENIC_SFC_H

#include <linux/interrupt.h>
#include <linux/dmaengine.h>

/*
 * ingenic_sfc_spi.h - SFC1 controller used as SSI four-wire SPI master
 *
 * Ported from jz_sfc_spi.h (old kernel) to 4.4.94 kernel framework.
 * Uses SFC1 hardware registers to implement standard SPI protocol.
 */

struct ingenic_sfc_spi_info {
	u8	chnl;
	u16	bus_num;
	u8	src_clk;
	unsigned long	max_clk;
	unsigned long	board_size;
	struct spi_board_info	*board_info;
	u32	num_chipselect;
	u32	allow_cs_same;
	unsigned int chipselects[2];

	void (*set_cs)(struct ingenic_sfc_spi_info *spi, u8 cs, unsigned int pol);
	void (*pins_config)(void);
};

/*************************************************************************
 * SFC Register Definitions (used as SSI four-wire SPI)
 *************************************************************************/
#define SFC_GLB0		(0x0000)
#define SFC_DEV_CONF		(0x0004)
#define SFC_DEV_STA_EXP		(0x0008)
#define SFC_DEV_STA_RT		(0x000c)
#define SFC_DEV_STA_MSK		(0x0010)
#define SFC_TRAN_CONF(n)	(0x0014 + (n * 4))
#define SFC_DEV_ADDR(n)		(0x0030 + (n * 4))
#define SFC_DEV_ADDR_PLUS(n)	(0x0048 + (n * 4))
#define SFC_TRAN_LEN		(0x002c)
#define SFC_MEM_ADDR		(0x0060)
#define SFC_TRIG		(0x0064)
#define SFC_SR			(0x0068)
#define SFC_SCR			(0x006c)
#define SFC_INTC		(0x0070)
#define SFC_FSM			(0x0074)
#define SFC_CGE			(0x0078)
#define SFC_CMD_IDX		(0x007c)
#define SFC_COL_ADDR		(0x0080)
#define SFC_ROW_ADDR		(0x0084)
#define SFC_STA_ADDR0		(0x0088)
#define SFC_STA_ADDR1		(0x008c)
#define SFC_DES_ADDR		(0x0090)
#define SFC_GLB1		(0x0094)
#define SFC_DEV1_STA_RT		(0x0098)
#define SFC_TRAN_CONF1(n)	(0x009c + (n * 4))
#define SFC_LUT			(0x0800)
#define SFC_DR			(0x1000)

/* SFC_GLB0 */
#define GLB_POLL_TIME_OFFSET	(16)
#define GLB_POLL_TIME_MSK	(0xffff << GLB_POLL_TIME_OFFSET)
#define GLB_DES_EN		(1 << 15)
#define GLB_CDT_EN		(1 << 14)
#define GLB_TRAN_DIR		(1 << 13)
#define GLB_TRAN_DIR_OFFSET	(13)
#define GLB_TRAN_DIR_WRITE	(1)
#define GLB_TRAN_DIR_READ	(0)
#define GLB_THRESHOLD_OFFSET	(7)
#define GLB_THRESHOLD_MSK	(0x3f << GLB_THRESHOLD_OFFSET)
#define GLB_OP_MODE		(1 << 6)
#define GLB_OP_OFF		(6)
#define SLAVE_MODE		(0x0)
#define DMA_MODE		(0x1)
#define GLB_PHASE_NUM_OFFSET	(3)
#define GLB_PHASE_NUM_MSK	(0x7 << GLB_PHASE_NUM_OFFSET)
#define GLB_WP_EN		(1 << 2)
#define GLB_BURST_MD_OFFSET	(0)
#define GLB_BURST_MD_MSK	(0x3 << GLB_BURST_MD_OFFSET)

/* SFC_DEV_CONF */
#define DEV_CONF_STA_ENDIAN		(31)
#define STA_ENDIAN_LSB			(0 << DEV_CONF_STA_ENDIAN)
#define STA_ENDIAN_MSB			(1 << DEV_CONF_STA_ENDIAN)
#define DEV_CONF_SMP_DELAY_OFFSET	(16)
#define DEV_CONF_SMP_DELAY_MSK		(0x1f << DEV_CONF_SMP_DELAY_OFFSET)
#define DEV_CONF_SMP_DELAY_0		(0)
#define DEV_CONF_SMP_DELAY_45		(1)
#define DEV_CONF_SMP_DELAY_90		(2)
#define DEV_CONF_SMP_DELAY_135		(3)
#define DEV_CONF_SMP_DELAY_180		(4)
#define DEV_CONF_SMP_DELAY_225		(5)
#define DEV_CONF_SMP_DELAY_270		(6)
#define DEV_CONF_SMP_DELAY_315		(7)
#define DEV_CONF_SMP_DELAY_1		(8)
#define DEV_CONF_SMP_DELAY_2		(16)
#define DEV_CONF_CMD_TYPE		(1 << 15)
#define DEV_CONF_STA_TYPE_OFFSET	(13)
#define DEV_CONF_STA_TYPE_MSK		(1 << DEV_CONF_STA_TYPE_OFFSET)
#define DEV_CONF_THOLD_OFFSET		(11)
#define DEV_CONF_THOLD_MSK		(0x3 << DEV_CONF_THOLD_OFFSET)
#define DEV_CONF_TSETUP_OFFSET		(9)
#define DEV_CONF_TSETUP_MSK		(0x0 << DEV_CONF_TSETUP_OFFSET)
#define DEV_CONF_TSH_OFFSET		(5)
#define DEV_CONF_TSH_MSK		(0xf << DEV_CONF_TSH_OFFSET)
#define DEV_CONF_CPHA			(1 << 4)
#define DEV_CONF_CPOL			(1 << 3)
#define DEV_CONF_CEDL			(1 << 2)
#define DEV_CONF_HOLDDL		(1 << 1)
#define DEV_CONF_WPDL			(1 << 0)

/* SFC_TRAN_CONF0 */
#define TRAN_CONF0_CLK_OFFSET		(29)
#define TRAN_CONF0_CLK_MSK		(0x7 << TRAN_CONF0_CLK_OFFSET)
#define TRAN_CONF0_ADDR_WIDTH_OFFSET	(26)
#define TRAN_CONF0_ADDR_WIDTH_MSK	(0x7 << TRAN_CONF0_ADDR_WIDTH_OFFSET)
#define TRAN_CONF0_POLL_EN		(1 << 25)
#define TRAN_CONF0_POLL_OFFSET		(25)
#define TRAN_CONF0_CMDEN_OFFSET		(24)
#define TRAN_CONF0_CMD_EN		(1 << 24)
#define TRAN_CONF0_PHASE_FORMAT		(1 << 23)
#define TRAN_CONF0_FMAT_OFFSET		(23)
#define TRAN_CONF0_DMYBITS_OFFSET	(17)
#define TRAN_CONF0_DMYBITS_MSK		(0x3f << TRAN_CONF0_DMYBITS_OFFSET)
#define TRAN_CONF0_DATEEN_OFFSET	(16)
#define TRAN_CONF0_DATEEN		(1 << 16)
#define TRAN_CONF0_CMD_OFFSET		(0)
#define TRAN_CONF0_CMD_MSK		(0xffff << TRAN_CONF0_CMD_OFFSET)

/* SFC_TRAN_CONF1 */
#define TRAN_CONF1_DATA_ENDIAN		(1 << 18)
#define TRAN_CONF1_DATA_ENDIAN_OFFSET	(18)
#define TRAN_CONF1_WORD_UNIT_OFFSET	(16)
#define TRAN_CONF1_WORD_UNIT_MSK	(3 << 16)
#define TRAN_CONF1_TRAN_MODE_OFFSET	(4)
#define TRAN_CONF1_TRAN_MODE_MSK	(0xf << TRAN_CONF1_TRAN_MODE_OFFSET)
#define TRAN_CONF1_SPI_STANDARD		(0x0)

/* SFC_TRIG */
#define TRIG_FLUSH		(1 << 2)
#define TRIG_STOP		(1 << 1)
#define TRIG_START		(1 << 0)

/* SFC_SR */
#define SFC_FIFONUM_OFFSET	(16)
#define SFC_FIFONUM_MSK		(0x7f << SFC_FIFONUM_OFFSET)
#define SFC_BUSY_OFFSET		(5)
#define SFC_BUSY_MSK		(0x3 << SFC_BUSY_OFFSET)
#define SFC_END			(1 << 4)
#define SFC_TRAN_REQ		(1 << 3)
#define SFC_RECE_REQ		(1 << 2)
#define SFC_OVER		(1 << 1)
#define SFC_UNDER		(1 << 0)

/* SFC_SCR */
#define CLR_END			(1 << 4)
#define CLR_TREQ		(1 << 3)
#define CLR_RREQ		(1 << 2)
#define CLR_OVER		(1 << 1)
#define CLR_UNDR		(1 << 0)

/* SFC_INTC */
#define MASK_END		(1 << 4)
#define MASK_TREQ		(1 << 3)
#define MASK_RREQ		(1 << 2)
#define MASK_OVER		(1 << 1)
#define MASK_UNDR		(1 << 0)

/* SFC_GLB1 */
#define GLB1_DQS_EN		(1 << 2)
#define GLB1_CHIP_SEL_OFFSET	(0)
#define GLB1_CHIP_SEL_MSK	(0x3)

#define SFC_FIFO_LEN		(63)
#define N_MAX			6
#define THRESHOLD		(1)

/* Mode definitions */
#define R_MODE			0x1
#define W_MODE			0x2
#define RW_MODE			(R_MODE | W_MODE)

#define SPI_DMA_ACK		0x1
#define SPI_COMPLETE		5

#define INGENIC_SFC_SSI_MAX_FIFO_ENTRIES	128
#define INGENIC_SFC_SSI_DMA_BURST_LENGTH	16

#define FIFO_W8			8
#define FIFO_W16		16
#define FIFO_W32		32

#define SPI_BITS_8		8
#define SPI_BITS_16		16
#define SPI_BITS_32		32

#define SPI_8BITS		1
#define SPI_16BITS		2
#define SPI_32BITS		4

/* tx rx threshold from 0x0 to 0xF */
#define SSI_FULL_THRESHOLD		0xF
#define SSI_TX_FIFO_THRESHOLD		0x1
#define SSI_RX_FIFO_THRESHOLD		(SSI_FULL_THRESHOLD - SSI_TX_FIFO_THRESHOLD)
#define SSI_SAFE_THRESHOLD		0x1

#define CPU_ONCE_BLOCK_ENTRIES		((SSI_FULL_THRESHOLD - SSI_TX_FIFO_THRESHOLD) * 8)

#define MAX_SSI_INTR		10000

#define BUFFER_SIZE		PAGE_SIZE

#define SUSPND			(1 << 0)
#define SPIBUSY			(1 << 1)
#define RXBUSY			(1 << 2)
#define TXBUSY			(1 << 3)

#define SPI_BITS_SUPPORT	(SPI_BITS_8 | SPI_BITS_16 | SPI_BITS_32)

struct ingenic_sfc_spi {
	struct spi_bitbang	bitbang;
	struct clk		*clk_gate;
	struct clk		*clk_cgu;
	unsigned int		clk_flag;
	unsigned int		set_clk_flag;
	struct completion	done;
	struct completion	done_rx;
	struct completion	done_tx_dma;
	struct completion	done_rx_dma;

	spinlock_t		lock;
	spinlock_t		txrx_lock;

	unsigned int		state;

	u8			chnl;
	u8			rw_mode;
	u8			spi_mode;
	u8			use_dma;
	u8			is_first;

	u8			bits_per_word;
	u8			transfer_unit_size;
	u8			tx_trigger;
	u8			rx_trigger;
	u8			dma_tx_unit;
	u8			dma_rx_unit;
	u8			txfifo_width;
	u8			rxfifo_width;
	u32			fifodepth;

	const u8		*tx;
	u8			*rx;

	void			*buffer;
	dma_addr_t		buffer_dma;

	void __iomem		*iomem;
	unsigned long		phys;
	int			irq;
	u32			len;
	u32			rlen;
	u32			count;
	u32			dma_flag;

	void (*set_cs)(struct ingenic_sfc_spi_info *spi, u8 cs, unsigned int pol);

	u32 (*get_rx)(struct ingenic_sfc_spi *);
	u32 (*get_tx)(struct ingenic_sfc_spi *);
	int (*txrx_bufs)(struct spi_device *spi, struct spi_transfer *t);
	irqreturn_t (*irq_callback)(struct ingenic_sfc_spi *);

#ifdef CONFIG_DMA_ENGINE
	struct dma_chan		*txchan;
	struct dma_chan		*rxchan;
	struct scatterlist	*sg_rx;
	struct scatterlist	*sg_tx;
#endif

	unsigned long		max_clk;
	unsigned long		spi_clk;

	struct ingenic_sfc_intr_cnt *g_intr;

	struct resource		*ioarea;
	struct spi_master	*master;
	struct device		*dev;
	struct ingenic_sfc_spi_info *pdata;
};

struct ingenic_sfc_intr_cnt {
	int dma_tx_cnt;
	int dma_rx_cnt;
	int ssi_intr_cnt;
	int max_ssi_intr;
	int ssi_txi;
	int ssi_rxi;
	int ssi_eti;
	int ssi_eri;
	int ssi_rlen;
	int dma_tx_err;
	int dma_tx_end;
	int dma_rx_err;
	int dma_rx_end;
};

/*
 * Register access helpers
 */
static inline void sfc_writel(struct ingenic_sfc_spi *spi, unsigned short offset, u32 value)
{
	writel(value, spi->iomem + offset);
}

static inline u32 sfc_readl(struct ingenic_sfc_spi *spi, unsigned short offset)
{
	return readl(spi->iomem + offset);
}

/*
 * CE (chip enable) control
 */
static inline void sfc_select_ce_low(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp &= ~DEV_CONF_CEDL;
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

static inline void sfc_select_ce_high(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp |= DEV_CONF_CEDL;
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

/*
 * Transfer direction
 */
static inline void sfc_set_transferdir(struct ingenic_sfc_spi *spi, u32 value)
{
	u32 tmp = sfc_readl(spi, SFC_GLB0);
	if (value & W_MODE)
		tmp |= GLB_TRAN_DIR;
	else
		tmp &= ~GLB_TRAN_DIR;
	sfc_writel(spi, SFC_GLB0, tmp);
}

/*
 * Data register access
 */
static inline void sfc_transmit_data(struct ingenic_sfc_spi *spi, u32 value)
{
	sfc_writel(spi, SFC_DR, value);
}

/*
 * Frame length / word unit configuration
 */
static inline void sfc_set_frame_length(struct ingenic_sfc_spi *spi, u32 len)
{
	u32 tmp;

	/* Configure phase number = 1 for generic SPI peripheral */
	tmp = sfc_readl(spi, SFC_GLB0);
	tmp &= ~((1 << 4) | (1 << 5));
	tmp |= (1 << 3);
	sfc_writel(spi, SFC_GLB0, tmp);

	tmp = sfc_readl(spi, SFC_TRAN_CONF1(0));
	switch (len) {
	case FIFO_W8:
		tmp &= ~(0x3 << 16);
		break;
	case FIFO_W16:
		tmp = (tmp & ~(0x3 << 16)) | (0x1 << 16);
		break;
	case FIFO_W32:
		tmp = (tmp & ~(0x3 << 16)) | (0x1 << 17);
		break;
	default:
		break;
	}
	sfc_writel(spi, SFC_TRAN_CONF1(0), tmp);
}

static inline void sfc_set_tran_conf1(struct ingenic_sfc_spi *spi)
{
	sfc_writel(spi, SFC_TRAN_CONF1(0), 0x0 << 17);
}

/*
 * Command enable / configuration
 */
static inline void sfc_set_cmd_en(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_TRAN_CONF(0));
	tmp |= TRAN_CONF0_CMD_EN;
	sfc_writel(spi, SFC_TRAN_CONF(0), tmp);
}

static inline void sfc_set_cmd(struct ingenic_sfc_spi *spi, u32 value)
{
	u32 tmp = sfc_readl(spi, SFC_TRAN_CONF(0));
	tmp &= ~0xffff;
	tmp |= (value & 0xffff);
	sfc_writel(spi, SFC_TRAN_CONF(0), tmp);
}

/*
 * Endian control (MSB/LSB)
 */
static inline void sfc_set_tx_msb(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp |= (0x1 << 31);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

static inline void sfc_set_tx_lsb(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp &= ~(0x1 << 31);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

static inline void sfc_set_rx_msb(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp |= (0x1 << 31);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

static inline void sfc_set_rx_lsb(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp &= ~(0x1 << 31);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

/*
 * Clock phase / polarity
 */
static inline void sfc_set_spi_clock_phase(struct ingenic_sfc_spi *spi, unsigned int cpha)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp = (tmp & ~DEV_CONF_CPHA) | (cpha ? DEV_CONF_CPHA : 0);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

static inline void sfc_set_spi_clock_polarity(struct ingenic_sfc_spi *spi, unsigned int cpol)
{
	u32 tmp = sfc_readl(spi, SFC_DEV_CONF);
	tmp = (tmp & ~DEV_CONF_CPOL) | (cpol ? DEV_CONF_CPOL : 0);
	sfc_writel(spi, SFC_DEV_CONF, tmp);
}

/*
 * Interrupt control
 */
static inline void sfc_disable_tx_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_tx_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_rx_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_rx_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_all_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= 0x1f;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_all_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~0x1f;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_tx_error_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_rx_error_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_tx_error_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_rx_error_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_fifo_half_empty_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_fifo_half_empty_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_TREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_enable_fifo_half_full_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp &= ~MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_fifo_half_full_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_RREQ;
	sfc_writel(spi, SFC_INTC, tmp);
}

static inline void sfc_disable_end_intr(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_INTC);
	tmp |= MASK_END;
	sfc_writel(spi, SFC_INTC, tmp);
}

/*
 * Transfer control
 */
static inline void sfc_start_transmit(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_TRIG);
	tmp |= TRIG_START;
	sfc_writel(spi, SFC_TRIG, tmp);
}

static inline void sfc_finish_transmit(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_TRIG);
	tmp |= TRIG_STOP;
	sfc_writel(spi, SFC_TRIG, tmp);
}

static inline void sfc_flush_fifo(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_TRIG);
	tmp |= TRIG_FLUSH;
	sfc_writel(spi, SFC_TRIG, tmp);
}

static inline void sfc_enable_receive(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_TRAN_CONF(0));
	tmp |= 1 << 16;
	sfc_writel(spi, SFC_TRAN_CONF(0), tmp);
}

static inline void sfc_set_transfer_len(struct ingenic_sfc_spi *spi, u32 val)
{
	sfc_writel(spi, SFC_TRAN_LEN, val);
}

/*
 * Error / status clear
 */
static inline void sfc_clear_errors(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_SCR);
	tmp |= (CLR_UNDR | CLR_OVER | CLR_END);
	sfc_writel(spi, SFC_SCR, tmp);
}

static inline void sfc_clear_treq(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_SCR);
	tmp |= CLR_TREQ;
	sfc_writel(spi, SFC_SCR, tmp);
}

static inline void sfc_clear_rreq(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_SCR);
	tmp |= CLR_RREQ;
	sfc_writel(spi, SFC_SCR, tmp);
}

/*
 * Trigger / threshold
 */
static inline void sfc_set_tx_trigger(struct ingenic_sfc_spi *spi, u32 val)
{
	u32 tmp = sfc_readl(spi, SFC_GLB0);
	tmp = (tmp & ~GLB_THRESHOLD_MSK) | ((val) / 8) << GLB_THRESHOLD_OFFSET;
	sfc_writel(spi, SFC_GLB0, tmp);
}

static inline void sfc_set_rx_trigger(struct ingenic_sfc_spi *spi, u32 val)
{
	u32 tmp = sfc_readl(spi, SFC_GLB0);
	tmp = (tmp & ~GLB_THRESHOLD_MSK) | ((val) / 8) << GLB_THRESHOLD_OFFSET;
	sfc_writel(spi, SFC_GLB0, tmp);
}

static inline void sfc_set_wp_en(struct ingenic_sfc_spi *spi)
{
	u32 tmp = sfc_readl(spi, SFC_GLB0);
	tmp |= 0x1 << 2;
	sfc_writel(spi, SFC_GLB0, tmp);
}

static inline void sfc_set_glb1(struct ingenic_sfc_spi *spi)
{
	sfc_writel(spi, SFC_GLB1, 0);
}

/*
 * FIFO status
 */
static inline u32 sfc_get_txrxfifo_count(struct ingenic_sfc_spi *spi)
{
	return (sfc_readl(spi, SFC_SR) & SFC_FIFONUM_MSK) >> SFC_FIFONUM_OFFSET;
}

static inline int sfc_rxfifo_half_full(struct ingenic_sfc_spi *spi)
{
	return sfc_readl(spi, SFC_SR) & SFC_RECE_REQ;
}

static inline int sfc_txfifo_half_empty(struct ingenic_sfc_spi *spi)
{
	return sfc_readl(spi, SFC_SR) & SFC_TRAN_REQ;
}

static inline int sfc_ssi_underrun(struct ingenic_sfc_spi *spi)
{
	return sfc_readl(spi, SFC_SR) & SFC_UNDER;
}

static inline int sfc_ssi_end(struct ingenic_sfc_spi *spi)
{
	return sfc_readl(spi, SFC_SR) & SFC_END;
}

static inline int sfc_ssi_overrun(struct ingenic_sfc_spi *spi)
{
	return sfc_readl(spi, SFC_SR) & SFC_OVER;
}

/*
 * Debug register dump
 */
static inline void sfc_dump_reg(struct ingenic_sfc_spi *hw, const char *str)
{
	int i;
	printk("%s\n", str);
	printk("SFC_GLB0     :0x%08x\n", sfc_readl(hw, SFC_GLB0));
	printk("SFC_GLB1     :0x%08x\n", sfc_readl(hw, SFC_GLB1));
	printk("SFC_DEV_CONF :0x%08x\n", sfc_readl(hw, SFC_DEV_CONF));
	printk("SFC_DEV_STA_RT:0x%08x\n", sfc_readl(hw, SFC_DEV_STA_RT));
	printk("SFC_TRAN_LEN :0x%08x\n", sfc_readl(hw, SFC_TRAN_LEN));
	for (i = 0; i < 6; i++)
		printk("SFC_TRAN_CONF(%d) :0x%08x\n", i, sfc_readl(hw, SFC_TRAN_CONF(i)));
	for (i = 0; i < 6; i++)
		printk("SFC_TRAN_CONF1(%d):0x%08x\n", i, sfc_readl(hw, SFC_TRAN_CONF1(i)));
	printk("SFC_SR       :0x%08x\n", sfc_readl(hw, SFC_SR));
	printk("SFC_SCR      :0x%08x\n", sfc_readl(hw, SFC_SCR));
	printk("SFC_INTC     :0x%08x\n", sfc_readl(hw, SFC_INTC));
	printk("SFC_FSM      :0x%08x\n", sfc_readl(hw, SFC_FSM));
	printk("SFC_CGE      :0x%08x\n", sfc_readl(hw, SFC_CGE));
}

#endif /* __LINUX_SPI_INGENIC_SFC_H */
