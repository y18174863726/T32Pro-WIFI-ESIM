/* linux/drivers/spi/ingenic_sfc_spi.c
 *
 * SFC1 controller used as SSI four-wire SPI master driver.
 * Ported from jz_sfc_spi.c (old kernel) to 4.4.94 kernel framework,
 * using ingenic_spi.c as the reference for DT/devm APIs.
 *
 * Copyright (c) 2010 Ingenic
 * Author: Shumb <sbhuang@ingenic.cn>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/init.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/gpio.h>
#include <linux/platform_device.h>
#include <linux/spi/spi.h>
#include <linux/spi/spi_bitbang.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/completion.h>
#include <asm/uaccess.h>
#include <asm/irq.h>
#include <asm/io.h>

#include "ingenic_sfc_spi.h"

/* #define SSI_DEGUG */
#ifdef SSI_DEGUG
#define print_dbg(format, arg...)	printk(format, ## arg)
#else
#define print_dbg(format, arg...)
#endif

#define INGENIC_SFC_SPI_RX_BUF(type)					\
u32 ingenic_sfc_spi_rx_buf_##type(struct ingenic_sfc_spi *hw)		\
{									\
	u32 data = sfc_readl(hw, SFC_DR);				\
	type *rx = (type *)hw->rx;					\
	*rx++ = (type)(data);						\
	hw->rx = (u8 *)rx;						\
	return (u32)data;						\
}

#define INGENIC_SFC_SPI_TX_BUF(type)					\
u32 ingenic_sfc_spi_tx_buf_##type(struct ingenic_sfc_spi *hw)		\
{									\
	u32 data;							\
	const type *tx = (type *)hw->tx;				\
	data = *tx++;							\
	hw->tx = (u8 *)tx;						\
	sfc_transmit_data(hw, data);					\
	return (u32)data;						\
}

INGENIC_SFC_SPI_RX_BUF(u8)
INGENIC_SFC_SPI_TX_BUF(u8)

INGENIC_SFC_SPI_RX_BUF(u16)
INGENIC_SFC_SPI_TX_BUF(u16)

INGENIC_SFC_SPI_RX_BUF(u32)
INGENIC_SFC_SPI_TX_BUF(u32)

/* the spi->mode bits understood by this driver: */
#define MODEBITS (SPI_CPOL | SPI_CPHA | SPI_CS_HIGH | SPI_LSB_FIRST)

static void ingenic_sfc_spi_cs(struct ingenic_sfc_spi_info *spi, u8 cs, unsigned int pol)
{
#ifdef CONFIG_INGENIC_SPI_PIO_CE
	u32 pin_value = *(spi->chipselects + cs);
	gpio_direction_output(pin_value, !pol ? 0 : 1);
#endif
}

static void ingenic_sfc_spi_chipsel(struct spi_device *spi, int value)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);
	unsigned int cspol = spi->mode & SPI_CS_HIGH ? 1 : 0;

	switch (value) {
	case BITBANG_CS_INACTIVE:
		if (hw->set_cs && hw->pdata)
			hw->set_cs(hw->pdata, spi->chip_select, cspol ^ 1);
		break;
	case BITBANG_CS_ACTIVE:
		if (spi->mode & SPI_CPHA)
			sfc_set_spi_clock_phase(hw, 1);
		else
			sfc_set_spi_clock_phase(hw, 0);

		if (spi->mode & SPI_CPOL)
			sfc_set_spi_clock_polarity(hw, 1);
		else
			sfc_set_spi_clock_polarity(hw, 0);

		if (!(spi->mode & SPI_LSB_FIRST)) {
			sfc_set_tx_msb(hw);
			sfc_set_rx_msb(hw);
		} else {
			sfc_set_tx_lsb(hw);
			sfc_set_rx_lsb(hw);
		}
		sfc_set_tx_lsb(hw);

		if (hw->set_cs && hw->pdata)
			hw->set_cs(hw->pdata, spi->chip_select, cspol);
		break;
	default:
		break;
	}
}

/*
 * Clock management
 */
static void ingenic_sfc_spi_clk_enable(struct ingenic_sfc_spi *hw)
{
	if (hw->clk_flag == 0)
		return;

	clk_set_rate(hw->clk_cgu, hw->max_clk);
	clk_prepare_enable(hw->clk_cgu);
	clk_prepare_enable(hw->clk_gate);
	hw->clk_flag = 0;
}

static void ingenic_sfc_spi_clk_disable(struct ingenic_sfc_spi *hw)
{
	if (hw->clk_flag)
		return;

	clk_disable_unprepare(hw->clk_cgu);
	clk_disable_unprepare(hw->clk_gate);
	hw->clk_flag = 1;
}

static int ingenic_sfc_spi_clk_set_rate(struct spi_device *spi, unsigned long rate)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);

	if (hw->set_clk_flag == 1)
		return 0;

	printk("rate:%ld\n",rate);
	if (rate >= 100000000)
		clk_set_rate(hw->clk_cgu, 2 * rate);
	else
		clk_set_rate(hw->clk_cgu, 5000000);

	hw->set_clk_flag = 1;

	return 0;
}

/*
 * Helper: get next TX data word and advance pointer
 */
static unsigned long sfc_get_tx_data_andnext(struct ingenic_sfc_spi *hw)
{
	u32 data = 0;

	if (hw->transfer_unit_size == SPI_8BITS) {
		const u8 *tx = (u8 *)hw->tx;
		data = *tx++;
		hw->tx = (u8 *)tx;
	} else if (hw->transfer_unit_size == SPI_16BITS) {
		const u16 *tx = (u16 *)hw->tx;
		data = *tx++;
		hw->tx = (u8 *)tx;
	} else if (hw->transfer_unit_size == SPI_32BITS) {
		const u32 *tx = (u32 *)hw->tx;
		data = *tx++;
		hw->tx = (u8 *)tx;
	}

	return data;
}

/*
 * CPU mode: read data from RX FIFO
 */
static inline u32 cpu_read_rxfifo(struct ingenic_sfc_spi *hw)
{
	u8 unit_size = hw->transfer_unit_size;
	u32 cnt, dat;

	while (!sfc_get_txrxfifo_count(hw))
		;
	while (!sfc_rxfifo_half_full(hw))
		;

	sfc_clear_rreq(hw);
	print_dbg("after wait rxfifo: %d\n", sfc_get_txrxfifo_count(hw));

	cnt = hw->rlen;
	if ((hw->rw_mode & RW_MODE) == W_MODE) {
		hw->rlen = hw->len;
		return hw->rlen;
	}

	spin_lock(&hw->lock);
	while (sfc_get_txrxfifo_count(hw)) {
		hw->rlen += unit_size;
		sfc_set_transferdir(hw, R_MODE);
		dat = hw->get_rx(hw);
		print_dbg("data:%#x\n", dat);
	}
	spin_unlock(&hw->lock);

	return (hw->rlen - cnt);
}

/*
 * CPU mode: write data to TX FIFO
 */
static inline u32 cpu_write_txfifo(struct ingenic_sfc_spi *hw, u32 entries)
{
	u8 unit_size = hw->transfer_unit_size;
	u32 i, cnt, count;

	if ((!entries) || (!(hw->rw_mode & RW_MODE)))
		return 0;

	cnt = entries;
	count = cnt * unit_size;

	spin_lock(&hw->lock);
	if (hw->rw_mode & W_MODE) {
		for (i = 0; i < cnt; i++) {
			hw->count += unit_size;
			hw->get_tx(hw);
		}
	} else {
		cpu_read_rxfifo(hw);
	}
	spin_unlock(&hw->lock);

	print_dbg("hw->count:%d\n", hw->count);
	return count;
}

/*
 * CPU mode: main transfer function
 */
static int ingenic_sfc_spi_cpu_transfer(struct ingenic_sfc_spi *hw, long length)
{
	unsigned char int_flag = 0, last_flag = 0;
	u32 entries = 0, send_entries = 0;
	u32 unit_size, trigger;
	long leave_len_bytes;
	u32 retlen;
	u32 data;

	leave_len_bytes = hw->len - hw->count;

	if (hw->len < hw->count) {
		dev_err(hw->dev, "Fill data len error (len:%d count:%d)\n",
			hw->len, hw->count);
		return -1;
	}

	if (leave_len_bytes == 0)
		return 0;

	if (hw->len % hw->transfer_unit_size) {
		dev_err(hw->dev, "Transfer data length error\n");
		return -EFAULT;
	}

	sfc_set_transfer_len(hw, leave_len_bytes);

	unit_size = hw->transfer_unit_size;
	if (unit_size == SPI_8BITS)
		entries = leave_len_bytes;
	else if (unit_size == SPI_16BITS)
		entries = leave_len_bytes >> 1;
	else if (unit_size == SPI_32BITS)
		entries = leave_len_bytes >> 2;
	else {
		dev_err(hw->dev, "transfer_unit_size error\n");
		return -1;
	}

	if (hw->is_first) {
		if (hw->rw_mode & W_MODE) {
			hw->tx_trigger = SSI_TX_FIFO_THRESHOLD * 8;
			sfc_set_tx_trigger(hw, hw->tx_trigger);
		} else {
			hw->tx_trigger = SSI_TX_FIFO_THRESHOLD * 8;
			sfc_set_tx_trigger(hw, hw->tx_trigger);
		}

		if (entries <= INGENIC_SFC_SSI_MAX_FIFO_ENTRIES) {
			send_entries = entries;
		} else {
			send_entries = INGENIC_SFC_SSI_MAX_FIFO_ENTRIES;
			int_flag = 1;
		}

		hw->is_first = 0;
	} else {
		trigger = INGENIC_SFC_SSI_MAX_FIFO_ENTRIES - hw->tx_trigger;
		if (entries <= trigger) {
			send_entries = entries;
			last_flag = 1;
		} else {
			send_entries = CPU_ONCE_BLOCK_ENTRIES;
			int_flag = 1;
		}
	}

	if (length > 0) {
		length = length / hw->transfer_unit_size;
		if (length < send_entries)
			send_entries = length;
	}

	/* Set transfer direction */
	if (hw->rw_mode & W_MODE)
		sfc_set_transferdir(hw, R_MODE); /* MODE1: always read direction */
	else
		sfc_set_transferdir(hw, R_MODE);

	sfc_clear_treq(hw);

	/* Configure SFC for transfer */
	sfc_set_wp_en(hw);
	sfc_enable_all_intr(hw);
	sfc_set_glb1(hw);

	/* Set command from first TX byte, or configure for read */
	if (hw->tx && (1 == hw->len)) {
		print_dbg("set rd cmd addr:%#lx\n", (unsigned long)(*hw->tx));
		sfc_set_cmd(hw, (unsigned long)(*hw->tx));
	} else if (hw->tx && (hw->len > 1)) {
		sfc_set_transferdir(hw, W_MODE);
		data = sfc_get_tx_data_andnext(hw);
		send_entries -= 1;
		print_dbg("set wr cmd addr:%#x\n", data);
		sfc_set_cmd(hw, data);
	}

	sfc_start_transmit(hw);

	hw->count += hw->transfer_unit_size * send_entries;

	if ((hw->tx != NULL) && (hw->len > 1))
		retlen = cpu_write_txfifo(hw, send_entries);

	sfc_enable_tx_error_intr(hw);
	sfc_enable_rx_error_intr(hw);

	if (int_flag) {
		sfc_enable_fifo_half_full_intr(hw);
		sfc_enable_fifo_half_empty_intr(hw);
	}

	if (last_flag) {
		last_flag = 0;
		sfc_enable_fifo_half_empty_intr(hw);
		sfc_enable_fifo_half_full_intr(hw);
	}

	return 0;
}

/*
 * PIO mode transfer entry
 */
static int ingenic_sfc_spi_pio_txrx(struct spi_device *spi, struct spi_transfer *t)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);
	struct ingenic_sfc_intr_cnt *g_intr = hw->g_intr;
	u32 entries;
	int status;
	unsigned long flags;

	hw->tx = t->tx_buf;
	hw->rx = t->rx_buf;
	hw->len = t->len;
	hw->count = 0;
	hw->rlen = 0;
	hw->dma_flag &= ~SPI_DMA_ACK;

	hw->rw_mode = 0;
	if (hw->tx)
		hw->rw_mode |= W_MODE;
	if (hw->rx)
		hw->rw_mode |= R_MODE;

	sfc_disable_tx_intr(hw);
	sfc_disable_rx_intr(hw);

	sfc_set_cmd_en(hw);

	if (hw->tx)
		sfc_flush_fifo(hw);

	sfc_clear_errors(hw);
	sfc_enable_receive(hw);

	memset(g_intr, 0, sizeof(struct ingenic_sfc_intr_cnt));
	entries = hw->len * 8 / hw->bits_per_word;
	g_intr->max_ssi_intr = (entries + INGENIC_SFC_SSI_MAX_FIFO_ENTRIES - 1) /
				INGENIC_SFC_SSI_MAX_FIFO_ENTRIES * 2 + 2;

	spin_lock_irqsave(&hw->txrx_lock, flags);
	hw->is_first = 1;
	status = ingenic_sfc_spi_cpu_transfer(hw, 0);
	if (status < 0) {
		dev_err(hw->dev, "spi_transfer error(%d)\n", status);
		sfc_disable_tx_intr(hw);
		sfc_disable_rx_intr(hw);
		spin_unlock_irqrestore(&hw->txrx_lock, flags);
		return status;
	}
	spin_unlock_irqrestore(&hw->txrx_lock, flags);

	wait_for_completion_interruptible(&hw->done);

	if (t->cs_change) {
		print_dbg("cs_change: stop transfer\n");
		sfc_finish_transmit(hw);
	}

	sfc_clear_errors(hw);

	if (hw->rlen != t->len) {
		// dev_info(hw->dev, "Length mismatch: rlen=%d t->len=%d\n",hw->rlen, t->len);
		if (hw->rlen > hw->len)
			hw->rlen = hw->len;
	}

	return hw->rlen;
}

/*
 * PIO mode IRQ callback
 */
static irqreturn_t ingenic_sfc_spi_pio_irq_callback(struct ingenic_sfc_spi *hw)
{
	struct ingenic_sfc_intr_cnt *g_intr = hw->g_intr;
	long left_count = hw->len - hw->count;
	u8 flag = 0;
	u32 cnt;

	print_dbg("irq sfc_sr:%#x\n", sfc_readl(hw, SFC_SR));

	if (sfc_ssi_end(hw) && sfc_get_txrxfifo_count(hw)) {
		print_dbg("end irq\n");
		cnt = cpu_read_rxfifo(hw);
		complete(&hw->done);
	}

	if (g_intr->ssi_intr_cnt > g_intr->max_ssi_intr) {
		sfc_disable_tx_intr(hw);
		sfc_disable_rx_intr(hw);
		dev_err(hw->dev, "ssi interrupts too many (%d), max:%d\n",
			g_intr->ssi_intr_cnt, g_intr->max_ssi_intr);
		complete(&hw->done);
		goto irq_done;
	}

	if (sfc_ssi_underrun(hw)) {
		g_intr->ssi_eti++;
		sfc_disable_tx_error_intr(hw);

		if (left_count == 0) {
			cnt = cpu_read_rxfifo(hw);
			sfc_disable_tx_intr(hw);
			sfc_disable_rx_intr(hw);
			complete(&hw->done);
		} else {
			sfc_clear_errors(hw);
			sfc_enable_tx_error_intr(hw);
		}
		flag++;
	}

	if (sfc_ssi_overrun(hw)) {
		g_intr->ssi_eri++;
		cnt = cpu_read_rxfifo(hw);
		flag++;
	}

	if (sfc_rxfifo_half_full(hw)) {
		g_intr->ssi_rxi++;
		if (hw->tx) {
			hw->rlen = hw->len;
			sfc_disable_tx_intr(hw);
			sfc_disable_rx_intr(hw);
			complete(&hw->done);
			goto irq_done;
		}
		cnt = cpu_read_rxfifo(hw);
		complete(&hw->done);
		sfc_disable_rx_intr(hw);
		goto irq_done;
	}

	if (sfc_txfifo_half_empty(hw)) {
		g_intr->ssi_txi++;
		hw->rlen = hw->len;
		sfc_disable_tx_intr(hw);
		sfc_disable_rx_intr(hw);
		complete(&hw->done);
		flag++;
	}

	// if (!flag)
		// dev_info(hw->dev, "irq: no matching status\n");

irq_done:
	sfc_clear_errors(hw);
	return IRQ_HANDLED;
}

/*
 * Setup transfer parameters per spi_transfer
 */
static int ingenic_sfc_spi_setupxfer(struct spi_device *spi, struct spi_transfer *t)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);
	u8 bpw, fifo_width;
	u32 hz;

	bpw = spi->bits_per_word;
	hz  = spi->max_speed_hz;

	if (t) {
		if (t->bits_per_word)
			bpw = t->bits_per_word;
		if (t->speed_hz)
			hz = t->speed_hz;
	}

	if (bpw < 2 || bpw > 32) {
		dev_err(&spi->dev, "invalid bits-per-word (%d)\n", bpw);
		return -EINVAL;
	}

	/* SFC SSI mode: PIO only for now */
	hw->txrx_bufs = &ingenic_sfc_spi_pio_txrx;
	hw->irq_callback = &ingenic_sfc_spi_pio_irq_callback;

	hw->bits_per_word = bpw;
	if (bpw <= 8) {
		hw->transfer_unit_size = SPI_8BITS;
		hw->get_rx = ingenic_sfc_spi_rx_buf_u8;
		hw->get_tx = ingenic_sfc_spi_tx_buf_u8;
		fifo_width = FIFO_W8;
	} else if (bpw <= 16) {
		hw->transfer_unit_size = SPI_16BITS;
		hw->get_rx = ingenic_sfc_spi_rx_buf_u16;
		hw->get_tx = ingenic_sfc_spi_tx_buf_u16;
		fifo_width = FIFO_W16;
	} else {
		hw->transfer_unit_size = SPI_32BITS;
		hw->get_rx = ingenic_sfc_spi_rx_buf_u32;
		hw->get_tx = ingenic_sfc_spi_tx_buf_u32;
		fifo_width = FIFO_W32;
	}

	hw->txfifo_width = fifo_width;
	hw->rxfifo_width = fifo_width;
	sfc_set_frame_length(hw, fifo_width);
	sfc_select_ce_high(hw);

	if (spi->mode & SPI_LSB_FIRST) {
		sfc_set_tx_lsb(hw);
		sfc_set_rx_lsb(hw);
	} else {
		sfc_set_tx_msb(hw);
		sfc_set_rx_msb(hw);
	}

	/* Force MSB mode - matches old kernel jz_sfc_spi behavior.
	 * chipsel() sets tx_lsb at end of CS_ACTIVE, this overrides it back. */
	sfc_set_tx_msb(hw);
	sfc_set_rx_msb(hw);

	ingenic_sfc_spi_clk_set_rate(spi, hz);

	mutex_lock(&hw->bitbang.lock);
	if (!hw->bitbang.busy)
		hw->bitbang.chipselect(spi, BITBANG_CS_INACTIVE);
	mutex_unlock(&hw->bitbang.lock);

	return 0;
}

/*
 * SPI device setup
 */
static int ingenic_sfc_spi_setup(struct spi_device *spi)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);
	unsigned long flags;

	spin_lock_irqsave(&hw->lock, flags);
	if (hw->state & SUSPND) {
		spin_unlock_irqrestore(&hw->lock, flags);
		dev_err(&spi->dev, "setup: SPI-%d not active\n",
			spi->master->bus_num);
		return -ESHUTDOWN;
	}
	spin_unlock_irqrestore(&hw->lock, flags);

	if (spi->chip_select >= spi->master->num_chipselect) {
		dev_err(&spi->dev, "cs%d >= max %d\n",
			spi->chip_select, spi->master->num_chipselect);
		return -EINVAL;
	}

	if (spi->chip_select == 0) {
		/* default CE low */
	} else if (spi->chip_select == 1) {
		sfc_select_ce_high(hw);
	} else {
		return -EINVAL;
	}

	if (!spi->bits_per_word)
		spi->bits_per_word = 8;

	if (spi->mode & ~MODEBITS) {
		dev_info(&spi->dev, "Warning: unsupported mode bits %x\n",
			 spi->mode & ~MODEBITS);
		return -EINVAL;
	}
	hw->spi_mode = spi->mode;

	if (spi->mode & SPI_LSB_FIRST) {
		sfc_set_tx_lsb(hw);
		sfc_set_rx_lsb(hw);
	} else {
		sfc_set_tx_msb(hw);
		sfc_set_rx_msb(hw);
	}

	if (spi->bits_per_word & ~SPI_BITS_SUPPORT) {
		dev_info(&spi->dev, "Warning: unsupported bits_per_word: %d\n",
			 spi->bits_per_word);
		return -EINVAL;
	}

	if (!spi->max_speed_hz)
		return -EINVAL;

	if (hw->max_clk < spi->max_speed_hz) {
		dev_info(&spi->dev, "Warning: clock(%d Hz) set to max(%ld Hz)\n",
			 spi->max_speed_hz, hw->max_clk);
		spi->max_speed_hz = hw->max_clk;
	}

	mutex_lock(&hw->bitbang.lock);
	if (!hw->bitbang.busy)
		hw->bitbang.chipselect(spi, BITBANG_CS_INACTIVE);
	mutex_unlock(&hw->bitbang.lock);

	return 0;
}

/*
 * Transfer entry point
 */
static int ingenic_sfc_spi_txrx(struct spi_device *spi, struct spi_transfer *t)
{
	struct ingenic_sfc_spi *hw = spi_master_get_devdata(spi->master);
	unsigned int ret;
	unsigned long flags;

	spin_lock_irqsave(&hw->lock, flags);
	if (hw->state & SUSPND) {
		hw->state &= ~SPIBUSY;
		spin_unlock_irqrestore(&hw->lock, flags);
		printk("SFC SPI: suspend active, cannot transfer\n");
		return -ESHUTDOWN;
	}
	hw->state |= SPIBUSY;
	spin_unlock_irqrestore(&hw->lock, flags);

	ret = hw->txrx_bufs(spi, t);

	spin_lock_irqsave(&hw->lock, flags);
	hw->state &= ~SPIBUSY;
	spin_unlock_irqrestore(&hw->lock, flags);
	return ret;
}

static irqreturn_t ingenic_sfc_spi_irq(int irq, void *dev)
{
	struct ingenic_sfc_spi *hw = dev;
	return hw->irq_callback(hw);
}

/*
 * SFC hardware init for SSI four-wire mode
 */
static int ingenic_sfc_spi_hw_init(struct ingenic_sfc_spi *hw)
{
	unsigned int tmp, i;

	tmp = sfc_readl(hw, SFC_GLB0);
	tmp &= ~GLB_OP_MODE;
	tmp &= ~(1 << 14 | 1 << 15);
	tmp &= ~GLB_WP_EN;
	sfc_writel(hw, SFC_GLB0, tmp);

	tmp = sfc_readl(hw, SFC_DEV_CONF);
	tmp &= ~(DEV_CONF_CMD_TYPE | DEV_CONF_CPHA | DEV_CONF_CPOL |
		  DEV_CONF_SMP_DELAY_MSK | DEV_CONF_THOLD_MSK |
		  DEV_CONF_TSETUP_MSK | DEV_CONF_TSH_MSK);
	tmp |= (DEV_CONF_CEDL | DEV_CONF_HOLDDL | DEV_CONF_WPDL);
	tmp |= (0 << 31) | (1 << 3) | (1 << 4); /* LSB, CPOL=1, CPHA=1 */
#ifdef CONFIG_SPI_QUAD
	tmp |= DEV_CONF_SMP_DELAY_135 << 16;
	tmp |= 0x2 << 5;
#endif
	sfc_writel(hw, SFC_DEV_CONF, tmp);

	for (i = 0; i < 6; i++) {
		if (i == 0) {
			sfc_writel(hw, SFC_TRAN_CONF(i),
				   sfc_readl(hw, SFC_TRAN_CONF(i)) &
				   (~TRAN_CONF0_PHASE_FORMAT));
		} else {
			sfc_writel(hw, SFC_TRAN_CONF(i), 0);
			sfc_writel(hw, SFC_TRAN_CONF1(i), 0);
		}
	}

	sfc_writel(hw, SFC_INTC, 0);
	sfc_writel(hw, SFC_CGE, 0x3f);

	tmp = sfc_readl(hw, SFC_GLB0);
	tmp &= ~GLB_THRESHOLD_MSK;
	tmp &= ~GLB_BURST_MD_MSK;
	tmp |= (THRESHOLD << GLB_THRESHOLD_OFFSET);
	sfc_writel(hw, SFC_GLB0, tmp);

	tmp = sfc_readl(hw, SFC_GLB1);
	tmp |= 1 << 3;
	sfc_writel(hw, SFC_GLB1, tmp);

	return 0;
}

/*
 * Device tree parsing
 */
#ifdef CONFIG_OF
static struct ingenic_sfc_spi_info *ingenic_sfc_spi_parse_dt(struct ingenic_sfc_spi *hw)
{
	struct ingenic_sfc_spi_info *pdata;
	struct device *dev = hw->dev;
	unsigned int value;
	int i;

	pdata = devm_kzalloc(dev, sizeof(*pdata), GFP_KERNEL);
	if (!pdata)
		return ERR_PTR(-ENOMEM);

	if (of_property_read_u32(dev->of_node, "spi-max-frequency", &value)) {
		dev_warn(dev, "spi-max-frequency not specified\n");
		pdata->max_clk = 0;
	} else {
		pdata->max_clk = value;
	}

	if (of_property_read_u32(dev->of_node, "ingenic,chnl", &value)) {
		dev_warn(dev, "ingenic,chnl not specified\n");
		pdata->chnl = 0;
	} else {
		pdata->chnl = value;
	}

	if (of_property_read_u32(dev->of_node, "num-cs", &value)) {
		dev_warn(dev, "num-cs not specified\n");
		pdata->num_chipselect = 1;
	} else {
		pdata->num_chipselect = value;
	}

	if (of_property_read_u32(dev->of_node, "ingenic,allow_cs_same", &value)) {
		pdata->allow_cs_same = 0;
	} else {
		pdata->allow_cs_same = value;
	}

	if (of_property_read_u32(dev->of_node, "ingenic,bus_num", &value)) {
		dev_warn(dev, "ingenic,bus_num not specified\n");
		pdata->bus_num = 0;
	} else {
		pdata->bus_num = value;
	}

	for (i = 0; i < pdata->num_chipselect; i++) {
		int cs_gpio = of_get_named_gpio(dev->of_node, "cs-gpios", i);
		if (cs_gpio == -EPROBE_DEFER)
			break;
		pdata->chipselects[i] = cs_gpio;
		if (gpio_is_valid(cs_gpio)) {
			if (devm_gpio_request(dev, cs_gpio, "INGENIC_SFC_SPI_CS")) {
				if (!pdata->allow_cs_same)
					dev_err(dev, "could not request gpio %d\n", cs_gpio);
			} else if (gpio_direction_output(cs_gpio, 1)) {
				dev_err(dev, "could not set gpio %d as output\n", cs_gpio);
			}
		}
	}

	return pdata;
}
#endif

/*
 * Clock init
 */
static int ingenic_sfc_spi_clk_init(struct platform_device *pdev,
				     struct ingenic_sfc_spi *hw)
{
	hw->clk_gate = devm_clk_get(&pdev->dev, "gate_sfc1");
	hw->clk_cgu = devm_clk_get(&pdev->dev, "div_sfc1");

	if (IS_ERR(hw->clk_cgu) || IS_ERR(hw->clk_gate)) {
		dev_err(&pdev->dev, "Cannot get sfc1 clock\n");
		return PTR_ERR(hw->clk_cgu);
	}
	return 0;
}

/*
 * Probe
 */
static int ingenic_sfc_spi_probe(struct platform_device *pdev)
{
	struct ingenic_sfc_spi *hw;
	struct spi_master *master;
	struct device_node *np = pdev->dev.of_node;
	struct ingenic_sfc_spi_info *pdata;
	struct resource *res;
	int err = 0;

	master = spi_alloc_master(&pdev->dev, sizeof(struct ingenic_sfc_spi));
	if (!master) {
		dev_err(&pdev->dev, "Unable to allocate SPI Master\n");
		return -ENOMEM;
	}

	master->mode_bits = MODEBITS;

	hw = spi_master_get_devdata(master);
	hw->g_intr = devm_kzalloc(&pdev->dev,
				   sizeof(struct ingenic_sfc_intr_cnt), GFP_KERNEL);
	if (!hw->g_intr) {
		dev_err(&pdev->dev, "No memory for intr_cnt\n");
		return -ENOMEM;
	}

	hw->master = spi_master_get(master);
	hw->dev = &pdev->dev;

#ifdef CONFIG_OF
	if (np) {
		pdata = ingenic_sfc_spi_parse_dt(hw);
		if (IS_ERR(pdata))
			return PTR_ERR(pdata);
	} else
#endif
	{
		pdata = dev_get_platdata(&pdev->dev);
	}

	if (!pdata) {
		dev_err(&pdev->dev, "platform_data missing\n");
		return -ENODEV;
	}

	hw->pdata = pdata;
	hw->chnl = pdata->chnl;
	master->bus_num = (s16)pdata->bus_num;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_err(&pdev->dev, "Unable to get SPI MEM resource\n");
		return -ENXIO;
	}
	hw->phys = res->start;
	hw->iomem = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(hw->iomem)) {
		dev_err(&pdev->dev, "Cannot map IO\n");
		return PTR_ERR(hw->iomem);
	}

	hw->irq = platform_get_irq(pdev, 0);
	if (hw->irq <= 0) {
		dev_err(&pdev->dev, "No IRQ specified\n");
		return -ENOENT;
	}

	err = ingenic_sfc_spi_clk_init(pdev, hw);
	if (err)
		return err;

	hw->max_clk = pdata->max_clk;
	hw->spi_clk = pdata->src_clk;

	hw->clk_flag = 1;
	ingenic_sfc_spi_clk_enable(hw);

	platform_set_drvdata(pdev, hw);
	init_completion(&hw->done);
	init_completion(&hw->done_rx);
	init_completion(&hw->done_tx_dma);
	init_completion(&hw->done_rx_dma);
	spin_lock_init(&hw->lock);
	spin_lock_init(&hw->txrx_lock);

	master->bus_num = pdata->bus_num;
	master->num_chipselect = pdata->num_chipselect;
	master->dev.of_node = pdev->dev.of_node;

	hw->bitbang.master         = hw->master;
	hw->bitbang.setup_transfer = ingenic_sfc_spi_setupxfer;
	hw->bitbang.chipselect     = ingenic_sfc_spi_chipsel;
	hw->bitbang.txrx_bufs      = ingenic_sfc_spi_txrx;
	hw->bitbang.master->setup  = ingenic_sfc_spi_setup;
	hw->fifodepth = INGENIC_SFC_SSI_MAX_FIFO_ENTRIES;
	hw->set_cs = &ingenic_sfc_spi_cs;

	/* Initialize SFC hardware for SSI four-wire mode */
	ingenic_sfc_spi_hw_init(hw);

	err = devm_request_irq(&pdev->dev, hw->irq, ingenic_sfc_spi_irq,
			       0, pdev->name, hw);
	if (err) {
		dev_err(&pdev->dev, "Cannot claim IRQ\n");
		return err;
	}

	err = spi_bitbang_start(&hw->bitbang);
	if (err) {
		dev_err(&pdev->dev, "Failed to register SPI master (%d)\n", err);
		return err;
	}

	dev_info(&pdev->dev,
		 "INGENIC SFC1-SSI SPI controller channel %d registered\n",
		 hw->chnl);
	return 0;
}

static int ingenic_sfc_spi_remove(struct platform_device *pdev)
{
	struct ingenic_sfc_spi *hw = platform_get_drvdata(pdev);

	spi_bitbang_stop(&hw->bitbang);
	spi_master_put(hw->master);
	ingenic_sfc_spi_clk_disable(hw);

	dev_info(&pdev->dev, "INGENIC SFC1-SSI SPI controller removed\n");
	return 0;
}

#ifdef CONFIG_PM
static int ingenic_sfc_spi_suspend(struct platform_device *pdev, pm_message_t msg)
{
	struct ingenic_sfc_spi *hw = platform_get_drvdata(pdev);
	unsigned long flags;

	spin_lock_irqsave(&hw->lock, flags);
	hw->state |= SUSPND;
	spin_unlock_irqrestore(&hw->lock, flags);

	while (hw->state & SPIBUSY)
		printk("SFC SPI: busy, waiting...\n");

	ingenic_sfc_spi_clk_disable(hw);
	return 0;
}

static int ingenic_sfc_spi_resume(struct platform_device *pdev)
{
	struct ingenic_sfc_spi *hw = platform_get_drvdata(pdev);
	unsigned long flags;

	ingenic_sfc_spi_clk_enable(hw);

	spin_lock_irqsave(&hw->lock, flags);
	hw->state &= ~SUSPND;
	spin_unlock_irqrestore(&hw->lock, flags);

	return 0;
}
#else
#define ingenic_sfc_spi_suspend NULL
#define ingenic_sfc_spi_resume  NULL
#endif

static const struct of_device_id ingenic_sfc_spi_match[] = {
	{ .compatible = "ingenic,sfc-spi", },
	{}
};
MODULE_DEVICE_TABLE(of, ingenic_sfc_spi_match);

static struct platform_driver ingenic_sfc_spidrv = {
	.probe		= ingenic_sfc_spi_probe,
	.remove		= ingenic_sfc_spi_remove,
	.suspend	= ingenic_sfc_spi_suspend,
	.resume		= ingenic_sfc_spi_resume,
	.driver		= {
		.name	= "ingenic-sfc-spi",
		.of_match_table	= ingenic_sfc_spi_match,
		.owner	= THIS_MODULE,
	},
};

module_platform_driver(ingenic_sfc_spidrv);

MODULE_ALIAS("ingenic_sfc_spi");
MODULE_DESCRIPTION("INGENIC SFC1 SSI four-wire SPI controller driver");
MODULE_LICENSE("GPL");
