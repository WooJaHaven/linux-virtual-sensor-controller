// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

int main(void)
{
	struct virtual_sensor_config config = {0};
	struct virtual_sensor_stats stats = {0};
	int fd = open("/dev/visc0", O_RDWR);

	if (fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n", strerror(errno));
		return 77;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG");
		close(fd);
		return 1;
	}

	if (ioctl(fd, VISC_IOC_GET_STATS, &stats) < 0) {
		perror("GET_STATS");
		close(fd);
		return 1;
	}

	printf("ABI test: PASS\n");
	printf("period_ms=%u enabled=%u generated=%llu\n",
	       config.period_ms, config.enabled,
	       (unsigned long long)stats.samples_generated);

	close(fd);
	return 0;
}
