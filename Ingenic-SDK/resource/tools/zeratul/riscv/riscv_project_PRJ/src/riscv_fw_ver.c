#include <riscv.h>
#include "config.h"

#define RISCV_FW_TAIL_MAGIC	0x31565746u /* "FWV1" */
#define RISCV_FW_TAIL_END	0x31564e45u /* "ENV1" */
#define RISCV_FW_TAIL_VERSION	1

struct riscv_fw_tail {
	uint32_t magic;
	uint32_t version;
	uint32_t len;
	uint32_t end;
	char text[48];
};

#ifdef RISCV_BUILD_INFO
#define RISCV_FW_VER_TEXT RISCV_BUILD_INFO
#else
#define RISCV_FW_VER_TEXT ""
#endif

__attribute__((section(".fwver"), used))
const struct riscv_fw_tail g_fwTail = {
	.magic   = RISCV_FW_TAIL_MAGIC,
	.version = RISCV_FW_TAIL_VERSION,
	.len     = sizeof(RISCV_FW_VER_TEXT) - 1,
	.end     = RISCV_FW_TAIL_END,
	.text    = RISCV_FW_VER_TEXT,
};

typedef char _fw_tail_is_64[sizeof(struct riscv_fw_tail) == 64 ? 1 : -1];
