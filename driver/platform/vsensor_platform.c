// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/platform_device.h>

#include "vsensor_platform.h"

int vsensor_platform_register(void)
{
    /*
     * Device-tree based deployments bind the platform_driver directly.
     * This helper remains available for a future non-DT virtual backend.
     */
    return 0;
}

void vsensor_platform_unregister(void)
{
}
