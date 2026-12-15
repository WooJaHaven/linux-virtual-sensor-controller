// SPDX-License-Identifier: MIT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "commands.h"

static void usage(const char *prog)
{
	fprintf(stderr,
		"Usage: %s [--device PATH] <status|start|stop|reset|period MS|stream N>\n",
		prog);
}

int main(int argc, char **argv)
{
	const char *device = "/dev/visc0";
	int index = 1;

	if (argc > 2 && strcmp(argv[1], "--device") == 0) {
		device = argv[2];
		index = 3;
	}

	if (index >= argc) {
		usage(argv[0]);
		return EXIT_FAILURE;
	}

	if (strcmp(argv[index], "status") == 0)
		return command_status(device);
	if (strcmp(argv[index], "start") == 0)
		return command_start(device);
	if (strcmp(argv[index], "stop") == 0)
		return command_stop(device);
	if (strcmp(argv[index], "reset") == 0)
		return command_reset(device);

	if (strcmp(argv[index], "period") == 0 && index + 1 < argc)
		return command_set_period(device, (unsigned int)strtoul(argv[index + 1], NULL, 10));

	if (strcmp(argv[index], "stream") == 0 && index + 1 < argc)
		return command_stream(device, (unsigned int)strtoul(argv[index + 1], NULL, 10));

	usage(argv[0]);
	return EXIT_FAILURE;
}
