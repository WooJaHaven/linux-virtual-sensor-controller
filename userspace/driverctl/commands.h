/* SPDX-License-Identifier: MIT */
#ifndef DRIVERCTL_COMMANDS_H
#define DRIVERCTL_COMMANDS_H

int command_status(const char *device);
int command_start(const char *device);
int command_stop(const char *device);
int command_reset(const char *device);
int command_set_period(const char *device, unsigned int period_ms);
int command_stream(const char *device, unsigned int count);

#endif
