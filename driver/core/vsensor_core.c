// SPDX-License-Identifier: GPL-2.0
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/proc_fs.h>
#include <linux/property.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/version.h>

#include "virtual_sensor.h"

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 16, 0)
#define VSENSOR_POLL_T __poll_t
#define VSENSOR_POLL_READY (EPOLLIN | EPOLLRDNORM)
#define VSENSOR_POLL_ERROR (EPOLLERR | EPOLLHUP)
#else
#define VSENSOR_POLL_T unsigned int
#define VSENSOR_POLL_READY (POLLIN | POLLRDNORM)
#define VSENSOR_POLL_ERROR (POLLERR | POLLHUP)
#endif

#define VSENSOR_DRIVER_VERSION "1.0.0"

static struct class *vsensor_class;
static struct platform_device *vsensor_fallback_pdev;

static void vsensor_device_release(struct kref *ref)
{
	struct vsensor_device *vdev =
		container_of(ref, struct vsensor_device, refcount);

	kfree(vdev);
}

bool vsensor_device_try_get(struct vsensor_device *vdev)
{
	return vdev && kref_get_unless_zero(&vdev->refcount);
}

void vsensor_device_put(struct vsensor_device *vdev)
{
	if (vdev)
		kref_put(&vdev->refcount, vsensor_device_release);
}

static ssize_t vsensor_read(struct file *file, char __user *buf,
			    size_t count, loff_t *ppos)
{
	struct vsensor_device *vdev = file->private_data;
	struct virtual_sensor_sample sample;
	int ret;

	if (!vdev)
		return -ENODEV;

	if (READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	if (count < sizeof(sample))
		return -EINVAL;

	if (file->f_flags & O_NONBLOCK) {
		ret = vsensor_buffer_pop(vdev, &sample);
	} else {
		for (;;) {
			if (READ_ONCE(vdev->disconnecting))
				return -ENODEV;

			ret = vsensor_buffer_pop(vdev, &sample);
			if (ret != -EAGAIN)
				break;

			ret = wait_event_interruptible(
				vdev->read_queue,
				READ_ONCE(vdev->disconnecting) ||
				vsensor_buffer_has_data(vdev));
			if (ret)
				return ret;
		}
	}

	if (ret)
		return ret;

	if (copy_to_user(buf, &sample, sizeof(sample)))
		return -EFAULT;

	mutex_lock(&vdev->state_lock);
	vdev->stats.samples_read++;
	mutex_unlock(&vdev->state_lock);

	*ppos += sizeof(sample);
	return sizeof(sample);
}

static ssize_t vsensor_write(struct file *file, const char __user *buf,
			     size_t count, loff_t *ppos)
{
	struct vsensor_device *vdev = file->private_data;
	char command[32];

	(void)ppos;
	if (!vdev)
		return -ENODEV;

	if (READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	if (count == 0U || count >= sizeof(command))
		return -EINVAL;

	if (copy_from_user(command, buf, count))
		return -EFAULT;
	command[count] = '\0';

	if (sysfs_streq(command, "start")) {
		vsensor_telemetry_start(vdev);
		return count;
	}

	if (sysfs_streq(command, "stop")) {
		vsensor_telemetry_stop(vdev);
		return count;
	}

	if (sysfs_streq(command, "reset")) {
		vsensor_telemetry_reset(vdev);
		return count;
	}

	return -EINVAL;
}

static VSENSOR_POLL_T vsensor_poll(struct file *file, poll_table *wait)
{
	struct vsensor_device *vdev = file->private_data;

	if (!vdev)
		return VSENSOR_POLL_ERROR;

	if (READ_ONCE(vdev->disconnecting))
		return VSENSOR_POLL_ERROR;

	poll_wait(file, &vdev->read_queue, wait);

	if (vsensor_buffer_has_data(vdev))
		return VSENSOR_POLL_READY;

	return 0;
}

static int vsensor_open(struct inode *inode, struct file *file)
{
	struct vsensor_device *vdev =
		container_of(inode->i_cdev, struct vsensor_device, cdev);
	int ret;

	if (READ_ONCE(vdev->disconnecting) ||
	    !vsensor_device_try_get(vdev))
		return -ENODEV;

	file->private_data = vdev;

	mutex_lock(&vdev->state_lock);
	vdev->stats.open_count++;
	mutex_unlock(&vdev->state_lock);

	ret = nonseekable_open(inode, file);
	if (ret) {
		file->private_data = NULL;
		vsensor_device_put(vdev);
	}

	return ret;
}

static int vsensor_release(struct inode *inode, struct file *file)
{
	struct vsensor_device *vdev = file->private_data;

	(void)inode;
	file->private_data = NULL;
	vsensor_device_put(vdev);
	return 0;
}

static const struct file_operations vsensor_fops = {
	.owner = THIS_MODULE,
	.open = vsensor_open,
	.release = vsensor_release,
	.read = vsensor_read,
	.write = vsensor_write,
	.poll = vsensor_poll,
	.unlocked_ioctl = vsensor_ioctl_dispatch,
	.llseek = noop_llseek,
};

static int vsensor_proc_show(struct seq_file *m, void *unused)
{
	struct vsensor_device *vdev = m->private;
	struct virtual_sensor_stats stats;
	struct virtual_sensor_sample latest;
	bool enabled;
	u32 period;

	(void)unused;
	if (!vdev || READ_ONCE(vdev->disconnecting))
		return -ENODEV;

	mutex_lock(&vdev->state_lock);
	stats = vdev->stats;
	latest = vdev->latest;
	enabled = vdev->enabled;
	period = vdev->period_ms;
	mutex_unlock(&vdev->state_lock);

	seq_puts(m, "driver=virtual-industrial-sensor\n");
	seq_printf(m, "version=%s\n", VSENSOR_DRIVER_VERSION);
	seq_printf(m, "enabled=%u\n", enabled ? 1U : 0U);
	seq_printf(m, "period_ms=%u\n", period);
	seq_printf(m, "sequence=%llu\n", latest.sequence);
	seq_printf(m, "temperature_mC=%d\n", latest.temperature_mC);
	seq_printf(m, "vibration_mg=%d\n", latest.vibration_mg);
	seq_printf(m, "status=0x%x\n", latest.status);
	seq_printf(m, "samples_generated=%llu\n", stats.samples_generated);
	seq_printf(m, "samples_read=%llu\n", stats.samples_read);
	seq_printf(m, "dropped_samples=%llu\n", stats.dropped_samples);
	seq_printf(m, "open_count=%llu\n", stats.open_count);
	seq_printf(m, "fault_events=%llu\n", stats.fault_events);
	return 0;
}

static int vsensor_proc_open(struct inode *inode, struct file *file)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 17, 0)
	struct vsensor_device *vdev = pde_data(inode);
#else
	struct vsensor_device *vdev = PDE_DATA(inode);
#endif
	int ret;

	if (!vdev || READ_ONCE(vdev->disconnecting) ||
	    !vsensor_device_try_get(vdev))
		return -ENODEV;

	ret = single_open(file, vsensor_proc_show, vdev);
	if (ret)
		vsensor_device_put(vdev);

	return ret;
}

static int vsensor_proc_release(struct inode *inode, struct file *file)
{
	struct seq_file *m = file->private_data;
	struct vsensor_device *vdev = m ? m->private : NULL;
	int ret;

	ret = single_release(inode, file);
	vsensor_device_put(vdev);
	return ret;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops vsensor_proc_ops = {
	.proc_open = vsensor_proc_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = vsensor_proc_release,
};
#else
static const struct file_operations vsensor_proc_fops = {
	.owner = THIS_MODULE,
	.open = vsensor_proc_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = vsensor_proc_release,
};
#endif

static int vsensor_chrdev_register(struct vsensor_device *vdev)
{
	int ret;

	ret = alloc_chrdev_region(&vdev->devt, 0, 1, VIRTUAL_SENSOR_NAME);
	if (ret)
		return ret;

	cdev_init(&vdev->cdev, &vsensor_fops);
	vdev->cdev.owner = THIS_MODULE;

	ret = cdev_add(&vdev->cdev, vdev->devt, 1);
	if (ret)
		goto err_unregister;

	vdev->class = vsensor_class;
	vdev->char_dev = device_create(vsensor_class, vdev->dev,
				       vdev->devt, vdev,
				       VIRTUAL_SENSOR_DEVICE);
	if (IS_ERR(vdev->char_dev)) {
		ret = PTR_ERR(vdev->char_dev);
		vdev->char_dev = NULL;
		goto err_cdev;
	}

	ret = vsensor_sysfs_init(vdev);
	if (ret)
		goto err_device;

	ret = vsensor_debugfs_init(vdev);
	if (ret)
		goto err_sysfs;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
	vdev->proc_entry = proc_create_data("virtual_sensor", 0444, NULL,
					    &vsensor_proc_ops, vdev);
#else
	vdev->proc_entry = proc_create_data("virtual_sensor", 0444, NULL,
					    &vsensor_proc_fops, vdev);
#endif

	if (!vdev->proc_entry) {
		ret = -ENOMEM;
		goto err_debugfs;
	}

	return 0;

err_debugfs:
	vsensor_debugfs_cleanup(vdev);
err_sysfs:
	vsensor_sysfs_cleanup(vdev);
err_device:
	device_destroy(vsensor_class, vdev->devt);
	vdev->char_dev = NULL;
err_cdev:
	cdev_del(&vdev->cdev);
err_unregister:
	unregister_chrdev_region(vdev->devt, 1);
	return ret;
}

static void vsensor_chrdev_unregister(struct vsensor_device *vdev)
{
	if (!vdev)
		return;

	if (vdev->proc_entry) {
		proc_remove(vdev->proc_entry);
		vdev->proc_entry = NULL;
	}

	vsensor_debugfs_cleanup(vdev);
	vsensor_sysfs_cleanup(vdev);

	if (vdev->char_dev) {
		device_destroy(vsensor_class, vdev->devt);
		vdev->char_dev = NULL;
	}

	cdev_del(&vdev->cdev);
	unregister_chrdev_region(vdev->devt, 1);
}

static int vsensor_probe(struct platform_device *pdev)
{
	struct vsensor_device *vdev;
	u32 period = VSENSOR_DEFAULT_PERIOD_MS;
	int ret;

	vdev = kzalloc(sizeof(*vdev), GFP_KERNEL);
	if (!vdev)
		return -ENOMEM;

	kref_init(&vdev->refcount);
	vdev->dev = &pdev->dev;
	mutex_init(&vdev->state_lock);
	spin_lock_init(&vdev->buffer.lock);
	init_waitqueue_head(&vdev->read_queue);
	INIT_DELAYED_WORK(&vdev->telemetry_work, vsensor_telemetry_work);
	vdev->period_ms = VSENSOR_DEFAULT_PERIOD_MS;
	vdev->enabled = false;

	if (!device_property_read_u32(&pdev->dev, "sample-period-ms", &period) &&
	    period >= VSENSOR_MIN_PERIOD_MS &&
	    period <= VSENSOR_MAX_PERIOD_MS)
		vdev->period_ms = period;

	platform_set_drvdata(pdev, vdev);

	ret = vsensor_chrdev_register(vdev);
	if (ret) {
		platform_set_drvdata(pdev, NULL);
		vsensor_device_put(vdev);
		return ret;
	}

	dev_info(&pdev->dev, "virtual industrial sensor probed\n");
	return 0;
}

static int vsensor_teardown(struct platform_device *pdev)
{
	struct vsensor_device *vdev = platform_get_drvdata(pdev);

	if (!vdev)
		return 0;

	mutex_lock(&vdev->state_lock);
	WRITE_ONCE(vdev->disconnecting, true);
	mutex_unlock(&vdev->state_lock);

	vsensor_telemetry_stop(vdev);
	wake_up_interruptible_all(&vdev->read_queue);

	vsensor_chrdev_unregister(vdev);

	platform_set_drvdata(pdev, NULL);
	vsensor_device_put(vdev);

	dev_info(&pdev->dev, "virtual industrial sensor removed\n");
	return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void vsensor_remove(struct platform_device *pdev)
{
	vsensor_teardown(pdev);
}
#else
static int vsensor_remove(struct platform_device *pdev)
{
	return vsensor_teardown(pdev);
}
#endif

static const struct of_device_id vsensor_of_match[] = {
	{ .compatible = "portfolio,virtual-industrial-sensor" },
	{ }
};
MODULE_DEVICE_TABLE(of, vsensor_of_match);

static struct platform_driver vsensor_driver = {
	.probe = vsensor_probe,
	.remove = vsensor_remove,
	.driver = {
		.name = VIRTUAL_SENSOR_NAME,
		.of_match_table = vsensor_of_match,
	},
};

static int __init vsensor_init(void)
{
	int ret;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
	vsensor_class = class_create(VIRTUAL_SENSOR_NAME);
#else
	vsensor_class = class_create(THIS_MODULE, VIRTUAL_SENSOR_NAME);
#endif

	if (IS_ERR(vsensor_class))
		return PTR_ERR(vsensor_class);

	ret = platform_driver_register(&vsensor_driver);
	if (ret) {
		class_destroy(vsensor_class);
		vsensor_class = NULL;
		return ret;
	}

	/*
	 * On x86 virtual machines without a populated Device Tree, create a
	 * fallback platform device so the probe path can be exercised.
	 */
	if (!of_have_populated_dt()) {
		vsensor_fallback_pdev =
			platform_device_register_simple(
				VIRTUAL_SENSOR_NAME,
				PLATFORM_DEVID_NONE,
				NULL,
				0);

		if (IS_ERR(vsensor_fallback_pdev)) {
			ret = PTR_ERR(vsensor_fallback_pdev);
			vsensor_fallback_pdev = NULL;

			platform_driver_unregister(&vsensor_driver);
			class_destroy(vsensor_class);
			vsensor_class = NULL;

			return ret;
		}
	}

	return 0;
}

static void __exit vsensor_exit(void)
{
	if (vsensor_fallback_pdev) {
		platform_device_unregister(vsensor_fallback_pdev);
		vsensor_fallback_pdev = NULL;
	}

	platform_driver_unregister(&vsensor_driver);

	if (vsensor_class) {
		class_destroy(vsensor_class);
		vsensor_class = NULL;
	}
}

module_init(vsensor_init);
module_exit(vsensor_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Embedded System Software Portfolio");
MODULE_DESCRIPTION("Virtual industrial sensor controller platform/character driver");
MODULE_VERSION(VSENSOR_DRIVER_VERSION);
