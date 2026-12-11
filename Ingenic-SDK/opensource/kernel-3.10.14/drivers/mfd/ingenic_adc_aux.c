/**
 * drivers/mfd/ingenic-adc-aux.c
 *
 * aux1 aux2 channels voltage sample interface for Ingenic SoC
 *
 * Copyright(C)2012 Ingenic Semiconductor Co., LTD.
 * http://www.ingenic.cn
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License.
 */
#include <linux/err.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/cdev.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/proc_fs.h>
#include <linux/mfd/core.h>
#include <linux/delay.h>
#include <linux/vmalloc.h>/*for vfree*/
#include <linux/miscdevice.h>
#include <linux/uaccess.h>

#include <irq.h>

/*adc and tsensor mutex*/
#ifdef CONFIG_JZ_TEMP
extern struct mutex adcmutex;
#else
DEFINE_MUTEX(adcmutex);
#endif

#ifdef CONFIG_SOC_PRJ008
/*
 * PRJ008 SADC AUX 补偿表。
 *
 * adc_cal_value[] 是分档电压阈值，adc_com_value_*[] 是对应补偿量，两者单位均为
 * 0.1mV，与 jz_adc_aux_sample_volt() 中 sadc_volt = raw * VREF_ADC * 10 / AUXCONST
 * 的量纲一致。标定对象是物理输入电压，因此调整 VREF_ADC 不需要缩放本表。
 *
 * 覆盖范围：0 ~ adc_cal_value[0]/10 = 1800.0mV（VREF_ADC 默认 1800mV 时的满量程）。
 * 若通过 ADC_SET_VREF 把 VREF_ADC 调到 1800 以上，可测电压会超出本表范围，
 * 超出部分落入 adc_cal_value[0] 档，即补偿量为 0（不做补偿）。
 */
int adc_cal_value[] = {
	18000,17000,16000,15000,14000,
	13000,12000,11000,10000,9000,
	8000,7000,6000,5000,4000,
	3000,2000,1000,0,
};
/* 贴片板 + DCDC，典型误差。默认使用，元素个数须与 adc_cal_value 一致 */
static const int adc_com_value_smt[] = {
	0,748,703,658,625,
	575,535,493,453,398,
	350,318,270,235,183,
	138,93,60,18,
};

/* socket 板，典型误差。元素个数须与 adc_cal_value 一致 */
static const int adc_com_value_socket[] = {
	0,656,615,576,541,
	497,459,408,423,379,
	334,283,245,209,157,
	127,74,45,9,
};

#define ADC_CAL_LEN  ARRAY_SIZE(adc_cal_value)
#define ADC_COM_LEN  ARRAY_SIZE(adc_com_value_smt)

/*
 * 当前生效的补偿表。默认贴片板，运行期可通过
 * /sys/module/ingenic_adc_aux/parameters/adc_map 切换（echo smt|socket）。
 * 写入侧用 adcmutex 串行化，读取侧 jz_adc_aux_read() 已持有该锁。
 */
static const int *adc_com_value = adc_com_value_smt;
static const char *adc_map_name = "smt";

static int adc_map_set(const char *val, const struct kernel_param *kp)
{
	const int *map;
	const char *name;
	bool changed;

	if (sysfs_streq(val, "smt")) {
		map = adc_com_value_smt;
		name = "smt";
	} else if (sysfs_streq(val, "socket")) {
		map = adc_com_value_socket;
		name = "socket";
	} else {
		pr_err("ingenic_adc_aux: invalid adc_map \"%s\", expect \"smt\" or \"socket\"\n",
		       val);
		return -EINVAL;
	}

	mutex_lock(&adcmutex);
	changed = (adc_com_value != map);
	adc_com_value = map;
	adc_map_name = name;
	mutex_unlock(&adcmutex);

	if (changed)
		pr_info("ingenic_adc_aux: adc_map switched to %s\n", name);

	return 0;
}

static int adc_map_get(char *buffer, const struct kernel_param *kp)
{
	return sprintf(buffer, "%s\n", adc_map_name);
}

static struct kernel_param_ops adc_map_ops = {
	.set	= adc_map_set,
	.get	= adc_map_get,
};
module_param_cb(adc_map, &adc_map_ops, NULL, 0644);
#endif

static unsigned int VREF_ADC = 1800;
#define AUXCONST   4096

#define ADC_ENABLE			0
#define ADC_DISABLE			1
#define ADC_SET_VREF		2

#ifdef CONFIG_MFD_JZ_SADC_AUX_AVERAGE
#define ADC_AVERAGE_SAMPLE_COUNT	10
#endif

#ifndef BITS_H2L
#define BITS_H2L(msb, lsb)	((0xFFFFFFFF >> (32-((msb)-(lsb)+1))) << (lsb))
#endif

struct jz_adc_aux {
	char aux_name[32];
	struct platform_device *pdev;

	struct resource *mem;
	void __iomem *base;

	int irq;

	const struct mfd_cell *cell;

	unsigned int voltage;

	struct completion read_completion;

	struct miscdevice mdev;

	bool enabled;
	bool was_enabled;	/* state before suspend */
};


enum aux_ch {
	SADC_AUX0,
	SADC_AUX1,
};
extern int jz_adc_set_config(struct device *dev, uint32_t mask, uint32_t val);

static unsigned int jz_adc_aux_read_raw(struct jz_adc_aux *jz_adc_aux)
{
	unsigned int val = readl(jz_adc_aux->base);

	if (jz_adc_aux->pdev->id == SADC_AUX1)
		return (val >> 16) & 0xfff;

	return val & 0xfff;
}

static irqreturn_t jz_jz_adc_aux_irq_handler(int irq, void *devid)
{
	struct jz_adc_aux *jz_adc_aux = (struct jz_adc_aux *)devid;

	complete(&jz_adc_aux->read_completion);

	return IRQ_HANDLED;
}

#ifdef CONFIG_PM
static int jz_adc_aux_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct jz_adc_aux *adc_aux = platform_get_drvdata(pdev);

	if (!adc_aux)
		return 0;

	dev_dbg(&pdev->dev, "Ingenic adc aux suspend. %d,%p\n",adc_aux->was_enabled, adc_aux->cell->enable);
	adc_aux->was_enabled = adc_aux->enabled;

	if (adc_aux->enabled && adc_aux->cell && adc_aux->cell->disable) {
		adc_aux->cell->disable(pdev);
		adc_aux->enabled = false;
	}

	return 0;
}

static int jz_adc_aux_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct jz_adc_aux *adc_aux = platform_get_drvdata(pdev);

	if (!adc_aux)
		return 0;
	dev_dbg(&pdev->dev, "Ingenic adc aux resume.%d,%p\n",adc_aux->was_enabled, adc_aux->cell->enable);

	if (adc_aux->was_enabled && adc_aux->cell && adc_aux->cell->enable) {
		adc_aux->cell->enable(pdev);
		adc_aux->enabled = true;
	}

	return 0;
}

static const struct dev_pm_ops jz_adc_aux_pm_ops = {
	.suspend = jz_adc_aux_suspend,
	.resume = jz_adc_aux_resume,
};
#endif

#ifdef CONFIG_SOC_PRJ008
int adc_get_compensation(int sadc_volt)
{
	int i;

	/* 超出标定上限（1800.0mV）的落入首档，补偿量为 0 */
	if (sadc_volt >= adc_cal_value[0]) {
		return adc_com_value[0];
	}

	for (i = 1; i < ADC_CAL_LEN; i++) {
		// 区间：adc_cal_value[i] ≤ sadc_volt < adc_cal_value[i-1]
		if (sadc_volt >= adc_cal_value[i] && sadc_volt < adc_cal_value[i-1])
		{
			return adc_com_value[i];
		}
	}

	return adc_com_value[ADC_CAL_LEN - 1];
}
#endif

int jz_adc_aux_sample_volt(enum aux_ch channels,struct jz_adc_aux *jz_adc_aux)
{
	unsigned long tmp;
	unsigned int raw = 0;
	int sadc_volt = 0;
#ifdef CONFIG_SOC_PRJ008
	int comp = 0;
#endif
	int retry = 3;

	if (!jz_adc_aux) {
		printk("jz_adc_aux is null ! return\n");
		return -EINVAL;
	}

	INIT_COMPLETION(jz_adc_aux->read_completion);

	if (jz_adc_aux->cell->enable(jz_adc_aux->pdev))
		return -EIO;
	jz_adc_aux->enabled = true;
	enable_irq(jz_adc_aux->irq);

restart:
	tmp = wait_for_completion_interruptible_timeout(&jz_adc_aux->read_completion, HZ);
	if (tmp > 0) {
		raw = jz_adc_aux_read_raw(jz_adc_aux);
	} else if(tmp == -ERESTARTSYS){
		if (--retry > 0)
			goto restart;
		disable_irq(jz_adc_aux->irq);
		jz_adc_aux->cell->disable(jz_adc_aux->pdev);
		jz_adc_aux->enabled = false;
		return -EINTR;
	} else {
		disable_irq(jz_adc_aux->irq);
		jz_adc_aux->cell->disable(jz_adc_aux->pdev);
		jz_adc_aux->enabled = false;
		return -ETIMEDOUT;
	}

	disable_irq(jz_adc_aux->irq);
	jz_adc_aux->cell->disable(jz_adc_aux->pdev);
	jz_adc_aux->enabled = false;

	sadc_volt = raw * VREF_ADC * 10 / AUXCONST;

#ifdef CONFIG_SOC_PRJ008
	comp = adc_get_compensation(sadc_volt);
	sadc_volt -= comp;
	if (sadc_volt < 0)
		sadc_volt = 0;
#endif

	/* 上限钳位: 12-bit ADC raw值最大为4095，输出电压不应超过满量程 */
	{
		int max_volt = 4095 * VREF_ADC * 10 / AUXCONST;
		if (sadc_volt > max_volt)
			sadc_volt = max_volt;
	}

	return sadc_volt;
}

#ifdef CONFIG_MFD_JZ_SADC_AUX_AVERAGE
static int jz_adc_aux_sample_average(enum aux_ch channels,
		struct jz_adc_aux *jz_adc_aux)
{
	unsigned int sum = 0;
	int sample;
	int i;

	for (i = 0; i < ADC_AVERAGE_SAMPLE_COUNT; i++) {
		sample = jz_adc_aux_sample_volt(channels, jz_adc_aux);
		if (sample < 0)
			return sample;

		sum += sample;
	}

	return sum / ADC_AVERAGE_SAMPLE_COUNT;
}
#endif


int jz_adc_aux_open(struct inode *inode, struct file *filp)
{
	//struct miscdevice *dev = filp->private_data;
	//struct jz_adc_aux *axu = container_of(dev, struct jz_adc_aux, mdev);
	return 0;
}

int jz_adc_aux_release(struct inode *inode, struct file *filp)
{
	return 0;
}

ssize_t jz_adc_aux_read(struct file *filp, char *buf, size_t len, loff_t *off)
{
	int sadc_val;
	struct miscdevice *dev = filp->private_data;
	struct jz_adc_aux *aux = container_of(dev, struct jz_adc_aux, mdev);

	if (len < sizeof(sadc_val))
		return -EINVAL;

	mutex_lock(&adcmutex);
#ifdef CONFIG_MFD_JZ_SADC_AUX_AVERAGE
	sadc_val = jz_adc_aux_sample_average(aux->pdev->id, aux);
#else
	sadc_val = jz_adc_aux_sample_volt(aux->pdev->id,aux);
#endif
	if (sadc_val < 0) {
		printk("jz_adc_aux read value error !!\n");
		mutex_unlock(&adcmutex);
		return -EINVAL;
	}

	if(copy_to_user(buf, &sadc_val, sizeof(int))) {
		mutex_unlock(&adcmutex);
		return -EFAULT;
	}
	mutex_unlock(&adcmutex);

	return sizeof(int);
}

static long jz_adc_aux_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	int ret = 0;
	unsigned int vref;
	// struct miscdevice *dev = filp->private_data;
	// struct jz_adc_aux *adc_aux = container_of(dev, struct jz_adc_aux, mdev);

	mutex_lock(&adcmutex);
	switch (cmd) {
		case ADC_ENABLE:
			//ret = adc_aux->cell->enable(adc_aux->pdev);
			break;
		case ADC_DISABLE:
			//ret = adc_aux->cell->disable(adc_aux->pdev);
			break;
		case ADC_SET_VREF:
			if (copy_from_user(&vref, (void __user *)arg, sizeof(vref))) {
				ret = -EFAULT;
				break;
			}
			if (vref < 1000 || vref > 2500) {
				ret = -EINVAL;
				break;
			}
			VREF_ADC = vref;
			break;
		default:
			ret = -1;
			printk("%s:unsupported ioctl cmd\n",__func__);
	}
	mutex_unlock(&adcmutex);

	return ret;
}

struct file_operations jz_adc_aux_fops= {
	.owner= THIS_MODULE,
	.open= jz_adc_aux_open,
	.release= jz_adc_aux_release,
	.read= jz_adc_aux_read,
	.unlocked_ioctl= jz_adc_aux_ioctl,
};

static int jz_adc_aux_probe(struct platform_device *pdev)
{
	int ret = 0;

	struct jz_adc_aux *jz_adc_aux = NULL;

	jz_adc_aux = kzalloc(sizeof(*jz_adc_aux), GFP_KERNEL);
	if (!jz_adc_aux) {
		dev_err(&pdev->dev, "Failed to allocate driver structre\n");
		return -ENOMEM;
	}

	jz_adc_aux->cell = mfd_get_cell(pdev);
	if (!jz_adc_aux->cell) {
		ret = -ENOENT;
		dev_err(&pdev->dev, "Failed to get mfd cell for jz_adc_aux!\n");
		goto err_free;
	}

	jz_adc_aux->irq = platform_get_irq(pdev, 0);
	if (jz_adc_aux->irq < 0) {
		ret = jz_adc_aux->irq;
		dev_err(&pdev->dev, "Failed to get platform irq: %d\n", ret);
		goto err_free;
	}

	jz_adc_aux->mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!jz_adc_aux->mem) {
		ret = -ENOENT;
		dev_err(&pdev->dev, "Failed to get platform mmio resource\n");
		goto err_free;
	}

	jz_adc_aux->base = ioremap_nocache(jz_adc_aux->mem->start,resource_size(jz_adc_aux->mem));
	if (!jz_adc_aux->base) {
		ret = -EBUSY;
		dev_err(&pdev->dev, "Failed to ioremap mmio memory\n");
		goto err_free;
	}

	jz_adc_aux->pdev = pdev;
	jz_adc_aux->mdev.minor = MISC_DYNAMIC_MINOR;
	sprintf(jz_adc_aux->aux_name, "ingenic_adc_aux_%d", pdev->id);
	jz_adc_aux->mdev.name = jz_adc_aux->aux_name;
	jz_adc_aux->mdev.fops = &jz_adc_aux_fops;

	ret = misc_register(&jz_adc_aux->mdev);
	if (ret < 0) {
		dev_err(&pdev->dev, "misc_register failed\n");
		goto err_iounmap;
	}

	init_completion(&jz_adc_aux->read_completion);

	ret = request_irq(jz_adc_aux->irq, jz_jz_adc_aux_irq_handler, 0, pdev->name, jz_adc_aux);
	if (ret) {
		dev_err(&pdev->dev, "Failed to request irq %d\n", ret);
		goto err_misc_deregister;
	}

	disable_irq(jz_adc_aux->irq);

	platform_set_drvdata(pdev, jz_adc_aux);

	return 0;

err_misc_deregister:
	misc_deregister(&jz_adc_aux->mdev);
err_iounmap:
	iounmap(jz_adc_aux->base);
err_free :
	kfree(jz_adc_aux);
	return ret;

}

static int jz_adc_aux_remove(struct platform_device *pdev)
{
	struct jz_adc_aux *jz_adc_aux = platform_get_drvdata(pdev);

	misc_deregister(&jz_adc_aux->mdev);
	free_irq(jz_adc_aux->irq, jz_adc_aux);
	iounmap(jz_adc_aux->base);
	kfree(jz_adc_aux);

	return 0;
}

static struct platform_driver jz_adc_aux_driver = {
	.probe	= jz_adc_aux_probe,
	.remove	= jz_adc_aux_remove,
	.driver = {
		.name	= "jz-aux",
		.owner	= THIS_MODULE,
#ifdef CONFIG_PM
		.pm	= &jz_adc_aux_pm_ops,
#endif
	},
};

static int __init jz_adc_aux_init(void)
{
	platform_driver_register(&jz_adc_aux_driver);

	return 0;
}

static void __exit jz_adc_aux_exit(void)
{
	platform_driver_unregister(&jz_adc_aux_driver);
}

module_init(jz_adc_aux_init);
module_exit(jz_adc_aux_exit);

MODULE_ALIAS("platform: JZ jz_adc_aux");
MODULE_AUTHOR("Guo Xu<xu.guo@ingenic.com>");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("JZ adc aux sample driver");
