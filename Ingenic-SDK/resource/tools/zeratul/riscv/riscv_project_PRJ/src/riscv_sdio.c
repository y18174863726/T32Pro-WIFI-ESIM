#include <stdint.h>
#include <stdio.h>

#include "riscv.h"
#include "riscv_clk.h"
#include "riscv_common.h"
#include "riscv_gpio.h"
#include "riscv_sdio.h"

#define MSC1_BASE                 0x13070000U
#define SDHCI_ARGUMENT            0x08U
#define SDHCI_TRANSFER_MODE       0x0cU
#define SDHCI_COMMAND             0x0eU
#define SDHCI_RESPONSE            0x10U
#define SDHCI_PRESENT_STATE       0x24U
#define SDHCI_POWER_CONTROL       0x29U
#define SDHCI_CLOCK_CONTROL       0x2cU
#define SDHCI_TIMEOUT_CONTROL     0x2eU
#define SDHCI_SOFTWARE_RESET      0x2fU
#define SDHCI_INT_STATUS          0x30U
#define SDHCI_INT_ENABLE          0x34U
#define SDHCI_SIGNAL_ENABLE       0x38U

#define SDHCI_CMD_INHIBIT         (1U << 0)
#define SDHCI_CLOCK_INT_EN        (1U << 0)
#define SDHCI_CLOCK_INT_STABLE    (1U << 1)
#define SDHCI_CLOCK_CARD_EN       (1U << 2)
#define SDHCI_CLOCK_PLL_EN        (1U << 3)
#define SDHCI_RESET_ALL           (1U << 0)
#define SDHCI_INT_RESPONSE        (1U << 0)
#define SDHCI_INT_ERROR           (1U << 15)
#define SDHCI_INT_TIMEOUT         (1U << 16)
#define SDHCI_INT_CRC             (1U << 17)
#define SDHCI_INT_INDEX           (1U << 19)

#define SDHCI_CMD_RESP_SHORT      0x02U
#define SDHCI_CMD_CRC             0x08U
#define SDHCI_CMD_INDEX           0x10U
#define SDIO_CMD52                52U
#define SDIO_CMD52_WRITE          (1U << 31)
#define SDIO_CMD52_RAW            (1U << 27)
#define SDIO_R5_ERROR_MASK        ((1U << 15) | (1U << 14) | \
					   (1U << 11) | (1U << 9) | (1U << 8))

#define SDIO_IDENT_CLOCK          400000U
#define SDIO_POLL_LIMIT           100000U

static int sdio_ready;

static uint8_t sdhci_readb(uint32_t offset)
{
	return *(volatile uint8_t *)(MSC1_BASE + offset);
}

static uint16_t sdhci_readw(uint32_t offset)
{
	return *(volatile uint16_t *)(MSC1_BASE + offset);
}

static uint32_t sdhci_readl(uint32_t offset)
{
	return *(volatile uint32_t *)(MSC1_BASE + offset);
}

static void sdhci_writeb(uint8_t value, uint32_t offset)
{
	*(volatile uint8_t *)(MSC1_BASE + offset) = value;
}

static void sdhci_writew(uint16_t value, uint32_t offset)
{
	*(volatile uint16_t *)(MSC1_BASE + offset) = value;
}

static void sdhci_writel(uint32_t value, uint32_t offset)
{
	*(volatile uint32_t *)(MSC1_BASE + offset) = value;
}

int riscv_sdio_init(unsigned int clock_hz)
{
	uint32_t polls;
	uint16_t clock_control;

	if (!clock_hz)
		clock_hz = SDIO_IDENT_CLOCK;

	unsigned int clkgr = cpm_inl(CPM_CLKGR0);
	clkgr &= ~CPM_CLKGR_MSC1; /* 清除 MSC1 门控位，开启时钟。 */
	cpm_outl(clkgr, CPM_CLKGR0);

	/* CMD52 transfers command and response only on PB08 CLK and PB09 CMD. */
	gpio_set_func(GPIO_PORT_B, GPIO_FUNC_1, 0x3U << 8);
	cpm_outl(cpm_inl(CPM_CLKGR0) & ~CPM_CLKGR_MSC1, CPM_CLKGR0);
	clk_set_rate(MSC1, clock_hz);

	sdhci_writeb(SDHCI_RESET_ALL, SDHCI_SOFTWARE_RESET);
	for (polls = 0; polls < SDIO_POLL_LIMIT; polls++) {
		if (!(sdhci_readb(SDHCI_SOFTWARE_RESET) & SDHCI_RESET_ALL))
			break;
	}
	if (polls == SDIO_POLL_LIMIT)
		return RISCV_SDIO_ERR_TIMEOUT;

	sdhci_writeb(0x0eU, SDHCI_TIMEOUT_CONTROL);
	sdhci_writeb(0x0fU, SDHCI_POWER_CONTROL);
	sdhci_writel(0xffffffffU, SDHCI_INT_STATUS);
	sdhci_writel(0xffffffffU, SDHCI_INT_ENABLE);
	sdhci_writel(0U, SDHCI_SIGNAL_ENABLE);
	clock_control = SDHCI_CLOCK_PLL_EN | SDHCI_CLOCK_INT_EN;
	sdhci_writew(clock_control, SDHCI_CLOCK_CONTROL);
	for (polls = 0; polls < SDIO_POLL_LIMIT; polls++) {
		if (sdhci_readw(SDHCI_CLOCK_CONTROL) & SDHCI_CLOCK_INT_STABLE)
			break;
	}
	if (polls == SDIO_POLL_LIMIT)
		return RISCV_SDIO_ERR_TIMEOUT;

	clock_control |= SDHCI_CLOCK_CARD_EN;
	sdhci_writew(clock_control, SDHCI_CLOCK_CONTROL);
	riscv_udelay(1000U);
	sdio_ready = 1;
	return RISCV_SDIO_OK;
}

void riscv_sdio_deinit(void)
{
	sdhci_writew(0U, SDHCI_CLOCK_CONTROL);
	cpm_outl(cpm_inl(CPM_CLKGR0) | CPM_CLKGR_MSC1, CPM_CLKGR0);
	sdio_ready = 0;
}

static int riscv_sdio_cmd52(int write, int raw, uint8_t function,
			    uint32_t address, uint8_t value, uint8_t *response_data)
{
	uint32_t argument;
	uint32_t int_status;
	uint32_t response;
	uint32_t polls;
	uint16_t command;

	if (!sdio_ready || function > 7U || address > 0x1ffffU || !response_data)
		return RISCV_SDIO_ERR_PARAM;

	for (polls = 0; polls < SDIO_POLL_LIMIT; polls++) {
		if (!(sdhci_readl(SDHCI_PRESENT_STATE) & SDHCI_CMD_INHIBIT))
			break;
	}
	if (polls == SDIO_POLL_LIMIT)
		return RISCV_SDIO_ERR_TIMEOUT;

	argument = ((uint32_t)function << 28) | (address << 9) | value;
	if (write)
		argument |= SDIO_CMD52_WRITE;
	if (raw)
		argument |= SDIO_CMD52_RAW;

	sdhci_writel(0xffffffffU, SDHCI_INT_STATUS);
	sdhci_writew(0U, SDHCI_TRANSFER_MODE);
	sdhci_writel(argument, SDHCI_ARGUMENT);
	command = (SDIO_CMD52 << 8) | SDHCI_CMD_RESP_SHORT |
		  SDHCI_CMD_CRC | SDHCI_CMD_INDEX;
	sdhci_writew(command, SDHCI_COMMAND);

	for (polls = 0; polls < SDIO_POLL_LIMIT; polls++) {
		int_status = sdhci_readl(SDHCI_INT_STATUS);
		if (int_status & (SDHCI_INT_RESPONSE | SDHCI_INT_ERROR))
			break;
	}
	if (polls == SDIO_POLL_LIMIT)
		return RISCV_SDIO_ERR_TIMEOUT;

	sdhci_writel(int_status, SDHCI_INT_STATUS);
	if (int_status & SDHCI_INT_TIMEOUT)
		return RISCV_SDIO_ERR_TIMEOUT;
	if (int_status & (SDHCI_INT_CRC | SDHCI_INT_INDEX))
		return RISCV_SDIO_ERR_CRC;
	if (int_status & SDHCI_INT_ERROR)
		return RISCV_SDIO_ERR_R5;

	response = sdhci_readl(SDHCI_RESPONSE);
	if (response & SDIO_R5_ERROR_MASK)
		return RISCV_SDIO_ERR_R5;

	*response_data = response & 0xffU;
	return RISCV_SDIO_OK;
}

int riscv_sdio_cmd52_read(uint8_t function, uint32_t address, uint8_t *value)
{
	return riscv_sdio_cmd52(0, 0, function, address, 0U, value);
}

int riscv_sdio_cmd52_write(uint8_t function, uint32_t address,
			   uint8_t value, uint8_t *readback)
{
	return riscv_sdio_cmd52(1, readback != 0, function, address,
				 value, readback ? readback : &value);
}
