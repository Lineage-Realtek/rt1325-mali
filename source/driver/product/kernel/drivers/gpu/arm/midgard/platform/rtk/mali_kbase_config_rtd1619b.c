#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/reset.h>
#include <linux/pm_runtime.h>
#include <linux/debugfs.h>
#include <mali_kbase.h>
#include <mali_kbase_defs.h>
#include <mali_kbase_config.h>
#include "mali_kbase_config_platform.h"
#include "mali_kbase_config_rtk.h"

static void rtd1619b_gpu_sram_workaround(struct kbase_device *kbdev)
{
	u32 val;

	val = kbdev_reg_read(kbdev, 0x60B0);
	kbdev_reg_write(kbdev, 0x60B0, val | 0x8051C364);
	kbdev_reg_write(kbdev, 0x60B0, val & ~0x8051C364);
}

static void rtd1619b_gpu_bisr(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	int ret = 0;
	ktime_t start;
	s64 delta_us;

	start = ktime_get();
	if (pdata->auto_bist)
		goto polling;

	kbdev_reg_write(kbdev, 0x6010, 0x00003030);
polling:
	/* wait BISR_DONE_ALL */
	ret |= kbdev_reg_check_timeout(kbdev, 0x6040, 0x00001001, 0x00001001, 100);
	delta_us = ktime_to_us(ktime_sub(ktime_get(), start));

	if (ret)
		dev_err(pdata->dev, "%s takes %lld us, ret=%d\n", __func__, delta_us, ret);
	else
		dev_dbg(pdata->dev, "%s takes %lld us, ret=%d\n", __func__, delta_us, ret);
}

static int rtd1619b_gpu_power_on(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

	dev_dbg(pdata->dev, "%s\n", __func__);

	reset_control_deassert(pdata->rstc);
	reset_control_deassert(pdata->rstc_bist);
	kbdev_enable_clocks(kbdev);

	rtd1619b_gpu_sram_workaround(kbdev);
	rtd1619b_gpu_bisr(kbdev);
	pdata->power = 1;
	return 0;
}

static int rtd1619b_gpu_power_off(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

	dev_dbg(pdata->dev, "%s\n", __func__);

	kbdev_disable_clocks(kbdev);
	reset_control_assert(pdata->rstc_bist);
	reset_control_assert(pdata->rstc);

	pdata->power = 0;
	return 0;
}

static int rtd1619b_gpu_init(struct kbase_device *kbdev)
{
	rtd1619b_gpu_power_on(kbdev);
	/*
	 * If rtd1619b_gpu_power_on() is used, the clk_prepare_enable has been
	 * execute twice. Undo once.
	 */
	kbdev_disable_clocks(kbdev);
	return 0;
}

const struct rtk_gpu_ops rtd1619b_gpu_ops = {
	.init = rtd1619b_gpu_init,
	.power_on = rtd1619b_gpu_power_on,
	.power_off = rtd1619b_gpu_power_off,
};

