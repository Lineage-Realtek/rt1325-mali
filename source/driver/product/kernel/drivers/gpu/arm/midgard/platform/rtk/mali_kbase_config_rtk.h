#ifndef __MALI_KBASE_CONFIG_REALTEK_H
#define __MALI_KBASE_CONFIG_REALTEK_H

#define MALI_REALTEK_PC_SYSFS 0

#include <linux/notifier.h>
#include <linux/ktime.h>
#include <linux/workqueue.h>
#include <mali_kbase_config.h>

struct rtk_gpu_ops {
	int (*init)(struct kbase_device *kbdev);
	void (*exit)(struct kbase_device *kbdev);
	int (*power_on)(struct kbase_device *kbdev);
	int (*power_off)(struct kbase_device *kbdev);
};

struct rtk_gpu_platform_data {
	struct device *dev;
	struct reset_control *rstc;
	struct reset_control *rstc_bist;
	const struct rtk_gpu_ops *ops;

	unsigned int inited;
	unsigned int power;
	unsigned int spm_suspended;
	unsigned int auto_bist;
};

static inline int rtk_gpu_init(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	int ret = 0;

	if (pdata->ops->init)
		ret = pdata->ops->init(kbdev);
	return ret;
}

static inline void rtk_gpu_exit(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;

	if (pdata->ops->exit)
		pdata->ops->exit(kbdev);
	return;
}

static inline int rtk_gpu_power_on(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	int ret = 0;

	if (pdata->ops->power_on)
		ret = pdata->ops->power_on(kbdev);
	return ret;
}

static inline int rtk_gpu_power_off(struct kbase_device *kbdev)
{
	struct rtk_gpu_platform_data *pdata = kbdev->platform_context;
	int ret = 0;

	if (pdata->ops->power_off)
		ret = pdata->ops->power_off(kbdev);
	return ret;
}

static inline struct kbase_device *to_kbase_device(struct device *dev)
{
	return dev_get_drvdata(dev);
}

static inline void kbdev_reg_write(struct kbase_device *kbdev, u32 off, u32 val)
{
	pr_debug("gpu: w: %08x: %08x\n", 0x981d0000 + off, val);
	writel(val, kbdev->reg + off);
}

static inline u32 kbdev_reg_read(struct kbase_device *kbdev, u32 off)
{
	u32 val = readl(kbdev->reg + off);

	pr_debug("gpu: r: %08x: %08x\n", 0x981d0000 + off, val);
	return val;
}

static inline u32 kbdev_reg_read_poll(struct kbase_device *kbdev, u32 off)
{
	u32 val = readl(kbdev->reg + off);
	return val;
}

static inline int kbdev_reg_check_timeout(struct kbase_device *kbdev,
					  unsigned int off, unsigned int mask,
					  unsigned int val, unsigned int timeout_ms)
{
	ktime_t start;
	int ret = 0;
	const char *status;
	s64 delta_us = 0;
	u32 reg;

	start = ktime_get();
	while (true) {
		delta_us = ktime_to_us(ktime_sub(ktime_get(), start));
		reg = kbdev_reg_read_poll(kbdev, off);

		if ((reg & mask) == val) {
			status = "done";
			ret = 0;
			break;
		}

		if (delta_us >= (timeout_ms * 1000)) {
			status = "timeout";
			ret = -EINVAL;
			break;
		}
	}
	pr_debug("gpu: r: %08x: polling %s, takes %lld us [reg=%08x, mask=%08x, val=%08x]\n",
		0x981d0000 + off, status, delta_us, reg, mask, val);
	return ret;
}

static inline void kbdev_enable_clocks(struct kbase_device *kbdev)
{
	int i;

	for (i = 0; i < kbdev->nr_clocks; i++)
		clk_prepare_enable(kbdev->clocks[i]);
}

static inline void kbdev_disable_clocks(struct kbase_device *kbdev)
{
	int i;

	for (i = 0; i < kbdev->nr_clocks; i++)
		clk_disable_unprepare(kbdev->clocks[i]);
}

extern const struct rtk_gpu_ops rtd1619_gpu_ops;
extern const struct rtk_gpu_ops rtd1319_gpu_ops;
extern const struct rtk_gpu_ops rtd1619b_gpu_ops;

#endif
