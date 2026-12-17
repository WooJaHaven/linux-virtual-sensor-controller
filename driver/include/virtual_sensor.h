/* SPDX-License-Identifier: GPL-2.0 */
#ifndef VIRTUAL_SENSOR_H
#define VIRTUAL_SENSOR_H

#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/compiler.h>
#include <linux/kref.h>
#include <linux/version.h>

#include "virtual_sensor_uapi.h"

long vsensor_ioctl_dispatch(struct file *file, unsigned int cmd,
			    unsigned long arg);

#define VSENSOR_BUFFER_CAPACITY 64U
#define VSENSOR_DEFAULT_PERIOD_MS 250U
#define VSENSOR_MIN_PERIOD_MS 20U
#define VSENSOR_MAX_PERIOD_MS 10000U

struct vsensor_buffer {
	struct virtual_sensor_sample samples[VSENSOR_BUFFER_CAPACITY];
	unsigned int head;
	unsigned int tail;
	unsigned int count;
	spinlock_t lock;
};

struct vsensor_device {
	struct device *dev;
	struct cdev cdev;
	dev_t devt;
	struct class *class;
	struct device *char_dev;

	struct mutex state_lock;
	struct vsensor_buffer buffer;
	wait_queue_head_t read_queue;

	struct kref refcount;
	bool disconnecting;

	struct delayed_work telemetry_work;
	bool enabled;
	u32 period_ms;
	u64 sequence;
	struct virtual_sensor_sample latest;
	struct virtual_sensor_stats stats;

	struct dentry *debugfs_dir;
	struct proc_dir_entry *proc_entry;
};

bool vsensor_device_try_get(struct vsensor_device *vdev);
void vsensor_device_put(struct vsensor_device *vdev);

int vsensor_buffer_push(struct vsensor_device *vdev,
			const struct virtual_sensor_sample *sample);
int vsensor_buffer_pop(struct vsensor_device *vdev,
		       struct virtual_sensor_sample *sample);
bool vsensor_buffer_has_data(struct vsensor_device *vdev);
void vsensor_buffer_reset(struct vsensor_device *vdev);

int vsensor_ioctl_init(struct vsensor_device *vdev);
void vsensor_ioctl_cleanup(struct vsensor_device *vdev);

int vsensor_sysfs_init(struct vsensor_device *vdev);
void vsensor_sysfs_cleanup(struct vsensor_device *vdev);

int vsensor_debugfs_init(struct vsensor_device *vdev);
void vsensor_debugfs_cleanup(struct vsensor_device *vdev);

void vsensor_telemetry_work(struct work_struct *work);
void vsensor_telemetry_start(struct vsensor_device *vdev);
void vsensor_telemetry_set_period(struct vsensor_device *vdev, u32 period_ms);
void vsensor_telemetry_stop(struct vsensor_device *vdev);
void vsensor_telemetry_reset(struct vsensor_device *vdev);

#endif
