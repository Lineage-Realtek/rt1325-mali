#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/reset.h>
#include <mali_kbase.h>
#include <mali_kbase_defs.h>
#include <mali_kbase_config.h>
#include "mali_kbase_config_platform.h"
#include "mali_kbase_config_rtk.h"

#define BISR_MODE0   0x4350
#define BISR_DONE0   0x4354
#define BISR0        0x4358
#define BISR0_0      0x435c

#define BISR_MODE1   0x4360
#define BISR_DONE1   0x4364
#define BISR1        0x4368
#define BISR1_0      0x436c

#define BISR_MODE2   0x4370
#define BISR_DONE2   0x4374
#define BISR2        0x4378
#define BISR2_0      0x437c

#define BISR_MODE3   0x4380
#define BISR_DONE3   0x4384
#define BISR3        0x4388
#define BISR3_0      0x438c

#define BISR_MODE4   0x4390
#define BISR_DONE4   0x4394
#define BISR4        0x4398
#define BISR4_0      0x439c

#define CTI_DMC_SEL  0x5090

static int rtd1619_gpu_bisr(struct kbase_device *kbdev)
{
	unsigned int val;
	unsigned int err = 0;
	int retry_cnt = 0;

	kbdev_reg_write(kbdev, BISR_MODE0, 0x00000001);
	kbdev_reg_write(kbdev, BISR_MODE1, 0x00000001);
	kbdev_reg_write(kbdev, BISR_MODE2, 0x00000001);
	kbdev_reg_write(kbdev, BISR_MODE3, 0x00000001);
	kbdev_reg_write(kbdev, BISR_MODE4, 0x00000001);

	kbdev_reg_write(kbdev, BISR0, 0x00000002);
	kbdev_reg_write(kbdev, BISR1, 0x00000002);
	kbdev_reg_write(kbdev, BISR2, 0x00000002);
	kbdev_reg_write(kbdev, BISR3, 0x00000002);
	kbdev_reg_write(kbdev, BISR4, 0x00000002);

	kbdev_reg_write(kbdev, BISR0, 0x00000003);
	kbdev_reg_write(kbdev, BISR1, 0x00000003);
	kbdev_reg_write(kbdev, BISR2, 0x00000003);
	kbdev_reg_write(kbdev, BISR3, 0x00000003);
	kbdev_reg_write(kbdev, BISR4, 0x00000003);

retry:
	retry_cnt++;
	if (retry_cnt > 200)
		return -ETIME;
	usleep_range(5000, 6000);
	val = kbdev_reg_read(kbdev, BISR_DONE0);
	if (~val & BIT(0))
		goto retry;
	err |= val;
	val = kbdev_reg_read(kbdev, BISR_DONE1);
	if (~val & BIT(0))
		goto retry;
	err |= val;
	val = kbdev_reg_read(kbdev, BISR_DONE2);
	if (~val & BIT(0))
		goto retry;
	err |= val;
	val = kbdev_reg_read(kbdev, BISR_DONE3);
	if (~val & BIT(0))
		goto retry;
	err |= val;
	val = kbdev_reg_read(kbdev, BISR_DONE4);
	if (~val & BIT(0))
		goto retry;
	err |= val;
	if (err & BIT(4))
		return -EFAULT;

	kbdev_reg_write(kbdev, BISR0, 0x00000007);
	kbdev_reg_write(kbdev, BISR1, 0x00000007);
	kbdev_reg_write(kbdev, BISR2, 0x00000007);
	kbdev_reg_write(kbdev, BISR3, 0x00000007);
	kbdev_reg_write(kbdev, BISR4, 0x00000007);

	kbdev_reg_write(kbdev, BISR_MODE0, 0x00000000);
	kbdev_reg_write(kbdev, BISR_MODE1, 0x00000000);
	kbdev_reg_write(kbdev, BISR_MODE2, 0x00000000);
	kbdev_reg_write(kbdev, BISR_MODE3, 0x00000000);
	kbdev_reg_write(kbdev, BISR_MODE4, 0x00000000);
	return 0;
}

int rtd1619_gpu_power_on(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	struct device *dev = pdata->dev;
	int ret;

	dev_dbg(pdata->dev, "%s\n", __func__);

	reset_control_deassert(pdata->rstc);
	kbdev_enable_clocks(kbdev);

	/* we don't do ip power on here, let driver control it */

	/* force reset */
	reset_control_assert(pdata->rstc);
	kbdev_disable_clocks(kbdev);
	kbdev_enable_clocks(kbdev);
	reset_control_deassert(pdata->rstc);
	udelay(200);

	/* set dram access mode to dmc */
	kbdev_reg_write(kbdev, CTI_DMC_SEL, 0x00000002);

	ret = rtd1619_gpu_bisr(kbdev);
	if (ret)
		dev_warn(dev, "failed on bisr: %d\n", ret);

	pdata->power = 1;
	return 0;
}

static int rtd1619_gpu_power_off(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

	dev_dbg(pdata->dev, "%s\n", __func__);
	kbdev_disable_clocks(kbdev);
	reset_control_assert(pdata->rstc);
	pdata->power = 0;

	return 0;
}

static int rtd1619_gpu_init(struct kbase_device *kbdev)
{
	rtk_gpu_power_on(kbdev);
	kbdev_disable_clocks(kbdev);
	return 0;
}

const struct rtk_gpu_ops rtd1619_gpu_ops = {
	.init = rtd1619_gpu_init,
	.power_on = rtd1619_gpu_power_on,
	.power_off = rtd1619_gpu_power_off,
};
