/**
 * aux0 aux1 channels voltage sample interface for Ingenic SoC
 *
 * Copyright(C)2024 Ingenic Semiconductor Co., LTD.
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
#include <linux/string.h>

#include <irq.h>


/*ADC and Tsensor mutex*/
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
 * 0.1mV，与 ingenic_adc_aux_sample_volt() 中
 * sadc_volt = raw * VREF_ADC * 10 / AUXCONST 的量纲一致。标定对象是物理输入电压，
 * 因此调整 VREF_ADC 不需要缩放本表。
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
 * 写入侧用 adcmutex 串行化，读取侧 ingenic_adc_aux_read() 已持有该锁。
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

static unsigned long int VREF_ADC = 1800;

#define AUXCONST   4096

#define ADC_MAGIC_NUMBER	'A'
#define ADC_ENABLE			_IO(ADC_MAGIC_NUMBER, 11)
#define ADC_DISABLE			_IO(ADC_MAGIC_NUMBER, 22)
#define ADC_SET_VREF		_IOW(ADC_MAGIC_NUMBER, 33, unsigned int)

#ifdef CONFIG_MFD_INGENIC_SADC_AUX_AVERAGE
#define ADC_AVERAGE_SAMPLE_COUNT	10
#endif

#ifndef BITS_H2L
#define BITS_H2L(msb, lsb)	((0xFFFFFFFF >> (32-((msb)-(lsb)+1))) << (lsb))
#endif

/**
 *	* INIT_COMPLETION - reinitialize a completion structure
 *	 * @x:	completion structure to be reinitialized
 *	  *
 *	   * This macro should be used to reinitialize a completion structure so it can
 *		* be reused. This is especially important after complete_all() is used.
 *		 */
#define INIT_COMPLETION(x)		((x).done = 0)


struct ingenic_adc_aux {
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
extern int ingenic_adc_set_config(struct device *dev, uint32_t mask, uint32_t val);

static unsigned int ingenic_adc_aux_read_raw(struct ingenic_adc_aux *ingenic_adc_aux)
{
	unsigned int val = readl(ingenic_adc_aux->base);

	if (ingenic_adc_aux->pdev->id == SADC_AUX1)
		return (val >> 16) & 0xfff;

	return val & 0xfff;
}

static irqreturn_t ingenic_adc_aux_irq_handler(int irq, void *devid)
{
	struct ingenic_adc_aux *ingenic_adc_aux = (struct ingenic_adc_aux *)devid;

	complete(&ingenic_adc_aux->read_completion);

	return IRQ_HANDLED;
}

#ifdef CONFIG_PM
static int ingenic_adc_aux_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct ingenic_adc_aux *adc_aux = platform_get_drvdata(pdev);

	if (!adc_aux)
		return 0;

	adc_aux->was_enabled = adc_aux->enabled;

	if (adc_aux->enabled && adc_aux->cell && adc_aux->cell->disable) {
		adc_aux->cell->disable(pdev);
		adc_aux->enabled = false;
	}

	return 0;
}

static int ingenic_adc_aux_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct ingenic_adc_aux *adc_aux = platform_get_drvdata(pdev);

	if (!adc_aux)
		return 0;

	if (adc_aux->was_enabled && adc_aux->cell && adc_aux->cell->enable) {
		adc_aux->cell->enable(pdev);
		adc_aux->enabled = true;
	}

	return 0;
}

static const struct dev_pm_ops ingenic_adc_aux_pm_ops = {
	.suspend = ingenic_adc_aux_suspend,
	.resume = ingenic_adc_aux_resume,
};
#endif

#ifdef CONFIG_SOC_PRJ008
int adc_get_compensation(int sadc_volt)
{
	int i;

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

int ingenic_adc_aux_sample_volt(enum aux_ch channels,struct ingenic_adc_aux *ingenic_adc_aux)
{
	unsigned long tmp;
	unsigned int raw = 0;
	int sadc_volt = 0;
#ifdef CONFIG_SOC_PRJ008
	int comp = 0;
#endif
	int retry = 3;

	if (!ingenic_adc_aux) {
		printk("ingenic_adc_aux is null ! return\n");
		return -EINVAL;
	}

	INIT_COMPLETION(ingenic_adc_aux->read_completion);

	if (ingenic_adc_aux->cell->enable(ingenic_adc_aux->pdev))
		return -EIO;
	ingenic_adc_aux->enabled = true;
	enable_irq(ingenic_adc_aux->irq);

restart:
	tmp = wait_for_completion_interruptible_timeout(&ingenic_adc_aux->read_completion, HZ);
	if (tmp > 0) {
		raw = ingenic_adc_aux_read_raw(ingenic_adc_aux);
	} else if(tmp == -ERESTARTSYS){
		if (--retry > 0)
			goto restart;
		disable_irq(ingenic_adc_aux->irq);
		ingenic_adc_aux->cell->disable(ingenic_adc_aux->pdev);
		ingenic_adc_aux->enabled = false;
		return -EINTR;
	} else {
		disable_irq(ingenic_adc_aux->irq);
		ingenic_adc_aux->cell->disable(ingenic_adc_aux->pdev);
		ingenic_adc_aux->enabled = false;
		return -ETIMEDOUT;
	}

	disable_irq(ingenic_adc_aux->irq);
	ingenic_adc_aux->cell->disable(ingenic_adc_aux->pdev);
	ingenic_adc_aux->enabled = false;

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

#ifdef CONFIG_MFD_INGENIC_SADC_AUX_AVERAGE
static int ingenic_adc_aux_sample_average(enum aux_ch channels,
		struct ingenic_adc_aux *ingenic_adc_aux)
{
	unsigned int sum = 0;
	int sample;
	int i;

	for (i = 0; i < ADC_AVERAGE_SAMPLE_COUNT; i++) {
		sample = ingenic_adc_aux_sample_volt(channels, ingenic_adc_aux);
		if (sample < 0)
			return sample;

		sum += sample;
	}

	return sum / ADC_AVERAGE_SAMPLE_COUNT;
}
#endif


int ingenic_adc_aux_open(struct inode *inode, struct file *filp)
{
	//struct miscdevice *dev = filp->private_data;
	//struct ingenic_adc_aux *axu = container_of(dev, struct ingenic_adc_aux, mdev);
	return 0;
}

int ingenic_adc_aux_release(struct inode *inode, struct file *filp)
{
	return 0;
}

ssize_t ingenic_adc_aux_read(struct file *filp, char *buf, size_t len, loff_t *off)
{
	int sadc_val;
	struct miscdevice *dev = filp->private_data;
	struct ingenic_adc_aux *aux = container_of(dev, struct ingenic_adc_aux, mdev);

	if (len < sizeof(sadc_val))
		return -EINVAL;

	mutex_lock(&adcmutex);
#ifdef CONFIG_MFD_INGENIC_SADC_AUX_AVERAGE
	sadc_val = ingenic_adc_aux_sample_average(aux->pdev->id, aux);
#else
	sadc_val = ingenic_adc_aux_sample_volt(aux->pdev->id,aux);
#endif
	if (sadc_val < 0) {
		printk("ingenic_adc_aux read value error !!\n");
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

static long ingenic_adc_aux_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	int ret = 0;
	unsigned int vref;
	struct miscdevice *dev = filp->private_data;
	struct ingenic_adc_aux *adc_aux = container_of(dev, struct ingenic_adc_aux, mdev);

	mutex_lock(&adcmutex);
	if(_IOC_TYPE(cmd) == ADC_MAGIC_NUMBER) {
		switch (cmd) {
			case ADC_ENABLE:
				// ret = adc_aux->cell->enable(adc_aux->pdev);
				break;
			case ADC_DISABLE:
				// ret = adc_aux->cell->disable(adc_aux->pdev);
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
				printk("VREF_ADC=%ld\n",VREF_ADC);
				break;
			default:
				ret = -1;
				printk("%s:unsupported ioctl cmd\n",__func__);
		}
	}
	mutex_unlock(&adcmutex);

	return ret;
}

struct file_operations ingenic_adc_aux_fops= {
	.owner= THIS_MODULE,
	.open= ingenic_adc_aux_open,
	.release= ingenic_adc_aux_release,
	.read= ingenic_adc_aux_read,
	.unlocked_ioctl= ingenic_adc_aux_ioctl,
};

extern int key_fun_init(struct ingenic_adc_aux *ingenic_adc_aux);
static int ingenic_adc_aux_probe(struct platform_device *pdev)
{
	int ret = 0;

	struct ingenic_adc_aux *ingenic_adc_aux = NULL;

	ingenic_adc_aux = kzalloc(sizeof(*ingenic_adc_aux), GFP_KERNEL);
	if (!ingenic_adc_aux) {
		dev_err(&pdev->dev, "Failed to allocate driver structre\n");
		return -ENOMEM;
	}

	ingenic_adc_aux->cell = mfd_get_cell(pdev);
	if (!ingenic_adc_aux->cell) {
		ret = -ENOENT;
		dev_err(&pdev->dev, "Failed to get mfd cell for ingenic_adc_aux!\n");
		goto err_free;
	}

	ingenic_adc_aux->irq = platform_get_irq(pdev, 0);
	if (ingenic_adc_aux->irq < 0) {
		ret = ingenic_adc_aux->irq;
		dev_err(&pdev->dev, "Failed to get platform irq: %d\n", ret);
		goto err_free;
	}

	ingenic_adc_aux->mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!ingenic_adc_aux->mem) {
		ret = -ENOENT;
		dev_err(&pdev->dev, "Failed to get platform mmio resource\n");
		goto err_free;
	}

	ingenic_adc_aux->base = ioremap_nocache(ingenic_adc_aux->mem->start,resource_size(ingenic_adc_aux->mem));
	if (!ingenic_adc_aux->base) {
		ret = -EBUSY;
		dev_err(&pdev->dev, "Failed to ioremap mmio memory\n");
		goto err_free;
	}

	ingenic_adc_aux->pdev = pdev;
	ingenic_adc_aux->mdev.minor = MISC_DYNAMIC_MINOR;
	sprintf(ingenic_adc_aux->aux_name, "ingenic_adc_aux_%d", pdev->id);
	ingenic_adc_aux->mdev.name = ingenic_adc_aux->aux_name;
	ingenic_adc_aux->mdev.fops = &ingenic_adc_aux_fops;

	ret = misc_register(&ingenic_adc_aux->mdev);
	if (ret < 0) {
		dev_err(&pdev->dev, "misc_register failed\n");
		goto err_iounmap;
	}

	init_completion(&ingenic_adc_aux->read_completion);

	ret = request_irq(ingenic_adc_aux->irq, ingenic_adc_aux_irq_handler, 0, pdev->name, ingenic_adc_aux);
	if (ret) {
		dev_err(&pdev->dev, "Failed to request irq %d\n", ret);
		goto err_misc_deregister;
	}

	disable_irq(ingenic_adc_aux->irq);

	platform_set_drvdata(pdev, ingenic_adc_aux);

#ifdef CONFIG_ADC_BASED_KEY_FUN
	if (!strncmp(ingenic_adc_aux->aux_name, "ingenic_adc_aux_1", strlen("ingenic_adc_aux_1")))
		key_fun_init(ingenic_adc_aux);
#endif

	printk("ingenic sadc aux probe success\n");
	return 0;

err_misc_deregister:
	misc_deregister(&ingenic_adc_aux->mdev);
err_iounmap:
	iounmap(ingenic_adc_aux->base);
err_free :
	kfree(ingenic_adc_aux);
	return ret;

}

static int ingenic_adc_aux_remove(struct platform_device *pdev)
{
	struct ingenic_adc_aux *ingenic_adc_aux = platform_get_drvdata(pdev);

	misc_deregister(&ingenic_adc_aux->mdev);
	free_irq(ingenic_adc_aux->irq, ingenic_adc_aux);
	iounmap(ingenic_adc_aux->base);
	kfree(ingenic_adc_aux);

	return 0;
}

static struct platform_driver ingenic_adc_aux_driver = {
	.probe	= ingenic_adc_aux_probe,
	.remove	= ingenic_adc_aux_remove,
	.driver = {
		.name	= "ingenic-aux",
		.owner	= THIS_MODULE,
#ifdef CONFIG_PM
		.pm	= &ingenic_adc_aux_pm_ops,
#endif
	},
};

static int __init ingenic_adc_aux_init(void)
{
	platform_driver_register(&ingenic_adc_aux_driver);

	return 0;
}

static void __exit ingenic_adc_aux_exit(void)
{
	platform_driver_unregister(&ingenic_adc_aux_driver);
}

module_init(ingenic_adc_aux_init);
module_exit(ingenic_adc_aux_exit);

MODULE_ALIAS("platform: ingenic ingenic_adc_aux");
MODULE_AUTHOR("Guo Xu<xu.guo@ingenic.com>");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ingenic adc aux sample driver");
