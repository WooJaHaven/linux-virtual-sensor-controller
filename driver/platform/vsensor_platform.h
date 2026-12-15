/* SPDX-License-Identifier: GPL-2.0 */
#ifndef VSENSOR_PLATFORM_H
#define VSENSOR_PLATFORM_H

struct platform_device;

int vsensor_platform_register(void);
void vsensor_platform_unregister(void);

#endif
