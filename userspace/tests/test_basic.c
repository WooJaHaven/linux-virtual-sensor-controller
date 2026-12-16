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
		.period_ms = 20U,
		.enabled = 1U,
	};
	struct virtual_sensor_sample sample = {0};
	ssize_t bytes;
	int control_fd;
	int read_fd;
	int failures = 0;

	control_fd = open("/dev/visc0", O_RDWR);
	if (control_fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n",
			strerror(errno));
		return 77;
	}

	/* 从干净状态开始：停止遥测并清空缓冲区 */
	if (ioctl(control_fd, VISC_IOC_RESET) < 0) {
		perror("RESET");
		close(control_fd);
		return 1;
	}

	read_fd = open("/dev/visc0", O_RDONLY);
	if (read_fd < 0) {
		perror("open read fd");
		close(control_fd);
		return 1;
	}

	/* 启动遥测，随后进行阻塞读 */
	if (ioctl(control_fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG");
		close(read_fd);
		close(control_fd);
		return 1;
	}

	bytes = read(read_fd, &sample, sizeof(sample));
	if (bytes != (ssize_t)sizeof(sample)) {
		fprintf(stderr, "read failed: bytes=%zd (%s)\n",
			bytes,
			bytes < 0 ? strerror(errno) : "short read");
		failures++;
	} else {
		unsigned int expected_fault;

		if (sample.sequence == 0) {
			fprintf(stderr, "invalid sequence: 0\n");
			failures++;
		}

		if (sample.timestamp_ns <= 0) {
			fprintf(stderr, "invalid timestamp: %lld\n",
				(long long)sample.timestamp_ns);
			failures++;
		}

		if (sample.temperature_mC < 42000 ||
		    sample.temperature_mC > 46999) {
			fprintf(stderr, "temperature out of range: %d\n",
				sample.temperature_mC);
			failures++;
		}

		if (sample.vibration_mg < 80 ||
		    sample.vibration_mg > 299) {
			fprintf(stderr, "vibration out of range: %d\n",
				sample.vibration_mg);
			failures++;
		}

		expected_fault = sample.vibration_mg > 260 ? 1U : 0U;
		if (sample.status != expected_fault) {
			fprintf(stderr,
				"status mismatch: status=0x%x vibration=%d\n",
				sample.status, sample.vibration_mg);
			failures++;
		}
	}

	ioctl(control_fd, VISC_IOC_RESET);
	close(read_fd);
	close(control_fd);

	if (failures) {
		fprintf(stderr, "basic read: FAIL (%d)\n", failures);
		return 1;
	}

	printf("basic read: PASS sequence=%llu temp=%d vibration=%d status=0x%x\n",
	       (unsigned long long)sample.sequence,
	       sample.temperature_mC,
	       sample.vibration_mg,
	       sample.status);
	return 0;
}
