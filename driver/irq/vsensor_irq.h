/* SPDX-License-Identifier: GPL-2.0 */
#ifndef VSENSOR_IRQ_H
#define VSENSOR_IRQ_H

struct vsensor_device;

int vsensor_irq_init(struct vsensor_device *vdev);
void vsensor_irq_cleanup(struct vsensor_device *vdev);

#endif
