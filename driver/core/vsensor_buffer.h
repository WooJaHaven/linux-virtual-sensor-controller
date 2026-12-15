/* SPDX-License-Identifier: GPL-2.0 */
#ifndef VSENSOR_BUFFER_H
#define VSENSOR_BUFFER_H

#include "virtual_sensor.h"

int vsensor_buffer_push(struct vsensor_device *vdev,
                        const struct virtual_sensor_sample *sample);
int vsensor_buffer_pop(struct vsensor_device *vdev,
                       struct virtual_sensor_sample *sample);
bool vsensor_buffer_has_data(struct vsensor_device *vdev);
void vsensor_buffer_reset(struct vsensor_device *vdev);

#endif
