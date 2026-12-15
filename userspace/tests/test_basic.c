// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

int main(void)
{
	struct virtual_sensor_sample sample;
	int fd = open("/dev/visc0", O_RDONLY);

	if (fd < 0) {
		fprintf(stderr, "SKIP: %s\n", strerror(errno));
		return 77;
	}

	if (read(fd, &sample, sizeof(sample)) != (ssize_t)sizeof(sample)) {
		perror("read");
		close(fd);
		return 1;
	}

	printf("basic read: PASS sequence=%llu temp=%d vibration=%d\n",
	       (unsigned long long)sample.sequence,
	       sample.temperature_mC,
	       sample.vibration_mg);

	close(fd);
	return 0;
}
