// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

#define TEST_BAD_IOCTL _IO('V', 0x7f)

static int expect_error(const char *name, long ret, int err, int expected)
{
	if (ret == -1 && err == expected)
		return 0;

	fprintf(stderr,
		"%s: expected ret=-1 errno=%d, got ret=%ld errno=%d (%s)\n",
		name, expected, ret, err, strerror(err));
	return 1;
}

int main(void)
{
	struct virtual_sensor_config original = {0};
	struct virtual_sensor_config config = {0};
	struct virtual_sensor_config current = {0};
	struct virtual_sensor_sample sample = {0};
	ssize_t bytes;
	int fd;
	int nonblock_fd;
	int ret;
	int failures = 0;

	fd = open("/dev/visc0", O_RDWR);
	if (fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n",
			strerror(errno));
		return 77;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &original) < 0) {
		perror("GET_CONFIG");
		close(fd);
		return 1;
	}

	if (ioctl(fd, VISC_IOC_RESET) < 0) {
		perror("RESET");
		close(fd);
		return 1;
	}

	/* 非法周期：低于最小值 */
	config.period_ms = 1U;
	config.enabled = 0U;
	errno = 0;
	ret = ioctl(fd, VISC_IOC_SET_CONFIG, &config);
	failures += expect_error("period below min", ret, errno, EINVAL);

	/* 非法周期：高于最大值 */
	config.period_ms = 10001U;
	errno = 0;
	ret = ioctl(fd, VISC_IOC_SET_CONFIG, &config);
	failures += expect_error("period above max", ret, errno, EINVAL);

	/* 合法下边界 */
	config.period_ms = 20U;
	config.enabled = 0U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG min");
		failures++;
	}

	/* 合法上边界 */
	config.period_ms = 10000U;
	config.enabled = 0U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG max");
		failures++;
	}

	nonblock_fd = open("/dev/visc0", O_RDONLY | O_NONBLOCK);
	if (nonblock_fd < 0) {
		perror("open nonblock fd");
		failures++;
	} else {
		/* 空缓冲区非阻塞读，应返回 EAGAIN */
		errno = 0;
		bytes = read(nonblock_fd, &sample, sizeof(sample));
		failures += expect_error("nonblocking empty read",
					 bytes, errno, EAGAIN);

		/* 缓冲区长度小于一个样本，应返回 EINVAL */
		errno = 0;
		bytes = read(nonblock_fd, &sample, 4);
		failures += expect_error("short read buffer",
					 bytes, errno, EINVAL);

		/* 未知 ioctl，应返回 ENOTTY */
		errno = 0;
		ret = ioctl(nonblock_fd, TEST_BAD_IOCTL);
		failures += expect_error("unknown ioctl", ret, errno, ENOTTY);

		close(nonblock_fd);
	}

	/* 非法写命令，应返回 EINVAL */
	errno = 0;
	bytes = write(fd, "bad", 3);
	failures += expect_error("invalid write command",
				 bytes, errno, EINVAL);

	/* 合法 stop 命令应返回写入长度，并关闭遥测 */
	if (ioctl(fd, VISC_IOC_START) < 0) {
		perror("START before write stop");
		failures++;
	}

	bytes = write(fd, "stop", 4);
	if (bytes != 4) {
		fprintf(stderr, "write stop failed: bytes=%zd (%s)\n",
			bytes, bytes < 0 ? strerror(errno) : "short write");
		failures++;
	} else if (ioctl(fd, VISC_IOC_GET_CONFIG, &current) < 0) {
		perror("GET_CONFIG after write stop");
		failures++;
	} else if (current.enabled != 0U) {
		fprintf(stderr, "telemetry still enabled after write stop\n");
		failures++;
	}

	/* 清理并恢复原始周期，保证遥测关闭 */
	ioctl(fd, VISC_IOC_RESET);

	config.period_ms = original.period_ms;
	config.enabled = 0U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("restore config");
		failures++;
	}

	close(fd);

	if (failures) {
		fprintf(stderr, "error-path test: FAIL (%d)\n", failures);
		return 1;
	}

	printf("error-path test: PASS\n");
	return 0;
}
