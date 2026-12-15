// SPDX-License-Identifier: MIT
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
	struct pollfd pfd = {0};
	int fd = open("/dev/visc0", O_RDONLY | O_NONBLOCK);

	if (fd < 0) {
		fprintf(stderr, "SKIP: %s\n", strerror(errno));
		return 77;
	}

	pfd.fd = fd;
	pfd.events = POLLIN;

	if (poll(&pfd, 1, 1500) < 0) {
		perror("poll");
		close(fd);
		return 1;
	}

	printf("poll result: revents=0x%x\n", pfd.revents);
	close(fd);
	return 0;
}
