// SPDX-License-Identifier: MIT
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "../../driver/include/virtual_sensor_uapi.h"

#define READER_COUNT 8
#define READER_PERIOD_MS 20U

struct reader_arg {
	int id;
	int error;
	ssize_t bytes;
	struct virtual_sensor_sample sample;
};

static struct reader_arg args[READER_COUNT];
static int ready_count;

static void *reader_thread(void *data)
{
	struct reader_arg *arg = data;
	int fd;

	fd = open("/dev/visc0", O_RDONLY);
	__atomic_add_fetch(&ready_count, 1, __ATOMIC_RELEASE);

	if (fd < 0) {
		arg->error = errno;
		return NULL;
	}

	arg->bytes = read(fd, &arg->sample, sizeof(arg->sample));
	if (arg->bytes != (ssize_t)sizeof(arg->sample))
		arg->error = arg->bytes < 0 ? errno : EIO;

	close(fd);
	return NULL;
}

int main(void)
{
	struct virtual_sensor_config config = {0};
	struct timespec settle = { .tv_sec = 0, .tv_nsec = 100000000L };
	pthread_t threads[READER_COUNT];
	int control_fd;
	int failures = 0;
	int i;
	int j;

	control_fd = open("/dev/visc0", O_RDWR);
	if (control_fd < 0) {
		fprintf(stderr, "SKIP: /dev/visc0 unavailable: %s\n",
			strerror(errno));
		return 77;
	}

	if (ioctl(control_fd, VISC_IOC_RESET) < 0) {
		perror("RESET");
		close(control_fd);
		return 1;
	}

	memset(args, 0, sizeof(args));

	for (i = 0; i < READER_COUNT; ++i) {
		args[i].id = i;
		if (pthread_create(&threads[i], NULL, reader_thread, &args[i]) != 0) {
			fprintf(stderr, "pthread_create failed\n");
			close(control_fd);
			return 1;
		}
	}

	while (__atomic_load_n(&ready_count, __ATOMIC_ACQUIRE) < READER_COUNT)
		sched_yield();

	nanosleep(&settle, NULL);

	config.period_ms = READER_PERIOD_MS;
	config.enabled = 1U;

	if (ioctl(control_fd, VISC_IOC_SET_CONFIG, &config) < 0) {
		perror("SET_CONFIG");
		failures++;
		if (ioctl(control_fd, VISC_IOC_START) < 0)
			perror("START recovery");
	}

	for (i = 0; i < READER_COUNT; ++i)
		pthread_join(threads[i], NULL);

	for (i = 0; i < READER_COUNT; ++i) {
		if (args[i].error || args[i].bytes != (ssize_t)sizeof(args[i].sample)) {
			fprintf(stderr, "reader %d failed: bytes=%zd error=%d (%s)\n",
				args[i].id, args[i].bytes, args[i].error,
				args[i].error ? strerror(args[i].error) : "short read");
			failures++;
			continue;
		}

		for (j = 0; j < i; ++j) {
			if (!args[j].error &&
			    args[j].bytes == (ssize_t)sizeof(args[j].sample) &&
			    args[j].sample.sequence == args[i].sample.sequence) {
				fprintf(stderr, "duplicate sequence: %llu\n",
					(unsigned long long)args[i].sample.sequence);
				failures++;
			}
		}
	}

	ioctl(control_fd, VISC_IOC_STOP);
	ioctl(control_fd, VISC_IOC_RESET);
	close(control_fd);

	if (failures) {
		fprintf(stderr, "concurrency test: FAIL (%d)\n", failures);
		return 1;
	}

	printf("concurrency test: PASS (%d readers)\n", READER_COUNT);
	return 0;
}
