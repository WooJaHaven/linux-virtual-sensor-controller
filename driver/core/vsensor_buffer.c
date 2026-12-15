// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/spinlock.h>

#include "virtual_sensor.h"

int vsensor_buffer_push(struct vsensor_device *vdev,
			const struct virtual_sensor_sample *sample)
{
	unsigned long flags;
	int ret = 0;

	if (!vdev || !sample)
		return -EINVAL;

	spin_lock_irqsave(&vdev->buffer.lock, flags);

	if (vdev->buffer.count == VSENSOR_BUFFER_CAPACITY) {
		vdev->buffer.tail =
			(vdev->buffer.tail + 1U) % VSENSOR_BUFFER_CAPACITY;
		vdev->buffer.count--;
		vdev->stats.dropped_samples++;
		ret = -ENOSPC;
	}

	vdev->buffer.samples[vdev->buffer.head] = *sample;
	vdev->buffer.head =
		(vdev->buffer.head + 1U) % VSENSOR_BUFFER_CAPACITY;
	vdev->buffer.count++;

	spin_unlock_irqrestore(&vdev->buffer.lock, flags);
	return ret;
}

int vsensor_buffer_pop(struct vsensor_device *vdev,
		       struct virtual_sensor_sample *sample)
{
	unsigned long flags;

	if (!vdev || !sample)
		return -EINVAL;

	spin_lock_irqsave(&vdev->buffer.lock, flags);

	if (vdev->buffer.count == 0U) {
		spin_unlock_irqrestore(&vdev->buffer.lock, flags);
		return -EAGAIN;
	}

	*sample = vdev->buffer.samples[vdev->buffer.tail];
	vdev->buffer.tail =
		(vdev->buffer.tail + 1U) % VSENSOR_BUFFER_CAPACITY;
	vdev->buffer.count--;

	spin_unlock_irqrestore(&vdev->buffer.lock, flags);
	return 0;
}

bool vsensor_buffer_has_data(struct vsensor_device *vdev)
{
	unsigned long flags;
	bool ready;

	if (!vdev)
		return false;

	spin_lock_irqsave(&vdev->buffer.lock, flags);
	ready = vdev->buffer.count != 0U;
	spin_unlock_irqrestore(&vdev->buffer.lock, flags);

	return ready;
}

void vsensor_buffer_reset(struct vsensor_device *vdev)
{
	unsigned long flags;

	if (!vdev)
		return;

	spin_lock_irqsave(&vdev->buffer.lock, flags);
	vdev->buffer.head = 0U;
	vdev->buffer.tail = 0U;
	vdev->buffer.count = 0U;
	spin_unlock_irqrestore(&vdev->buffer.lock, flags);
}
