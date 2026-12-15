// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>

#include "virtual_sensor.h"
#include "vsensor_irq.h"

/*
 * The virtual sensor has no physical interrupt line.  This interface is
 * intentionally explicit so a real GPIO/IRQ backend can be substituted
 * without changing the driver core.
 */
int vsensor_irq_init(struct vsensor_device *vdev)
{
    if (!vdev)
        return -EINVAL;

    return 0;
}

void vsensor_irq_cleanup(struct vsensor_device *vdev)
{
    (void)vdev;
}
