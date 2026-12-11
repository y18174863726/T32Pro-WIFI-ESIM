#ifndef __RISCV_SDIO_H
#define __RISCV_SDIO_H

#include <stdint.h>

#define RISCV_SDIO_OK              0
#define RISCV_SDIO_ERR_PARAM      -1
#define RISCV_SDIO_ERR_TIMEOUT    -2
#define RISCV_SDIO_ERR_CRC        -3
#define RISCV_SDIO_ERR_R5         -4

int riscv_sdio_init(unsigned int clock_hz);
void riscv_sdio_deinit(void);
int riscv_sdio_cmd52_read(uint8_t function, uint32_t address, uint8_t *value);
int riscv_sdio_cmd52_write(uint8_t function, uint32_t address,
			   uint8_t value, uint8_t *readback);

#endif
