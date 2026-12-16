// SPDX-License-Identifier: GPL-2.0
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/errno.h>

#include "virtual_sensor.h"

static int vsensor_debug_show(struct seq_file *m, void *unused)
{
	struct vsensor_device *vdev = m->private;
	struct virtual_sensor_stats stats;
	struct virtual_sensor_sample latest;
	u32 period;
	bool enabled;

	(void)unused;
	if (!vdev || READ_ONCE(vdev->disconnecting))
		return -ENODEV;


	mutex_lock(&vdev->state_lock);
	stats = vdev->stats;
	latest = vdev->latest;
	period = vdev->period_ms;
	enabled = vdev->enabled;
	mutex_unlock(&vdev->state_lock);

	seq_printf(m, "enabled=%u\n", enabled ? 1U : 0U);
	seq_printf(m, "period_ms=%u\n", period);
	seq_printf(m, "sequence=%llu\n", latest.sequence);
	seq_printf(m, "temperature_mC=%d\n", latest.temperature_mC);
	seq_printf(m, "vibration_mg=%d\n", latest.vibration_mg);
	seq_printf(m, "status=0x%x\n", latest.status);
	seq_printf(m, "samples_generated=%llu\n", stats.samples_generated);
	seq_printf(m, "samples_read=%llu\n", stats.samples_read);
	seq_printf(m, "dropped_samples=%llu\n", stats.dropped_samples);
	seq_printf(m, "fault_events=%llu\n", stats.fault_events);

	return 0;
}
static int vsensor_debug_open(struct inode *inode, struct file *file)
{
	struct vsensor_device *vdev = inode->i_private;
	int ret;

	if (!vdev || READ_ONCE(vdev->disconnecting) ||
	    !vsensor_device_try_get(vdev))
		return -ENODEV;

	ret = single_open(file, vsensor_debug_show, vdev);
	if (ret)
		vsensor_device_put(vdev);

	return ret;
}



static int vsensor_debug_release(struct inode *inode, struct file *file)
{
	struct seq_file *m = file->private_data;
	struct vsensor_device *vdev = m ? m->private : NULL;
	int ret;

	ret = single_release(inode, file);
	vsensor_device_put(vdev);
	return ret;
}


static const struct file_operations vsensor_debug_fops = {
	.owner = THIS_MODULE,
	.open = vsensor_debug_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = vsensor_debug_release,

};


int vsensor_debugfs_init(struct vsensor_device *vdev)
{
	if (!vdev)
		return -EINVAL;

	vdev->debugfs_dir = debugfs_create_dir("virtual_sensor", NULL);
	if (IS_ERR_OR_NULL(vdev->debugfs_dir)) {
		dev_warn(vdev->dev,
			 "debugfs unavailable; continuing without diagnostics\n");
		vdev->debugfs_dir = NULL;
		return 0;
	}

	debugfs_create_file("status", 0444, vdev->debugfs_dir,
			    vdev, &vsensor_debug_fops);
	return 0;
}

void vsensor_debugfs_cleanup(struct vsensor_device *vdev)
{
	if (!vdev || !vdev->debugfs_dir)
		return;

	debugfs_remove_recursive(vdev->debugfs_dir);
	vdev->debugfs_dir = NULL;
}
