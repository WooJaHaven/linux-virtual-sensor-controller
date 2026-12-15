/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef VIRTUAL_SENSOR_UAPI_H
#define VIRTUAL_SENSOR_UAPI_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define VIRTUAL_SENSOR_NAME "virtual_industrial_sensor"
#define VIRTUAL_SENSOR_DEVICE "visc0"

struct virtual_sensor_sample {
	__s64 timestamp_ns;
	__u64 sequence;
	__s32 temperature_mC;
	__s32 vibration_mg;
	__u32 status;
};

struct virtual_sensor_stats {
	__u64 samples_generated;
	__u64 samples_read;
	__u64 dropped_samples;
	__u64 open_count;
	__u64 fault_events;
};

struct virtual_sensor_config {
	__u32 period_ms;
	__u32 enabled;
};

#define VISC_IOC_MAGIC  'V'
#define VISC_IOC_GET_SAMPLE  _IOR(VISC_IOC_MAGIC, 0x01, struct virtual_sensor_sample)
#define VISC_IOC_GET_STATS   _IOR(VISC_IOC_MAGIC, 0x02, struct virtual_sensor_stats)
#define VISC_IOC_GET_CONFIG  _IOR(VISC_IOC_MAGIC, 0x03, struct virtual_sensor_config)
#define VISC_IOC_SET_CONFIG  _IOW(VISC_IOC_MAGIC, 0x04, struct virtual_sensor_config)
#define VISC_IOC_START       _IO(VISC_IOC_MAGIC, 0x05)
#define VISC_IOC_STOP        _IO(VISC_IOC_MAGIC, 0x06)
#define VISC_IOC_RESET       _IO(VISC_IOC_MAGIC, 0x07)

#endif
