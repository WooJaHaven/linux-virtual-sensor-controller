// SPDX-License-Identifier: MIT
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static void *worker(void *arg)
{
	(void)arg;
	return NULL;
}

int main(void)
{
	pthread_t threads[4];
	unsigned int i;

	for (i = 0; i < 4U; ++i)
		if (pthread_create(&threads[i], NULL, worker, NULL) != 0)
			return 1;

	for (i = 0; i < 4U; ++i)
		pthread_join(threads[i], NULL);

	printf("concurrency harness: PASS (thread creation/join)\n");
	return 0;
}
