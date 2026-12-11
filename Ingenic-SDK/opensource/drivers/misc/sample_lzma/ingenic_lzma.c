// SPDX-License-Identifier: GPL-2.0
/* Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 * Multi-kernel LZMA driver for 3.10, 4.4 and 5.10. */
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include "ingenic_lzma.h"

/* ---------- 3.10 / 5.10 compat ---------- */
#if LINUX_VERSION_CODE < KERNEL_VERSION(4,14,0)
#define compat_kernel_read(f, b, s, p)  vfs_read(f,  (char __user *)__force(b), s, p)
#define compat_kernel_write(f, b, s, p) vfs_write(f, (char __user *)__force(b), s, p)
#define compat_fs_begin()               mm_segment_t __old_fs = get_fs(); set_fs(KERNEL_DS)
#define compat_fs_end()                 set_fs(__old_fs)
#else
#define compat_kernel_read(f, b, s, p)  kernel_read(f, b, s, p)
#define compat_kernel_write(f, b, s, p) kernel_write(f, b, s, p)
#define compat_fs_begin()               do {} while (0)
#define compat_fs_end()                 do {} while (0)
#endif

/* filp_open returns NULL on 3.10, ERR_PTR on 5.10 */
static inline long compat_filp_err(struct file *fp)
{
	if (IS_ERR(fp))   return PTR_ERR(fp);
	if (!fp)           return -ENOENT;
	return 0;
}

/* ---------- constants ---------- */
#define LZMA_CHANNEL_COUNT          2
#define LZMA_REGISTER_WINDOW_SIZE   0x8000
#define LZMA_CPM_WINDOW_SIZE        0xff
#define LZMA_HARDWARE_TIMEOUT_MS    5000

/* CPM register bits (3.10 ingenic_lzma.c) */
#define CPM_LZMA_CLK_BIT            11
#define CPM_TNPU_CLK_BIT            4
#define CPM_LZMA1_CLK_BIT           15
#define CPM_LZMA_RESET_BIT          25
#define CPM_TNPU_DIV_VAL            0x20000011

/* ---------- globals ---------- */
static void __iomem *lzma_ioaddr[LZMA_CHANNEL_COUNT];
static void __iomem *cpm_ioaddr;
static void __iomem *lzma_in_buf;
static void __iomem *lzma_out_buf;
static DEFINE_MUTEX(lzma_lock);

static void lzma_writel(u32 value, u32 offset, char channel)
{ writel(value, lzma_ioaddr[(unsigned int)channel] + offset); }
static u32 lzma_readl(u32 offset, char channel)
{ return readl(lzma_ioaddr[(unsigned int)channel] + offset); }

/* direct CPM clock on (identical to SLT driver's FPGA_TEST path) */
static void lzma_clock_on(void)
{
	u32 v = readl(cpm_ioaddr + CPM_CLKGR1);
	writel(v & ~BIT(CPM_LZMA_CLK_BIT),           cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_CPCCR)
	       & ~BIT(CPM_LZMA_CLK_BIT),              cpm_ioaddr + CPM_CPCCR);
	writel(CPM_TNPU_DIV_VAL,                      cpm_ioaddr + CPM_TNPUCDR);
	writel(readl(cpm_ioaddr + CPM_CLKGR1)
	       & ~BIT(CPM_TNPU_CLK_BIT),              cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_CLKGR1)
	       & ~BIT(CPM_LZMA1_CLK_BIT),             cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_SRBC)
	       & ~BIT(CPM_LZMA_RESET_BIT),            cpm_ioaddr + CPM_SRBC);
}

static void lzma_clock_off(void)
{
	u32 v = readl(cpm_ioaddr + CPM_CLKGR1);
	writel(v | BIT(CPM_LZMA_CLK_BIT),             cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_CPCCR)
	       | BIT(CPM_LZMA_CLK_BIT),                cpm_ioaddr + CPM_CPCCR);
	writel(readl(cpm_ioaddr + CPM_TNPUCDR)
	       & ~BIT(29),                             cpm_ioaddr + CPM_TNPUCDR);
	writel(readl(cpm_ioaddr + CPM_CLKGR1)
	       | BIT(CPM_TNPU_CLK_BIT),               cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_CLKGR1)
	       | BIT(CPM_LZMA1_CLK_BIT),              cpm_ioaddr + CPM_CLKGR1);
	writel(readl(cpm_ioaddr + CPM_SRBC)
	       | BIT(CPM_LZMA_RESET_BIT),             cpm_ioaddr + CPM_SRBC);
}

static bool lzma_channel_is_valid(char ch) { return ch == 0 || ch == 1; }

static int lzma_wait_for_clear(char ch, u32 bit)
{
	unsigned long deadline = jiffies + msecs_to_jiffies(LZMA_HARDWARE_TIMEOUT_MS);
	while (lzma_readl(LZMA_CTRL, ch) & bit) {
		if (time_after_eq(jiffies, deadline)) return -ETIMEDOUT;
		cpu_relax();
	}
	return 0;
}

/* ---------- HW LZMA runner ---------- */
static int lzma_run(char channel, loff_t in_len, loff_t *out_len)
{
	u32 res;

	/* BIT31: switch to LZMA mode. ch1 → global ch0 (SLT ref). */
	if (channel == 1) {
		while (!(lzma_readl(LZMA_CTRL, 0) & BIT(31))) {
			lzma_writel(BIT(31), LZMA_CTRL, 0);
			cpu_relax();
		}
	} else {
		while (!(lzma_readl(LZMA_CTRL, channel) & BIT(31))) {
			lzma_writel(BIT(31), LZMA_CTRL, channel);
			cpu_relax();
		}
	}

	/* BIT7: global config on ch0 (SLT ref). */
	while (!(readl(lzma_ioaddr[0] + LZMA_CTRL) & BIT(7))) {
		writel(BIT(7), lzma_ioaddr[0] + LZMA_CTRL);
		cpu_relax();
	}

	/* RAM init */
	lzma_writel(BIT(1), LZMA_CTRL, channel);
	while (lzma_readl(LZMA_CTRL, channel) & BIT(1)) cpu_relax();

	lzma_writel(0, LZMA_RADDR_CFG_NUM, channel);
	lzma_writel(0, LZMA_RDATA_CFG_NUM, channel);

	/* set BS_BASE / BS_SIZE / DST_BASE */
	lzma_writel(LZMA_RMEM_BASE + LZMA_RMEM_INPUT_OFFSET,  LZMA_BS_BASE,  channel);
	lzma_writel(in_len,                                    LZMA_BS_SIZE,  channel);
	lzma_writel(LZMA_RMEM_BASE + LZMA_RMEM_OUTPUT_OFFSET, LZMA_DST_BASE, channel);

	if (lzma_readl(LZMA_BS_BASE, channel) != LZMA_RMEM_BASE + LZMA_RMEM_INPUT_OFFSET
	 || lzma_readl(LZMA_BS_SIZE, channel) != in_len
	 || lzma_readl(LZMA_DST_BASE, channel) != LZMA_RMEM_BASE + LZMA_RMEM_OUTPUT_OFFSET)
		return -EIO;

	/* start */
	lzma_writel(BIT(0), LZMA_CTRL, channel);
	if (lzma_wait_for_clear(channel, BIT(0))) return -ETIMEDOUT;

	res = lzma_readl(LZMA_FINAL_SIZE, channel);
	if (res > LZMA_OUT_BUF_SIZE) return -EOVERFLOW;
	*out_len = res;
	return 0;
}

/* ---------- ioctl ---------- */
static long lzma_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct lzma_file_info info;
	struct file *inf = NULL, *outf = NULL;
	char *iname, *oname;
	loff_t ilen, olen;
	long err;

	if (cmd != IOCTL_LAMA_WORK)   return -ENOTTY;
	if (copy_from_user(&info, (void __user *)arg, sizeof(info))) return -EFAULT;
	if (!info.input_name || !info.output_name
	    || !lzma_channel_is_valid(info.channel)
	    || info.size < 0 || info.size > LZMA_IN_BUF_SIZE) return -EINVAL;

	iname = strndup_user(info.input_name, PATH_MAX);
	if (IS_ERR(iname)) return PTR_ERR(iname);
	oname = strndup_user(info.output_name, PATH_MAX);
	if (IS_ERR(oname)) { kfree(iname); return PTR_ERR(oname); }

	mutex_lock(&lzma_lock);

	inf = filp_open(iname, O_RDONLY | O_NOFOLLOW, 0);
	if ((err = compat_filp_err(inf))) { inf = NULL; goto unlock; }

	ilen = i_size_read(file_inode(inf));
	if (ilen != info.size || ilen > LZMA_IN_BUF_SIZE) { err = -EINVAL; goto close_in; }

	outf = filp_open(oname, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644);
	if ((err = compat_filp_err(outf))) { outf = NULL; goto close_in; }

	if (!lzma_in_buf || !lzma_out_buf || !cpm_ioaddr
	    || !lzma_ioaddr[(unsigned int)info.channel]) { err = -ENODEV; goto close_out; }

	/* read input into rmem */
	{
		compat_fs_begin();
		loff_t pos = 0;
		ssize_t n = compat_kernel_read(inf, lzma_in_buf, ilen, &pos);
		compat_fs_end();
		if (n < 0)        { err = n;    goto close_out; }
		if (n != ilen)    { err = -EIO; goto close_out; }
	}

	lzma_clock_on();
	udelay(10);
	err = lzma_run(info.channel, ilen, &olen);
	lzma_clock_off();
	if (err) goto close_out;

	/* write output */
	{
		compat_fs_begin();
		loff_t pos = 0;
		ssize_t n = compat_kernel_write(outf, lzma_out_buf, olen, &pos);
		compat_fs_end();
		if (n < 0)        { err = n;    goto close_out; }
		if (n != olen)    { err = -EIO; goto close_out; }
	}

close_out:
	filp_close(outf, NULL);
close_in:
	filp_close(inf, NULL);
unlock:
	mutex_unlock(&lzma_lock);
	kfree(oname);
	kfree(iname);
	return err;
}

static const struct file_operations jz_lzma_ops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = lzma_ioctl,
};

static struct miscdevice jz_lzma_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "jz_lzma",
	.fops  = &jz_lzma_ops,
};

static void jz_lzma_dev_release(struct device *dev) { }

/* ---------- probe / remove ---------- */
static int jz_lzma_probe(struct platform_device *pdev)
{
	int ch, err;

	for (ch = 0; ch < LZMA_CHANNEL_COUNT; ch++) {
		struct resource *r = platform_get_resource(pdev, IORESOURCE_MEM, ch);
		if (!r) { err = -ENODEV; goto unmap_lzma; }
		lzma_ioaddr[ch] = ioremap(r->start, resource_size(r));
		if (!lzma_ioaddr[ch]) { err = -ENOMEM; goto unmap_lzma; }
	}

	cpm_ioaddr  = ioremap(JZ_CPM_START_ADDRESS, LZMA_CPM_WINDOW_SIZE);
	lzma_in_buf  = ioremap(LZMA_RMEM_BASE + LZMA_RMEM_INPUT_OFFSET,  LZMA_IN_BUF_SIZE);
	lzma_out_buf = ioremap(LZMA_RMEM_BASE + LZMA_RMEM_OUTPUT_OFFSET, LZMA_OUT_BUF_SIZE);
	if (!cpm_ioaddr || !lzma_in_buf || !lzma_out_buf) { err = -ENOMEM; goto unmap_all; }

	err = misc_register(&jz_lzma_misc);
	if (err) goto unmap_all;

	pr_info("jz_lzma: probed, /dev/jz_lzma ready\n");
	return 0;

unmap_all:
	if (lzma_out_buf) { iounmap(lzma_out_buf); lzma_out_buf = NULL; }
	if (lzma_in_buf)  { iounmap(lzma_in_buf);  lzma_in_buf  = NULL; }
	if (cpm_ioaddr)   { iounmap(cpm_ioaddr);   cpm_ioaddr   = NULL; }
unmap_lzma:
	while (ch > 0) { ch--; if (lzma_ioaddr[ch]) { iounmap(lzma_ioaddr[ch]); lzma_ioaddr[ch] = NULL; } }
	return err;
}

static int jz_lzma_remove(struct platform_device *pdev)
{
	int ch;
	misc_deregister(&jz_lzma_misc);
	if (lzma_out_buf) iounmap(lzma_out_buf);
	if (lzma_in_buf)  iounmap(lzma_in_buf);
	if (cpm_ioaddr)   iounmap(cpm_ioaddr);
	for (ch = 0; ch < LZMA_CHANNEL_COUNT; ch++)
		if (lzma_ioaddr[ch]) iounmap(lzma_ioaddr[ch]);
	lzma_out_buf = lzma_in_buf = cpm_ioaddr = NULL;
	memset(lzma_ioaddr, 0, sizeof(lzma_ioaddr));
	return 0;
}

static struct resource lzma_resources[] = {
	DEFINE_RES_MEM(JZ_LZMA_START_ADDRESS, LZMA_REGISTER_WINDOW_SIZE),
	DEFINE_RES_MEM(JZ_LZMA_START_ADDRESS + LZMA_REGISTER_WINDOW_SIZE, LZMA_REGISTER_WINDOW_SIZE),
};

static struct platform_device jz_lzma_pdev = {
	.name = "jz_lzma", .id = 0,
	.num_resources = ARRAY_SIZE(lzma_resources), .resource = lzma_resources,
	.dev.release = jz_lzma_dev_release,
};

static struct platform_driver jz_lzma_drv = {
	.probe = jz_lzma_probe, .remove = jz_lzma_remove,
	.driver.name = "jz_lzma",
};

static int __init jz_lzma_init(void)
{
	int err = platform_device_register(&jz_lzma_pdev);
	if (err) return err;
	err = platform_driver_register(&jz_lzma_drv);
	if (err) platform_device_unregister(&jz_lzma_pdev);
	return err;
}

static void __exit jz_lzma_exit(void)
{
	platform_driver_unregister(&jz_lzma_drv);
	platform_device_unregister(&jz_lzma_pdev);
}

module_init(jz_lzma_init);
module_exit(jz_lzma_exit);
MODULE_DESCRIPTION("Ingenic LZMA HW decompress (3.10/4.4/5.10)");
MODULE_LICENSE("GPL");
