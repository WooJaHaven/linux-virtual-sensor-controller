// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#include "virtual_sensor.h"

static long vsensor_unlocked_ioctl(struct file *file,
				   unsigned int cmd, unsigned long arg)
{
	struct vsensor_device *vdev = file->private_data;
	struct virtual_sensor_sample sample;
	struct virtual_sensor_stats stats;
	struct virtual_sensor_config config;

	if (!vdev)
		return -ENODEV;
	if (READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	switch (cmd) {
	case VISC_IOC_GET_SAMPLE:
		mutex_lock(&vdev->state_lock);
		sample = vdev->latest;
		mutex_unlock(&vdev->state_lock);
		if (copy_to_user((void __user *)arg, &sample, sizeof(sample)))
			return -EFAULT;
		return 0;

	case VISC_IOC_GET_STATS:
		mutex_lock(&vdev->state_lock);
		stats = vdev->stats;
		mutex_unlock(&vdev->state_lock);
		if (copy_to_user((void __user *)arg, &stats, sizeof(stats)))
			return -EFAULT;
		return 0;

	case VISC_IOC_GET_CONFIG:
		mutex_lock(&vdev->state_lock);
		config.period_ms = vdev->period_ms;
		config.enabled = vdev->enabled ? 1U : 0U;
		mutex_unlock(&vdev->state_lock);
		if (copy_to_user((void __user *)arg, &config, sizeof(config)))
			return -EFAULT;
		return 0;

	case VISC_IOC_SET_CONFIG:
		if (copy_from_user(&config, (void __user *)arg, sizeof(config)))
			return -EFAULT;
		if (config.period_ms < VSENSOR_MIN_PERIOD_MS ||
		    config.period_ms > VSENSOR_MAX_PERIOD_MS)
			return -EINVAL;
		mutex_lock(&vdev->state_lock);
		vdev->period_ms = config.period_ms;
		mutex_unlock(&vdev->state_lock);
		if (config.enabled)
			vsensor_telemetry_start(vdev);
		else
			vsensor_telemetry_stop(vdev);
		return 0;

	case VISC_IOC_START:
		vsensor_telemetry_start(vdev);
		return 0;

	case VISC_IOC_STOP:
		vsensor_telemetry_stop(vdev);
		return 0;

	case VISC_IOC_RESET:
		vsensor_telemetry_reset(vdev);
		return 0;

	default:
		return -ENOTTY;
	}
}

int vsensor_ioctl_init(struct vsensor_device *vdev)
{
	(void)vdev;
	return 0;
}

void vsensor_ioctl_cleanup(struct vsensor_device *vdev)
{
	(void)vdev;
}

long vsensor_ioctl_dispatch(struct file *file,
			    unsigned int cmd, unsigned long arg)
{
	return vsensor_unlocked_ioctl(file, cmd, arg);
}
