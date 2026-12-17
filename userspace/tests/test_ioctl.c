// SPDX-License-Identifier: MIT
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

#define CHECK(cond, msg) do { \
	if (!(cond)) { \
		fprintf(stderr, "FAIL: %s\n", msg); \
		failures++; \
	} \
} while (0)

static int wait_for_sample_after(int fd, unsigned long long previous)
{
	struct virtual_sensor_sample sample;
	struct timespec delay = { .tv_sec = 0, .tv_nsec = 10000000L };
	int i;

	for (i = 0; i < 200; ++i) {
		if (ioctl(fd, VISC_IOC_GET_SAMPLE, &sample) < 0)
			return -1;

		if ((unsigned long long)sample.sequence > previous)
			return 0;

		nanosleep(&delay, NULL);
	}

	return -1;
}

int main(void)
{
	struct virtual_sensor_config original = {0};
	struct virtual_sensor_config config = {0};
	struct virtual_sensor_stats stats = {0};
	struct virtual_sensor_sample sample = {0};
	unsigned long long previous_sequence = 0;

	int fd;
	int failures = 0;

	fd = open("/dev/visc0", O_RDWR);
	if (fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n",
			strerror(errno));
		return 77;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &original) < 0) {
		perror("GET_CONFIG original");
		close(fd);
		return 1;
	}

	if (ioctl(fd, VISC_IOC_RESET) < 0) {
		perror("RESET");
		close(fd);
		return 1;
	}

	/* RESET 后应处于关闭状态 */
	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG after reset");
		failures++;
	} else {
		CHECK(config.enabled == 0U, "RESET did not disable telemetry");
	}

	/* SET_CONFIG 启动遥测并设置 100ms 周期 */
	config.period_ms = 100U;
	config.enabled = 1U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG start");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG after start");
		failures++;
	} else {
		CHECK(config.period_ms == 100U, "period_ms was not updated to 100");
		CHECK(config.enabled == 1U, "SET_CONFIG did not enable telemetry");
	}

	if (wait_for_sample_after(fd, 0) < 0) {
		fprintf(stderr, "FAIL: no sample generated after start\n");
		failures++;
	}

	/* 检查 GET_SAMPLE 和 GET_STATS */
	if (ioctl(fd, VISC_IOC_GET_SAMPLE, &sample) < 0) {
		perror("GET_SAMPLE");
		failures++;
	} else {
		unsigned int expected_fault;


		CHECK(sample.sequence > 0, "GET_SAMPLE sequence is zero");
		CHECK(sample.timestamp_ns > 0, "GET_SAMPLE timestamp is zero");
		CHECK(sample.temperature_mC >= 42000 &&
		      sample.temperature_mC <= 46999,
		      "temperature out of range");
		CHECK(sample.vibration_mg >= 80 &&
		      sample.vibration_mg <= 299,
		      "vibration out of range");

		expected_fault = sample.vibration_mg > 260 ? 1U : 0U;
		CHECK(sample.status == expected_fault,
		      "status does not match vibration threshold");

		previous_sequence = (unsigned long long)sample.sequence;
	}

	if (ioctl(fd, VISC_IOC_GET_STATS, &stats) < 0) {
		perror("GET_STATS");
		failures++;
	} else {
		CHECK(stats.samples_generated > 0,
		      "samples_generated did not increase");
		CHECK(stats.samples_read == 0,
		      "samples_read should be zero");
		CHECK(stats.dropped_samples == 0,
		      "unexpected dropped samples");
	}

	/* 运行中修改周期为 20ms */
	config.period_ms = 20U;
	config.enabled = 1U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG period 20");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG period 20");
		failures++;
	} else {
		CHECK(config.period_ms == 20U, "period_ms was not updated to 20");
		CHECK(config.enabled == 1U, "telemetry should still be enabled");
	}

	if (wait_for_sample_after(fd, previous_sequence) < 0) {
		fprintf(stderr, "FAIL: no sample generated after period update\n");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_SAMPLE, &sample) < 0) {
		perror("GET_SAMPLE after period update");
		failures++;
	} else {
		previous_sequence = (unsigned long long)sample.sequence;
	}

	/* STOP 后应关闭 */
	if (ioctl(fd, VISC_IOC_STOP) < 0) {
		perror("STOP");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG after stop");
		failures++;
	} else {
		CHECK(config.enabled == 0U, "STOP did not disable telemetry");
	}

	/* START 后应重新开启 */
	if (ioctl(fd, VISC_IOC_START) < 0) {
		perror("START");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG after start command");
		failures++;
	} else {
		CHECK(config.enabled == 1U, "START did not enable telemetry");
	}

	if (wait_for_sample_after(fd, previous_sequence) < 0) {
		fprintf(stderr, "FAIL: no sample generated after restart\n");
		failures++;
	}

	/* RESET 后统计和最新样本应清零 */
	if (ioctl(fd, VISC_IOC_RESET) < 0) {
		perror("RESET final");
		failures++;
	}

	if (ioctl(fd, VISC_IOC_GET_CONFIG, &config) < 0) {
		perror("GET_CONFIG after final reset");
		failures++;
	} else {
		CHECK(config.enabled == 0U, "telemetry still enabled after RESET");
		CHECK(config.period_ms == 20U, "RESET should preserve period_ms");
	}

	if (ioctl(fd, VISC_IOC_GET_STATS, &stats) < 0) {
		perror("GET_STATS after reset");
		failures++;
	} else {
		CHECK(stats.samples_generated == 0, "generated not reset");
		CHECK(stats.samples_read == 0, "read not reset");
		CHECK(stats.dropped_samples == 0, "dropped not reset");
		CHECK(stats.fault_events == 0, "faults not reset");
	}

	if (ioctl(fd, VISC_IOC_GET_SAMPLE, &sample) < 0) {
		perror("GET_SAMPLE after reset");
		failures++;
	} else {
		CHECK(sample.sequence == 0, "sample sequence not reset");
		CHECK(sample.temperature_mC == 0, "sample temperature not reset");
		CHECK(sample.vibration_mg == 0, "sample vibration not reset");
		CHECK(sample.status == 0, "sample status not reset");
	}

	/* 恢复原始周期，保持遥测关闭 */
	config.period_ms = original.period_ms;
	config.enabled = 0U;
	if (ioctl(fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("restore config");
		failures++;
	}

	close(fd);

	if (failures) {
		fprintf(stderr, "ioctl ABI test: FAIL (%d)\n", failures);
		return 1;
	}

	printf("ioctl ABI test: PASS\n");
	return 0;
}
