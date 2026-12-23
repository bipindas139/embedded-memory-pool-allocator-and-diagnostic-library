#include "pool.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void)
{
	char *p1 = NULL, *p2 = NULL;
	int result = EXIT_FAILURE;

	pool_init();
	check_status();

	/* Allocate memory and store sample data */
	p1 = pool_alloc(100);
	check_status();

	p2 = pool_alloc(50);
	check_status();

	if (p1 == NULL || p2 == NULL)
		goto cleanup;

	strcpy(p1, "Sensor data");
	strcpy(p2, "UART message");

	printf("\nBlock data: %s | %s\n", p1, p2);
	pool_dump();

	/* Release a block and demonstrate double-free detection */
	pool_free(p2);
	check_status();

	printf("\nTesting double-free detection\n");
	pool_free(p2);
	check_status();
	p2 = NULL;

	/* Report allocations still in use */
	pool_check_leaks();

	/* The released block is available for reuse */
	p2 = pool_alloc(120);
	check_status();

	if (p2 == NULL)
		goto cleanup;

	strcpy(p2, "New data stored in the reused block");
	printf("\n%s\n", p2);

	/* Demonstrate invalid allocation size handling */
	printf("\nTesting oversized allocation\n");
	void *invalid = pool_alloc(BLOCK_SIZE + 1);
	check_status();

	if (invalid != NULL)
	{
		pool_free(invalid);
		goto cleanup;
	}

	result = EXIT_SUCCESS;

cleanup:
	/* Release all remaining allocations */
	if (p1 != NULL)
	{
		pool_free(p1);
		check_status();
	}

	if (p2 != NULL)
	{
		pool_free(p2);
		check_status();
	}

	pool_dump();
	pool_check_leaks();

	return result;
}
