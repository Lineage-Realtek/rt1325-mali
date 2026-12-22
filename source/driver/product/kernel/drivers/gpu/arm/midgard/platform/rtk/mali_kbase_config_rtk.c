#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/reset.h>
#include <linux/pm_runtime.h>
#include <linux/debugfs.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <mali_kbase.h>
#include <mali_kbase_defs.h>
#include <mali_kbase_config.h>
#include "mali_kbase_config_platform.h"
#include "mali_kbase_config_rtk.h"
#include <linux/nvmem-consumer.h>

static const struct of_device_id rtk_gpu_ids[] = {
	{ .compatible = "realtek,rtd1619-mali", .data = &rtd1619_gpu_ops, },
	{ .compatible = "realtek,rtd1319-mali", .data = &rtd1319_gpu_ops, },
	{ .compatible = "realtek,rtd1619b-mali", .data = &rtd1619b_gpu_ops, },
	{}
};

static int rtk_simple_gpu_power_on(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

        dev_dbg(pdata->dev, "%s\n", __func__);
	kbdev_enable_clocks(kbdev);
	return 0;
}

static int rtk_simple_gpu_power_off(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

        dev_dbg(pdata->dev, "%s\n", __func__);
	kbdev_disable_clocks(kbdev);
	return 0;
}

static int rtk_simple_gpu_init(struct kbase_device *kbdev)
{
	return 0;
}

const struct rtk_gpu_ops rtk_simple_gpu_ops = {
        .init = rtk_simple_gpu_init,
        .power_on = rtk_simple_gpu_power_on,
        .power_off = rtk_simple_gpu_power_off,
};

static int rtk_gpu_parse_dt(struct kbase_device *kbdev)
{
	struct device *dev = kbdev->dev;
	struct device_node *np = dev->of_node;
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	const struct of_device_id *match;

	if (of_find_property(np, "resets", NULL)) {
		pdata->rstc = devm_reset_control_get(dev, "core");
		if (IS_ERR(pdata->rstc))
			pdata->rstc = devm_reset_control_get(dev, NULL);
		if (IS_ERR_OR_NULL(pdata->rstc)) {
			dev_err(dev, "failed to get reset_control: %ld\n", PTR_ERR(pdata->rstc));
			return -EINVAL;
		}

		if (of_property_match_string(np, "reset-names", "bist") > 0) {
			pdata->rstc_bist = devm_reset_control_get(dev, "bist");
			if (IS_ERR(pdata->rstc_bist)) {
				dev_err(dev, "failed to get bist reset_control: %ld\n", PTR_ERR(pdata->rstc_bist));
				return PTR_ERR(pdata->rstc_bist);
			}
		}
	}

	if (of_find_property(np, "nvmem-cell-names", NULL)) {
		struct nvmem_cell *cell;

		cell = nvmem_cell_get(dev, "bist_rst_ctrl");
		if (IS_ERR(cell)) {
			dev_warn(dev, "failed to get bist-rst-ctrl: %ld\n", PTR_ERR(cell));
		} else {
			unsigned char *buf;
			size_t buf_size;

			buf = nvmem_cell_read(cell, &buf_size);
			dev_info(dev, "bist-rst-ctrl=%d\n", buf[0]);
			if (buf[0] == 0x2)
				pdata->auto_bist = 1;
			kfree(buf);
			nvmem_cell_put(cell);
		}
	}

	match = of_match_device(rtk_gpu_ids, dev);
	if (match)
		pdata->ops = match->data;
	else
		pdata->ops = &rtk_simple_gpu_ops;
	return 0;
}

static int kbase_platform_init(struct kbase_device *kbdev)
{
	struct device *dev = kbdev->dev;
	struct rtk_gpu_platform_data *pdata;
	int ret;

	pdata = devm_kzalloc(dev, sizeof(*pdata), GFP_KERNEL);
	if (!pdata)
		return -ENOMEM;
	kbdev->platform_context = pdata;
	pdata->dev = dev;

	ret = rtk_gpu_parse_dt(kbdev);
	if (ret) {
		dev_err(dev, "failed to parse from dt: %d\n", ret);
		return ret;
	}

	ret = rtk_gpu_init(kbdev);
	if (ret) {
		dev_err(dev, "failed to init platform: %d\n", ret);
		return ret;
	}

	return 0;
}

static void kbase_platform_term(struct kbase_device *kbdev)
{
	rtk_gpu_exit(kbdev);
	kbdev->platform_context = NULL;
}

struct kbase_platform_funcs_conf platform_funcs = {
	.platform_init_func = kbase_platform_init,
	.platform_term_func = kbase_platform_term,
};

static struct kbase_platform_config dummy_platform_config;

struct kbase_platform_config *kbase_get_platform_config(void)
{
	return &dummy_platform_config;
}

#ifdef MODULE_IMPORT_NS
MODULE_IMPORT_NS(ANDROID_GKI_VFS_EXPORT_ONLY);
#endif
