#ifndef INGENIC_LZMA_H
#define INGENIC_LZMA_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <sys/ioctl.h>
#include <sys/types.h>
#endif

/* SOURCE: 3.10 ingenic_lzma.h:13; verified on 3.10/4.4/5.10. */
#define JZ_LZMA_START_ADDRESS 0x131f0000
/* SOURCE: 3.10 ingenic_lzma.h:48; verified on 3.10/4.4/5.10. */
#define JZ_CPM_START_ADDRESS 0x10000000

/* SOURCE: 3.10 ingenic_lzma.h:14-33; verified on 3.10/4.4/5.10. */
#define LZMA_CTRL 0x0000
#define LZMA_BS_BASE 0x0004
#define LZMA_BS_SIZE 0x0008
#define LZMA_DST_BASE 0x000c
#define LZMA_TIMEOUT 0x0010
#define LZMA_FINAL_SIZE 0x0014
#define LZMA_RADDR_CFG_NUM 0x0024
#define LZMA_RDATA_CFG_NUM 0x0030

/* SOURCE: 3.10 ingenic_lzma.h:49-53; verified on 3.10/4.4/5.10. */
#define CPM_CPCCR 0x00
#define CPM_CLKGR1 0x28
#define CPM_TNPUCDR 0x98
#define CPM_SRBC 0xc4

/* SOURCE: 3.10 ingenic_lzma.h:58-60; verified on 3.10/4.4/5.10. */
#define LZMA_RMEM_BASE 0x04000000
#define LZMA_RMEM_INPUT_OFFSET 0x00000000
#define LZMA_RMEM_OUTPUT_OFFSET 0x01000000
/* SOURCE: 3.10 ingenic_lzma.h:55-56; PAGE_SIZE dependent. */
#define LZMA_IN_BUF_SIZE ((1UL << 12) * PAGE_SIZE)
#define LZMA_OUT_BUF_SIZE ((1UL << 12) * PAGE_SIZE)

struct lzma_file_info {
	char *input_name;
	char *output_name;
	off_t size;
	char channel;
};

#define JZLZMA_IOC_MAGIC 'L'
#define IOCTL_LAMA_WORK _IOW(JZLZMA_IOC_MAGIC, 01, struct lzma_file_info)

#endif
