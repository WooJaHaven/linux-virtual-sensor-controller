// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"
#include "commands.h"

static int open_device(const char *device, int flags)
{
	int fd = open(device, flags);
	if (fd < 0)
		fprintf(stderr, "open(%s): %s\n", device, strerror(errno));
	return fd;
}

int command_status(const char *device)
{
	struct virtual_sensor_sample sample = {0};
	struct virtual_sensor_stats stats = {0};
	struct virtual_sensor_config config = {0};
	int fd = open_device(device, O_RDONLY);
	if (fd < 0)
		return 1;

	if (ioctl(fd, VISC_IOC_GET_SAMPLE, &sample) < 0 ||
	    ioctl(fd, VISC_IOC_GET_STATS, &stats) < 0 ||
	    ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("ioctl");
		close(fd);
		return 1;
	}

	printf("enabled=%u period_ms=%u sequence=%llu\n",
	       config.enabled, config.period_ms,
	       (unsigned long long)sample.sequence);
	printf("temperature_mC=%d vibration_mg=%d status=0x%x\n",
	       sample.temperature_mC, sample.vibration_mg, sample.status);
	printf("generated=%llu read=%llu dropped=%llu faults=%llu opens=%llu\n",
	       (unsigned long long)stats.samples_generated,
	       (unsigned long long)stats.samples_read,
	       (unsigned long long)stats.dropped_samples,
	       (unsigned long long)stats.fault_events,
	       (unsigned long long)stats.open_count);

	close(fd);
	return 0;
}

static int command_simple(const char *device, unsigned long request)
{
	int fd = open_device(device, O_RDWR);
	if (fd < 0)
		return 1;

	if (ioctl(fd, request) < 0) {
		perror("ioctl");
		close(fd);
		return 1;
	}

	close(fd);
	return 0;
}

int command_start(const char *device) { return command_simple(device, VISC_IOC_START); }
int command_stop(const char *device) { return command_simple(device, VISC_IOC_STOP); }
int command_reset(const char *device) { return command_simple(device, VISC_IOC_RESET); }

int command_set_period(const char *device, unsigned int period_ms)
{
	struct virtual_sensor_config config = {
		.period_ms = period_ms,
		.enabled = 1U,
	};
	int fd = open_device(device, O_RDWR);
	if (fd < 0)
		return 1;

	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("ioctl SET_CONFIG");
		close(fd);
		return 1;
	}

	close(fd);
	return 0;
}

int command_stream(const char *device, unsigned int count)
{
	int fd = open_device(device, O_RDONLY);
	unsigned int i;

	if (fd < 0)
		return 1;

	for (i = 0; i < count; ++i) {
		struct virtual_sensor_sample sample;
		ssize_t n = read(fd, &sample, sizeof(sample));
		if (n != (ssize_t)sizeof(sample)) {
			if (n < 0)
				perror("read");
			else
				fprintf(stderr, "short read: %zd\n", n);
			close(fd);
			return 1;
		}

		printf("#%llu t=%lldns temp=%dmC vibration=%dmg status=0x%x\n",
		       (unsigned long long)sample.sequence,
		       (long long)sample.timestamp_ns,
		       sample.temperature_mC,
		       sample.vibration_mg,
		       sample.status);
	}

	close(fd);
	return 0;
}
