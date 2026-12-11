#include "fast_sample_common.h"
#include "fast_sample_common_riscv.h"

extern int riscv_mem_free(void);

int riscv_printf(void)
{
	extern unsigned long rmem_base; /* rmem memory base address */
	extern unsigned long rmem_size; /* rmem memory size */
	const int max_log_size = 32 * 1024;
	const int log_hdr = 16;
	const int log_data = max_log_size - log_hdr;
	unsigned char *log_head;
	char buf[256];
	unsigned int widx, log_end;
	int log_offset = 0;
	int buf_pos = 0;
	int ff_run = 0;
	unsigned char c;

	log_head = (unsigned char *)(rmem_base + rmem_size - 32 * 1024);
	log_head = (unsigned char *)(0xa0000000 | (unsigned long)log_head);

	printk(KERN_INFO "\n[RV] RISC-V core Log start:\n");

	if (*(volatile unsigned int *)log_head == 0x474F4C52) {
		widx = *(volatile unsigned int *)(log_head + 4);
		if (widx > log_data) {
			log_offset = widx % log_data;
			log_end = log_offset + log_data;
		} else {
			log_offset = 0;
			log_end = widx;
		}

		for (; log_offset < log_end; log_offset++) {
			c = log_head[log_hdr + (log_offset % log_data)];

			buf[buf_pos++] = c;

			if (buf_pos >= sizeof(buf)-1 || c == '\n') {
				buf[buf_pos] = '\0';
				printk(KERN_INFO "[RV] %s", buf);
				buf_pos = 0;
			}
		}
	} else {
		while (log_offset < max_log_size) {
			c = log_head[log_offset++];
			if (c == 0x00)
				break;

			if (c == 0xFF) {
				ff_run++;
				if (ff_run >= 8) {
					break;
				}
			} else {
				ff_run = 0;
			}

			buf[buf_pos++] = c;

			if (buf_pos >= sizeof(buf)-1 || c == '\n') {
				buf[buf_pos] = '\0';
				printk(KERN_INFO "[RV] %s", buf);
				buf_pos = 0;
			}
		}
	}

	if (buf_pos > 0) {
		buf[buf_pos] = '\0';
		printk(KERN_INFO "[RV] %s\n", buf);
	}

	return 0;
}

static uint32_t tx_isp_riscv_hf_read_u32(const void *base, unsigned int offset)
{
	return *(const uint32_t *)((uintptr_t)base + offset);
}

static void *tx_isp_riscv_hf_get_slot(uint32_t vinum)
{
	if (vinum >= TX_ISP_RISCV_PARA_SLOTS || fast_param.riscv.g_tisp_para == NULL) {
		return NULL;
	}

	return (void *)((uintptr_t)fast_param.riscv.g_tisp_para + vinum * TX_ISP_RISCV_PARA_STRIDE);
}

static void *tx_isp_riscv_hf_get_para_vaddr(unsigned int msg)
{
	unsigned int paddr = msg & TX_ISP_RISCV_TO_HOST_ADDR_MASK;

	if (paddr < TX_ISP_RISCV_PARA_STRIDE) {
		return NULL;
	}
	return (void *)KSEG1ADDR(paddr);

}

static int tx_isp_riscv_hf_is_run(void)
{
	if (fast_param.riscv.g_tisp_para == NULL) {
		return -ENODEV;
	}

	return (tx_isp_riscv_hf_read_u32(fast_param.riscv.g_tisp_para, TX_ISP_RISCV_HEAD_OFFSET) == TX_ISP_RISCV_PARA_HEAD_MAGIC) ? 0 : -ENODEV;
}

static int tx_isp_riscv_hf_set_para_vaddr(void *riscv_para_vaddr)
{
	if (riscv_para_vaddr == NULL) {
		return -ENODEV;
	}

	fast_param.riscv.g_tisp_para = riscv_para_vaddr;
	return tx_isp_riscv_hf_is_run();
}

static void tx_isp_riscv_hf_clear_para_vaddr(void)
{
	fast_param.riscv.g_tisp_para = NULL;
}

static int tx_isp_riscv_hf_init_para_vaddr(void)
{
	void *riscv_para_vaddr = tx_isp_riscv_hf_get_para_vaddr(*TX_ISP_RISCV_CCU_TO_HOST);

	return tx_isp_riscv_hf_set_para_vaddr(riscv_para_vaddr);
}

static int tx_isp_riscv_hf_wait_done(void)
{
	int timeout = 2000;

	while (timeout--) {
		unsigned int msg = *TX_ISP_RISCV_CCU_TO_HOST;
		void *riscv_para_vaddr;
		int ret;

		if (msg & TX_ISP_RISCV_TO_HOST_DONE_FLAG) {
			riscv_para_vaddr = tx_isp_riscv_hf_get_para_vaddr(msg);
			ret = tx_isp_riscv_hf_set_para_vaddr(riscv_para_vaddr);
			if (ret < 0) {
				return ret;
			}
			*TX_ISP_RISCV_CCU_TO_HOST = 0;
			return 0;
		}
		mdelay(1);
	}

	return -ETIMEDOUT;
}

static int tx_isp_riscv_hf_copy_tiziano_para(void)
{
	int ret;
	int i;

	for (i = 0; i < fast_param.sensor_number; i++) {
		void *riscv_info = tx_isp_riscv_hf_get_slot(i);

		if (riscv_info == NULL) {
			printk("invalid riscv slot, vinum=%d\n", i);
			return -EINVAL;
		}

		ret = IMP_ISP_SetRiscvInfo(i, riscv_info);
		if(ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_SetRiscvInfo failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	return 0;
}

static int tx_isp_riscv_hf_prepare_tiziano_para(void)
{
	int ret;

	ret = tx_isp_riscv_hf_init_para_vaddr();
	if (ret < 0) {
		fast_param.riscv.is_run = 0;
		return 0;
	}

	fast_param.riscv.is_run = 1;
	DEBUG_TTFF(__func__, __LINE__, "wait riscv frame done");
	ret = tx_isp_riscv_hf_wait_done();
	DEBUG_TTFF(__func__, __LINE__, "tx_isp_stop_riscv done");
	if (ret == -ETIMEDOUT) {
		printk("stop riscv timeout\n");
		fast_param.riscv.is_pass = 0;
	} else if (ret < 0) {
		return ret;
	}

	return tx_isp_riscv_hf_copy_tiziano_para();
}

static int tx_isp_riscv_hf_get_night_mode(void)
{
	void *riscv_info = tx_isp_riscv_hf_get_slot(0);

	if (riscv_info == NULL) {
		return 0;
	}

	return (int)tx_isp_riscv_hf_read_u32(riscv_info, TX_ISP_RISCV_IS_NIGHT_OFFSET);
}

#define TX_ISP_RISCV_IR_STATUS_IGNORE ((1 << 0) + (2 << 4))

int32_t tx_isp_riscv_hf_apply_tiziano_result(void)
{
	int ret;

	DEBUG_TTFF(__func__, __LINE__, "tx_isp_stop_riscv start");
	ret = tx_isp_riscv_hf_prepare_tiziano_para();
	if(ret < 0) {
		printk("tx_isp_riscv_hf_prepare_tiziano_para failed\n");
		return ret;
	}
	/*
	 * Hard photosensitive transmission state:
	 * bit0: 0 is day time, 1 is night.
	 * bit4: 0 turns off white light during the day, 1 turns on white light at night.
	 */
	fast_param.is_night = tx_isp_riscv_hf_get_night_mode();
	if (fast_param.is_night > TX_ISP_RISCV_IR_STATUS_IGNORE) {
		fast_param.is_night = TX_ISP_RISCV_IR_STATUS_IGNORE;
	}
	printk("Tuning mode is:%#x\n", fast_param.is_night);

	if (fast_param.riscv.is_run == 1) {
		(void)riscv_printf();
	}
	tx_isp_riscv_hf_clear_para_vaddr();

	riscv_mem_free();

	return 0;
}
