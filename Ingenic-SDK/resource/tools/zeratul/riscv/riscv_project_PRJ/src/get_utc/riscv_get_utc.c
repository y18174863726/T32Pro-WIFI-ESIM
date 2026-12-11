#include "config.h"

#if GET_TIME_FROM_WIFI

#include "riscv_get_utc.h"
#include "riscv.h"
#include "riscv_common.h"
#include "riscv_gpio.h"
#include "log.h"

#define RISCV_GET_UTC_STATUS_UNAVAILABLE 2
#define SECONDS_PER_DAY 86400U
#define SECONDS_PER_HOUR 3600U

#define RISCV_GET_UTC_UART_RBR   0x00U
#define RISCV_GET_UTC_UART_THR   0x00U
#define RISCV_GET_UTC_UART_DLH   0x04U
#define RISCV_GET_UTC_UART_FCR   0x08U
#define RISCV_GET_UTC_UART_LCR   0x0cU
#define RISCV_GET_UTC_UART_LSR   0x14U
#define RISCV_GET_UTC_UART_ISR   0x20U
#define RISCV_GET_UTC_UART_UMR   0x24U
#define RISCV_GET_UTC_UART_UACR  0x28U
#define RISCV_GET_UTC_UART_LSR_DR   (1U << 0)
#define RISCV_GET_UTC_UART_LSR_TXOK ((1U << 5) | (1U << 6))

/* 时钟门控不在小核侧使能，此处仅选择基址 */
#if RISCV_GET_UTC_UART_INDEX == 0
#define RISCV_GET_UTC_UART_BASE 0x10030000U
#elif RISCV_GET_UTC_UART_INDEX == 1
#define RISCV_GET_UTC_UART_BASE 0x10031000U
#else
#define RISCV_GET_UTC_UART_BASE 0x10032000U
#endif

static uint8_t riscv_get_utc_uart_read(uint32_t offset)
{
	return *(volatile uint8_t *)(RISCV_GET_UTC_UART_BASE + offset);
}

static void riscv_get_utc_uart_write(uint32_t offset, uint8_t value)
{
	*(volatile uint8_t *)(RISCV_GET_UTC_UART_BASE + offset) = value;
}

static void riscv_get_utc_uart_write32(uint32_t offset, uint32_t value)
{
	*(volatile uint32_t *)(RISCV_GET_UTC_UART_BASE + offset) = value;
}

/* 幂等：大核 setup_gpio_pins() 会将 PC08/PC09 复用为 I2C2，故每次收发前重新初始化 */
void riscv_get_utc_init(void)
{
	riscv_gpio_set_func(RISCV_GET_UTC_UART_TX_GPIO, RISCV_GET_UTC_UART_GPIO_FUNC);
	riscv_gpio_set_func(RISCV_GET_UTC_UART_RX_GPIO, RISCV_GET_UTC_UART_GPIO_FUNC);

	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_DLH, 0x00);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_FCR, 0xef);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_ISR, 0xfc);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_LCR, 0x03);
	riscv_get_utc_uart_write32(RISCV_GET_UTC_UART_UMR, 0x0d);
	riscv_get_utc_uart_write32(RISCV_GET_UTC_UART_UACR, 0x0000);
#if RISCV_GET_UTC_UART_BAUD != 921600
#error "RISCV_GET_UTC_UART_BAUD 目前只有 921600 (DLL=0x02) 这一组分频值"
#endif
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_LCR, 0x83);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_RBR, 0x02);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_DLH, 0x00);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_LCR, 0x03);
	riscv_get_utc_uart_write(RISCV_GET_UTC_UART_FCR, 0x17);
}

static int riscv_get_utc_uart_putc(uint8_t value, uint32_t timeout_us)
{
	while (timeout_us--) {
		if ((riscv_get_utc_uart_read(RISCV_GET_UTC_UART_LSR) & RISCV_GET_UTC_UART_LSR_TXOK) ==
		    RISCV_GET_UTC_UART_LSR_TXOK) {
			riscv_get_utc_uart_write(RISCV_GET_UTC_UART_THR, value);
			return 0;
		}
		riscv_udelay(1);
	}

	return -1;
}

static int riscv_get_utc_uart_getc(uint8_t *value, uint32_t timeout_ms)
{
	if (!value)
		return -1;

	while (timeout_ms--) {
		if (riscv_get_utc_uart_read(RISCV_GET_UTC_UART_LSR) & RISCV_GET_UTC_UART_LSR_DR) {
			*value = riscv_get_utc_uart_read(RISCV_GET_UTC_UART_RBR);
			return 0;
		}
		riscv_mdelay(1);
	}

	return -1;
}

static uint16_t riscv_get_utc_crc16(const uint8_t *data, unsigned int len)
{
	uint16_t crc = 0xffff;
	unsigned int i;

	for (i = 0; i < len; i++) {
		unsigned int bit;

		crc ^= (uint16_t)data[i] << 8;
		for (bit = 0; bit < 8; bit++)
			crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) :
					       (uint16_t)(crc << 1);
	}

	return crc;
}

static int riscv_get_utc_invalid(struct riscv_get_utc_info *time, int err)
{
	if (time) {
		time->utc_seconds = 0;
		time->utc_usec = 0;
		time->status = RISCV_GET_UTC_STATUS_UNAVAILABLE;
	}

	return err;
}

int riscv_get_utc_get(struct riscv_get_utc_info *time)
{
	static uint8_t sequence;
	uint8_t request[10] = {0xa5, 0x5a, 0x01, 0x01, 0, 0x01, 0, 0x01, 0, 0};
	uint8_t header[5], payload[9], crc_bytes[2], byte, response[14];
	uint16_t crc;
	unsigned int i;

	if (!time)
		return -1;

	request[4] = sequence++;
	crc = riscv_get_utc_crc16(&request[2], 6);
	request[8] = (uint8_t)crc;
	request[9] = (uint8_t)(crc >> 8);

	for (i = 0; i < sizeof(request); i++)
		if (riscv_get_utc_uart_putc(request[i], 20000))
			return riscv_get_utc_invalid(time, -2);

	for (i = 0; i < 2; i++)
		if (riscv_get_utc_uart_getc(&byte, 50) || byte != (i ? 0x5a : 0xa5))
			return riscv_get_utc_invalid(time, -3);

	for (i = 0; i < sizeof(header); i++)
		if (riscv_get_utc_uart_getc(&header[i], 50))
			return riscv_get_utc_invalid(time, -4);

	if (header[0] != 0x01 || header[1] != 0x81 || header[2] != request[4] ||
	    header[3] != 9 || header[4] != 0)
		return riscv_get_utc_invalid(time, -5);

	for (i = 0; i < sizeof(payload); i++)
		if (riscv_get_utc_uart_getc(&payload[i], 50))
			return riscv_get_utc_invalid(time, -6);

	for (i = 0; i < sizeof(crc_bytes); i++)
		if (riscv_get_utc_uart_getc(&crc_bytes[i], 50))
			return riscv_get_utc_invalid(time, -7);

	for (i = 0; i < sizeof(header); i++)
		response[i] = header[i];
	for (i = 0; i < sizeof(payload); i++)
		response[sizeof(header) + i] = payload[i];

	crc = riscv_get_utc_crc16(response, sizeof(header) + sizeof(payload));
	if (crc_bytes[0] != (uint8_t)crc || crc_bytes[1] != (uint8_t)(crc >> 8))
		return riscv_get_utc_invalid(time, -8);

	time->status = payload[0];
	time->utc_seconds = (uint32_t)payload[1] | ((uint32_t)payload[2] << 8) |
			    ((uint32_t)payload[3] << 16) | ((uint32_t)payload[4] << 24);
	time->utc_usec = (uint32_t)payload[5] | ((uint32_t)payload[6] << 8) |
			 ((uint32_t)payload[7] << 16) | ((uint32_t)payload[8] << 24);

	return time->status ? -9 : 0;
}

uint8_t riscv_get_utc_local_hour(uint32_t utc_seconds)
{
	int64_t local_seconds = (int64_t)utc_seconds +
				(int64_t)RISCV_GET_UTC_TZ_HOUR * (int64_t)SECONDS_PER_HOUR;
	int64_t hour = (local_seconds % (int64_t)SECONDS_PER_DAY) /
		       (int64_t)SECONDS_PER_HOUR;

	if (hour < 0)
		hour += 24;

	return (uint8_t)hour;
}

#if GET_TIME_FROM_WIFI
static int riscv_get_utc_published;

void get_time_from_wifi(void)
{
	struct riscv_get_utc_info epoch = {0};
	int ret;
	int i;
	static int last_ret = 0x7fffffff;
	static uint8_t last_status;

	if (riscv_get_utc_published)
		return;

	/* 大核可能重配 PC08/PC09，收发前重新初始化 UART。 */
	riscv_get_utc_init();
	ret = riscv_get_utc_get(&epoch);
	if (ret == 0 && epoch.utc_seconds) {
		for (i = 0; i < g_sensorNum; i++)
			g_riscvFastControlPara->epoch_utc[i] = epoch.utc_seconds;
		riscv_cache_refresh();
		riscv_get_utc_published = 1;
		printf_info("epoch time utc=%lu local hour=%u\n", (unsigned long)epoch.utc_seconds,
			    riscv_get_utc_local_hour(epoch.utc_seconds));
		return;
	}

	/* 仅在返回码或状态变化时打印。 */
	if (ret != last_ret || epoch.status != last_status) {
		last_ret = ret;
		last_status = epoch.status;
		printf("epoch time unavailable ret=%d status=%u\n", ret, epoch.status);
	}
}
#endif

#endif /* GET_TIME_FROM_WIFI */
