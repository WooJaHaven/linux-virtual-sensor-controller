// SPDX-License-Identifier: GPL-2.0
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/sysfs.h>
#include <linux/version.h>

#include "virtual_sensor.h"

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0)
#define sysfs_emit(buf, fmt, ...) \
	scnprintf((buf), PAGE_SIZE, fmt, ##__VA_ARGS__)
#endif

static ssize_t enabled_show(struct device *dev,
			    struct device_attribute *attr, char *buf)
{
	struct vsensor_device *vdev = dev_get_drvdata(dev);
	bool enabled;

	(void)attr;
	if (!vdev)
		return -ENODEV;

	mutex_lock(&vdev->state_lock);
	enabled = vdev->enabled;
	mutex_unlock(&vdev->state_lock);

	return sysfs_emit(buf, "%u\n", enabled ? 1U : 0U);
}

static ssize_t enabled_store(struct device *dev,
			     struct device_attribute *attr,
			     const char *buf, size_t count)
{
	struct vsensor_device *vdev = dev_get_drvdata(dev);
	bool value;
	int ret;

	(void)attr;
	if (!vdev)
		return -ENODEV;
	if (READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	ret = kstrtobool(buf, &value);
	if (ret)
		return ret;

	if (value)
		vsensor_telemetry_start(vdev);
	else
		vsensor_telemetry_stop(vdev);

	return count;
}

static ssize_t period_ms_show(struct device *dev,
			      struct device_attribute *attr, char *buf)
{
	struct vsensor_device *vdev = dev_get_drvdata(dev);
	u32 period;

	(void)attr;
	if (!vdev)
		return -ENODEV;

	mutex_lock(&vdev->state_lock);
	period = vdev->period_ms;
	mutex_unlock(&vdev->state_lock);

	return sysfs_emit(buf, "%u\n", period);
}

static ssize_t period_ms_store(struct device *dev,
			       struct device_attribute *attr,
			       const char *buf, size_t count)
{
	struct vsensor_device *vdev = dev_get_drvdata(dev);
	unsigned int period;
	int ret;

	(void)attr;
	if (!vdev)
		return -ENODEV;
	if (READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	ret = kstrtouint(buf, 10, &period);
	if (ret)
		return ret;

	if (period < VSENSOR_MIN_PERIOD_MS ||
	    period > VSENSOR_MAX_PERIOD_MS)
		return -EINVAL;

	vsensor_telemetry_set_period(vdev, period);

	return count;
}

static ssize_t sequence_show(struct device *dev,
			     struct device_attribute *attr, char *buf)
{
	struct vsensor_device *vdev = dev_get_drvdata(dev);
	u64 sequence;

	(void)attr;
	if (!vdev)
		return -ENODEV;

	mutex_lock(&vdev->state_lock);
	sequence = vdev->sequence;
	mutex_unlock(&vdev->state_lock);

	return sysfs_emit(buf, "%llu\n", sequence);
}

static DEVICE_ATTR_RW(enabled);
static DEVICE_ATTR_RW(period_ms);
static DEVICE_ATTR_RO(sequence);

static struct attribute *vsensor_attrs[] = {
	&dev_attr_enabled.attr,
	&dev_attr_period_ms.attr,
	&dev_attr_sequence.attr,
	NULL,
};

static const struct attribute_group vsensor_attr_group = {
	.attrs = vsensor_attrs,
};

int vsensor_sysfs_init(struct vsensor_device *vdev)
{
	if (!vdev || !vdev->char_dev)
		return -EINVAL;

	return sysfs_create_group(&vdev->char_dev->kobj, &vsensor_attr_group);
}

void vsensor_sysfs_cleanup(struct vsensor_device *vdev)
{
	if (vdev && vdev->char_dev)
		sysfs_remove_group(&vdev->char_dev->kobj, &vsensor_attr_group);
}
