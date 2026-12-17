// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

int main(void)
{
	struct virtual_sensor_config config = {0};
	struct virtual_sensor_sample sample;
	struct pollfd pfd = { .fd = -1, .events = POLLIN };

	int control_fd;
	int poll_fd;
	int failures = 0;
	int ret;

	control_fd = open("/dev/visc0", O_RDWR);
	if (control_fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n",
			strerror(errno));
		return 77;
	}

	/* 停止遥测并清空缓冲区 */
	if (ioctl(control_fd, VISC_IOC_RESET) < 0) {
		perror("RESET");
		close(control_fd);
		return 1;
	}

	poll_fd = open("/dev/visc0", O_RDONLY | O_NONBLOCK);
	if (poll_fd < 0) {
		perror("open poll fd");
		close(control_fd);
		return 1;
	}

	pfd.fd = poll_fd;

	/* 场景 1：没有数据时必须超时 */
	ret = poll(&pfd, 1, 200);
	if (ret < 0) {
		perror("poll timeout case");
		failures++;
	} else if (ret != 0) {
		fprintf(stderr,
			"poll should time out, got ret=%d revents=0x%x\n",
			ret, pfd.revents);
		failures++;
	}

	/* 场景 2：启动遥测后必须返回 POLLIN */
	config.period_ms = 50U;
	config.enabled = 1U;

	if (ioctl(control_fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG");
		failures++;
	} else {
		pfd.revents = 0;

		ret = poll(&pfd, 1, 2000);
		if (ret < 0) {
			perror("poll data case");
			failures++;
		} else if (ret == 0) {
			fprintf(stderr, "poll timed out waiting for telemetry\n");
			failures++;
		} else if (!(pfd.revents & POLLIN)) {
			fprintf(stderr,
				"poll returned without POLLIN: revents=0x%x\n",
				pfd.revents);
			failures++;
		} else {
			ssize_t bytes;

			bytes = read(poll_fd, &sample, sizeof(sample));
			if (bytes != (ssize_t)sizeof(sample)) {
				fprintf(stderr,
					"nonblocking read failed: bytes=%zd (%s)\n",
					bytes,
					bytes < 0 ? strerror(errno) : "short read");
				failures++;
			}
		}
	}

	ioctl(control_fd, VISC_IOC_RESET);

	close(poll_fd);
	close(control_fd);

	if (failures) {
		fprintf(stderr, "poll test: FAIL (%d)\n", failures);
		return 1;
	}

	printf("poll test: PASS\n");
	return 0;
}
