/** 这不是可编译文件 ，只是旧版本内核兼容新版本riscv 日志的示例 **/
static  int print_riscv_log(void)
{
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
// {
// 	int i;

// 	char *riscv_log_addr = (void *)ioremap(0x03FFC000, 8 * 1024);
// 	if (NULL == riscv_log_addr)
// 	{
// 		printk("riscv_log_addr mmap failed.\n");
// 		return -2;
// 	}

// 	printk("--------------------riscv_log start-----------------------\n");
// 	for (i = 0; i < 8 * 1024; i++) {
// 		printk("%c", *(riscv_log_addr + i));
// 		if (*(riscv_log_addr + i) == 0)
// 			break;
// 	}
// 	printk("\n");
// 	printk("--------------------riscv_log end-------------------------\n");
// 	memset(riscv_log_addr, 0, 8 * 1024);
// 	iounmap(riscv_log_addr);

// 	return 0;
// }

int riscv_printf(void)
{
	return print_riscv_log();
}

