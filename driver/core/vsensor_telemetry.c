// SPDX-License-Identifier: GPL-2.0
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/random.h>
#include <linux/errno.h>
#include "virtual_sensor.h"

void vsensor_telemetry_work(struct work_struct *work)
{
	struct delayed_work *dwork = to_delayed_work(work);
	struct vsensor_device *vdev =
		container_of(dwork, struct vsensor_device, telemetry_work);
	struct virtual_sensor_sample sample;
	u32 random_value;
	bool enabled;
	u32 period;
	int ret;

	mutex_lock(&vdev->state_lock);
	enabled = vdev->enabled;
	period = vdev->period_ms;

	if (!enabled) {
		mutex_unlock(&vdev->state_lock);
		return;
	}

	vdev->sequence++;
	sample.timestamp_ns = ktime_get_ns();
	sample.sequence = vdev->sequence;

	get_random_bytes(&random_value, sizeof(random_value));
	sample.temperature_mC = 42000 + (s32)(random_value % 5000U);
	get_random_bytes(&random_value, sizeof(random_value));
	sample.vibration_mg = 80 + (s32)(random_value % 220U);
	sample.status = 0U;

	if (sample.vibration_mg > 260)
		sample.status |= 0x1U;

	vdev->latest = sample;
	vdev->stats.samples_generated++;
	if (sample.status & 0x1U)
		vdev->stats.fault_events++;

	mutex_unlock(&vdev->state_lock);

	ret = vsensor_buffer_push(vdev, &sample);
	if (ret == -ENOSPC) {
		mutex_lock(&vdev->state_lock);
		vdev->stats.dropped_samples++;
		mutex_unlock(&vdev->state_lock);

		dev_warn_ratelimited(vdev->dev,
				     "sample buffer full; oldest sample dropped\n");
	} else if (ret) {
		dev_err_ratelimited(vdev->dev,
				    "failed to queue sample: %d\n", ret);
	}

	wake_up_interruptible(&vdev->read_queue);

	mutex_lock(&vdev->state_lock);
	if (vdev->enabled)
		schedule_delayed_work(&vdev->telemetry_work,
				      msecs_to_jiffies(period));
	mutex_unlock(&vdev->state_lock);
}

void vsensor_telemetry_start(struct vsensor_device *vdev)
{
	if (!vdev)
		return;

	mutex_lock(&vdev->state_lock);
	if (READ_ONCE(vdev->disconnecting) || vdev->enabled) {
		mutex_unlock(&vdev->state_lock);
		return;
	}

	vdev->enabled = true;
	schedule_delayed_work(&vdev->telemetry_work, 0);
	mutex_unlock(&vdev->state_lock);
}

void vsensor_telemetry_set_period(struct vsensor_device *vdev, u32 period_ms)
{
	if (!vdev)
		return;

	mutex_lock(&vdev->state_lock);
	if (!READ_ONCE(vdev->disconnecting)) {
		vdev->period_ms = period_ms;
		if (vdev->enabled)
			mod_delayed_work(system_wq, &vdev->telemetry_work,
					 msecs_to_jiffies(period_ms));
	}
	mutex_unlock(&vdev->state_lock);
}


void vsensor_telemetry_stop(struct vsensor_device *vdev)
{
	if (!vdev)
		return;

	mutex_lock(&vdev->state_lock);
	vdev->enabled = false;
	mutex_unlock(&vdev->state_lock);

	cancel_delayed_work_sync(&vdev->telemetry_work);
}

void vsensor_telemetry_reset(struct vsensor_device *vdev)
{
	if (!vdev)
		return;

	vsensor_telemetry_stop(vdev);

	mutex_lock(&vdev->state_lock);
	vdev->sequence = 0;
	vdev->latest.timestamp_ns = 0;
	vdev->latest.sequence = 0;
	vdev->latest.temperature_mC = 0;
	vdev->latest.vibration_mg = 0;
	vdev->latest.status = 0;
	vdev->stats.samples_generated = 0;
	vdev->stats.samples_read = 0;
	vdev->stats.dropped_samples = 0;
	vdev->stats.fault_events = 0;
	mutex_unlock(&vdev->state_lock);

	vsensor_buffer_reset(vdev);
}
