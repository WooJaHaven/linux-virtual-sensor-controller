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
	struct virtual_sensor_config config = {
		.period_ms = 1U,
		.enabled = 1U,
	};
	int fd = open("/dev/visc0", O_RDWR);

	if (fd < 0) {
		fprintf(stderr, "SKIP: %s\n", strerror(errno));
		return 77;
	}

	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) == 0) {
		fprintf(stderr, "expected invalid period to fail\n");
		close(fd);
		return 1;
	}

	printf("error-path test: PASS errno=%d (%s)\n", errno, strerror(errno));
	close(fd);
	return 0;
}
