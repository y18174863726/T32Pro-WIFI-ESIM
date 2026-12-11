// SPDX-License-Identifier: GPL-2.0-only
/*
 * CPU frequency scaling for Ingenic PRJ009 and PRJ010.
 */

#include <linux/clk.h>
#include <linux/cpufreq.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/pm_opp.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

#define PARENT_APLL		1
#define PARENT_MPLL		2
#define BIU_FREQ_THRESHOLD	750000000

struct ingenic_cpufreq {
	struct device *dev;
	struct cpufreq_frequency_table *dt_freq_table;
	struct cpufreq_frequency_table *freq_table;
	unsigned int dt_freq_count;
	unsigned int freq_count;
	/* Serializes CPU clock and voltage transitions. */
	struct mutex lock;

	struct clk *mux;
	struct clk *mpll;
	struct clk *sclka;
	struct clk *cpu_l2c_x1;
	struct clk *cpu_l2c_x2;
	unsigned long apll_rate;
	unsigned long mpll_rate;

	struct regulator *regulator;
	bool notifier_registered;
};

static struct ingenic_cpufreq *ingenic_cpufreq;
static unsigned long lpj_ref;

static int ingenic_cpufreq_transition_notifier(struct notifier_block *nb,
					       unsigned long event, void *data)
{
	struct cpufreq_freqs *freqs = data;

	if (event == CPUFREQ_PRECHANGE)
		lpj_ref = loops_per_jiffy;
	else if (event == CPUFREQ_POSTCHANGE)
		loops_per_jiffy = cpufreq_scale(lpj_ref, freqs->old, freqs->new);

	return NOTIFY_OK;
}

static struct notifier_block ingenic_cpufreq_notifier = {
	.notifier_call = ingenic_cpufreq_transition_notifier,
};

static bool ingenic_cpufreq_is_supported_rate(unsigned long rate,
					      unsigned long parent_rate)
{
	unsigned int divider;

	for (divider = 1; divider <= 16; divider++) {
		if (rate == parent_rate / divider)
			return true;
	}

	return false;
}

static int ingenic_cpufreq_build_table(struct ingenic_cpufreq *data)
{
	unsigned int i, count = 0;

	for (i = 0; i < data->dt_freq_count; i++) {
		unsigned long rate = data->dt_freq_table[i].frequency * 1000UL;
		unsigned int parent;

		if (ingenic_cpufreq_is_supported_rate(rate, data->apll_rate))
			parent = PARENT_APLL;
		else if (ingenic_cpufreq_is_supported_rate(rate, data->mpll_rate))
			parent = PARENT_MPLL;
		else
			continue;

		data->freq_table[count].frequency =
			data->dt_freq_table[i].frequency;
		data->freq_table[count].driver_data = parent;
		data->freq_table[count].flags = data->dt_freq_table[i].flags;
		count++;
	}

	if (!count)
		return -EINVAL;

	data->freq_table[count].frequency = CPUFREQ_TABLE_END;
	data->freq_count = count;

	return 0;
}

static int ingenic_cpufreq_get_clocks(struct ingenic_cpufreq *data)
{
	int ret;

	data->mpll = clk_get(NULL, "mpll");
	if (IS_ERR(data->mpll))
		return PTR_ERR(data->mpll);

	data->sclka = clk_get(NULL, "sclka");
	if (IS_ERR(data->sclka)) {
		ret = PTR_ERR(data->sclka);
		goto err_put_mpll;
	}

	data->mux = clk_get(NULL, "mux_cpu_l2c");
	if (IS_ERR(data->mux)) {
		ret = PTR_ERR(data->mux);
		goto err_put_sclka;
	}

	data->cpu_l2c_x1 = clk_get(NULL, "div_cpu_l2c_x1");
	if (IS_ERR(data->cpu_l2c_x1)) {
		ret = PTR_ERR(data->cpu_l2c_x1);
		goto err_put_mux;
	}

	data->cpu_l2c_x2 = clk_get(NULL, "div_cpu_l2c_x2");
	if (IS_ERR(data->cpu_l2c_x2)) {
		ret = PTR_ERR(data->cpu_l2c_x2);
		goto err_put_cpu_l2c_x1;
	}

	data->apll_rate = clk_get_rate(data->sclka);
	data->mpll_rate = clk_get_rate(data->mpll);
	if (!data->apll_rate || !data->mpll_rate) {
		ret = -EINVAL;
		goto err_put_cpu_l2c_x2;
	}

	return 0;

err_put_cpu_l2c_x2:
	clk_put(data->cpu_l2c_x2);
err_put_cpu_l2c_x1:
	clk_put(data->cpu_l2c_x1);
err_put_mux:
	clk_put(data->mux);
err_put_sclka:
	clk_put(data->sclka);
err_put_mpll:
	clk_put(data->mpll);
	return ret;
}

static void ingenic_cpufreq_put_clocks(struct ingenic_cpufreq *data)
{
	clk_put(data->cpu_l2c_x2);
	clk_put(data->cpu_l2c_x1);
	clk_put(data->mux);
	clk_put(data->sclka);
	clk_put(data->mpll);
}

static int ingenic_cpufreq_set_voltage(struct ingenic_cpufreq *data,
				       unsigned long rate)
{
	struct dev_pm_opp *opp;
	unsigned long voltage;

	if (!data->regulator)
		return 0;

	opp = dev_pm_opp_find_freq_exact(data->dev, rate, true);
	if (IS_ERR(opp))
		return PTR_ERR(opp);

	voltage = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	return regulator_set_voltage(data->regulator, voltage, voltage);
}

static int ingenic_cpufreq_init(struct cpufreq_policy *policy)
{
	struct ingenic_cpufreq *data = ingenic_cpufreq;

	policy->clk = data->apll_rate > BIU_FREQ_THRESHOLD ?
		data->cpu_l2c_x2 : data->cpu_l2c_x1;

	cpufreq_generic_init(policy, data->freq_table, 4000);
	return 0;
}

static int ingenic_cpufreq_target(struct cpufreq_policy *policy,
				  unsigned int index)
{
	struct ingenic_cpufreq *data = ingenic_cpufreq;
	struct cpufreq_frequency_table *entry = &data->freq_table[index];
	struct clk *target_clk, *parent_clk;
	unsigned long new_rate = entry->frequency * 1000UL;
	unsigned long old_rate = clk_get_rate(policy->clk);
	int ret;

	if (new_rate == old_rate)
		return 0;

	if (entry->driver_data == PARENT_APLL)
		parent_clk = data->sclka;
	else if (entry->driver_data == PARENT_MPLL)
		parent_clk = data->mpll;
	else
		return -EINVAL;

	target_clk = new_rate > BIU_FREQ_THRESHOLD ?
		data->cpu_l2c_x2 : data->cpu_l2c_x1;

	mutex_lock(&data->lock);

	if (new_rate > old_rate) {
		ret = ingenic_cpufreq_set_voltage(data, new_rate);
		if (ret)
			goto out_unlock;
	}

	/* Lower the divider before changing the CPU clock parent. */
	ret = clk_set_rate(target_clk, new_rate);
	if (ret)
		goto out_unlock;

	ret = clk_set_parent(data->mux, parent_clk);
	if (ret)
		goto out_unlock;

	ret = clk_set_rate(target_clk, new_rate);
	if (ret)
		goto out_unlock;

	if (new_rate < old_rate)
		ret = ingenic_cpufreq_set_voltage(data, new_rate);

	if (!ret) {
		policy->clk = target_clk;
		policy->cur = entry->frequency;
	}

out_unlock:
	mutex_unlock(&data->lock);
	return ret;
}

static struct cpufreq_driver ingenic_cpufreq_driver = {
	.name		= "ingenic-cpufreq",
	.flags		= CPUFREQ_NEED_INITIAL_FREQ_CHECK,
	.init		= ingenic_cpufreq_init,
	.verify		= cpufreq_generic_frequency_table_verify,
	.target_index	= ingenic_cpufreq_target,
	.get		= cpufreq_generic_get,
	.attr		= cpufreq_generic_attr,
};

static const struct of_device_id ingenic_cpufreq_match[] = {
	{ .compatible = "ingenic,PRJ009-cpufreq" },
	{ .compatible = "ingenic,PRJ010-cpufreq" },
	{ }
};
MODULE_DEVICE_TABLE(of, ingenic_cpufreq_match);

static int ingenic_cpufreq_probe(struct platform_device *pdev)
{
	struct ingenic_cpufreq *data;
	int ret;

	if (ingenic_cpufreq)
		return -EBUSY;

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->dev = &pdev->dev;
	ret = dev_pm_opp_of_add_table(data->dev);
	if (ret)
		return dev_err_probe(data->dev, ret, "failed to add OPP table\n");

	ret = dev_pm_opp_init_cpufreq_table(data->dev, &data->dt_freq_table);
	if (ret)
		goto err_remove_opp_table;

	ret = dev_pm_opp_get_opp_count(data->dev);
	if (ret < 0)
		goto err_free_dt_table;
	if (!ret) {
		ret = -EINVAL;
		goto err_free_dt_table;
	}
	data->dt_freq_count = ret;

	data->freq_table = kcalloc(data->dt_freq_count + 1,
				   sizeof(*data->freq_table), GFP_KERNEL);
	if (!data->freq_table) {
		ret = -ENOMEM;
		goto err_free_dt_table;
	}

	ret = ingenic_cpufreq_get_clocks(data);
	if (ret)
		goto err_free_freq_table;

	ret = ingenic_cpufreq_build_table(data);
	if (ret) {
		dev_err(data->dev, "no OPP matches the CPU parent clocks\n");
		goto err_put_clocks;
	}

#if IS_ENABLED(CONFIG_REGULATOR)
	data->regulator = devm_regulator_get_optional(data->dev, "cpu-core");
	if (IS_ERR(data->regulator)) {
		ret = PTR_ERR(data->regulator);
		if (ret != -ENODEV && ret != -ENOENT)
			goto err_put_clocks;
		data->regulator = NULL;
	}
#endif

	mutex_init(&data->lock);
	ret = cpufreq_register_notifier(&ingenic_cpufreq_notifier,
					CPUFREQ_TRANSITION_NOTIFIER);
	if (ret)
		goto err_put_clocks;
	data->notifier_registered = true;

	ingenic_cpufreq = data;
	ret = cpufreq_register_driver(&ingenic_cpufreq_driver);
	if (ret)
		goto err_unregister_notifier;

	platform_set_drvdata(pdev, data);
	return 0;

err_unregister_notifier:
	ingenic_cpufreq = NULL;
	cpufreq_unregister_notifier(&ingenic_cpufreq_notifier,
				    CPUFREQ_TRANSITION_NOTIFIER);
err_put_clocks:
	ingenic_cpufreq_put_clocks(data);
err_free_freq_table:
	kfree(data->freq_table);
err_free_dt_table:
	dev_pm_opp_free_cpufreq_table(data->dev, &data->dt_freq_table);
err_remove_opp_table:
	dev_pm_opp_of_remove_table(data->dev);
	return ret;
}

static int ingenic_cpufreq_remove(struct platform_device *pdev)
{
	struct ingenic_cpufreq *data = platform_get_drvdata(pdev);

	cpufreq_unregister_driver(&ingenic_cpufreq_driver);
	if (data->notifier_registered)
		cpufreq_unregister_notifier(&ingenic_cpufreq_notifier,
					    CPUFREQ_TRANSITION_NOTIFIER);
	ingenic_cpufreq = NULL;
	ingenic_cpufreq_put_clocks(data);
	kfree(data->freq_table);
	dev_pm_opp_free_cpufreq_table(data->dev, &data->dt_freq_table);
	dev_pm_opp_of_remove_table(data->dev);

	return 0;
}

static struct platform_driver ingenic_cpufreq_platform_driver = {
	.driver = {
		.name = "ingenic-cpufreq",
		.of_match_table = ingenic_cpufreq_match,
	},
	.probe = ingenic_cpufreq_probe,
	.remove = ingenic_cpufreq_remove,
};
module_platform_driver(ingenic_cpufreq_platform_driver);

MODULE_DESCRIPTION("Ingenic PRJ009/PRJ010 CPUFreq driver");
MODULE_LICENSE("GPL");
