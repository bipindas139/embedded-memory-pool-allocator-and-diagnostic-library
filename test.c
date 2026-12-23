/*
 * Fixed-block memory pool allocator - automated tests (TC01-TC19)
 *
 * Expected configuration:
 *   One fixed-block pool using BLOCK_SIZE (128 bytes) and BLOCK_COUNT (8).
 *   Its total capacity is POOL_SIZE (1024 bytes with those settings).
 *
 *
 * Build with assertions and POOL_DEBUG enabled:
 *   gcc -g -DPOOL_DEBUG pool_lib.c test.c -o test
 *   ./test
 *
 */

#include "pool.h"
#include <assert.h>
#include <stdint.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#ifdef NDEBUG
#error "Build these tests without -DNDEBUG; assertions must be enabled."
#endif


static void check_stats(void)
{
	memory_stats s = pool_get_stats();

	assert(s.Total_Requested_Memory <= POOL_SIZE);
	assert(s.Total_Available_Memory <= POOL_SIZE);
	assert(s.Total_Internal_Fragmentation <= POOL_SIZE);

	assert(s.Total_Requested_Memory +
			s.Total_Available_Memory +
			s.Total_Internal_Fragmentation == POOL_SIZE);

	assert(s.Allocation_Requests ==
			s.Successful_Allocations + s.Failed_Allocations);
	assert(s.Successful_Releases <= s.Successful_Allocations);
}

static void check_all_free(void)
{
	memory_stats s = pool_get_stats();

	assert(s.Total_Requested_Memory == 0);
	assert(s.Total_Available_Memory == POOL_SIZE);
	assert(s.Total_Internal_Fragmentation == 0);
	assert(s.Successful_Allocations == s.Successful_Releases);
	check_stats();
}

static void *allocate(size_t size)
{
	void *p = pool_alloc(size);

	assert(p != NULL);
	assert(pool_get_status() == POOL_OK_ALLOC);
	return p;
}

static void release(void *p)
{
	pool_free(p);
	assert(pool_get_status() == POOL_OK_FREE);
}

/* Allocate every block, checking that each address is unique. */
static void allocate_all(void *blocks[BLOCK_COUNT])
{
	for (size_t i = 0; i < BLOCK_COUNT; ++i)
	{
		blocks[i] = allocate(BLOCK_SIZE);
		for (size_t j = 0; j < i; ++j)
			assert(blocks[i] != blocks[j]);
	}

	assert(pool_get_stats().Total_Available_Memory == 0);
	check_stats();
}

static void release_all(void *blocks[BLOCK_COUNT])
{
	for (size_t i = 0; i < BLOCK_COUNT; ++i)
		release(blocks[i]);

	check_all_free();
}

/* TC01 - Initialize pool */
static void test_init(void)
{
	assert(pool_get_status() == POOL_OK_INIT);
	check_all_free();
	memory_stats s = pool_get_stats();
	assert(s.Allocation_Requests == 0);
	assert(s.Successful_Allocations == 0);
	assert(s.Failed_Allocations == 0);
	assert(s.Successful_Releases == 0);
	assert(s.Double_Free_Errors == 0);
	assert(s.Invalid_Free_Errors == 0);
	assert(s.Peak_Reserved_Memory == 0);
}

/* TC02 - Allocate one block and access its contents */
static void test_allocate_one(void)
{
	unsigned char *p = allocate(20);

	memset(p, 0xAB, 20);
	for (size_t i = 0; i < 20; ++i)
		assert(p[i] == 0xAB);

	memory_stats s = pool_get_stats();
	assert(s.Total_Requested_Memory == 20);
	assert(s.Total_Available_Memory == POOL_SIZE - BLOCK_SIZE);
	assert(s.Total_Internal_Fragmentation == BLOCK_SIZE - 20);

	release(p);
	check_all_free();
}

/* TC03 - Allocate maximum supported size */
static void test_maximum_size(void)
{
	unsigned char *p = allocate(BLOCK_SIZE);

	memset(p, 0x5A, BLOCK_SIZE);
	assert(p[BLOCK_SIZE - 1] == 0x5A);
	assert(pool_get_stats().Total_Internal_Fragmentation == 0);

	release(p);
	check_all_free();
}

/* TC04 - Reject zero-byte allocation */
static void test_zero_size(void)
{
	assert(pool_alloc(0) == NULL);
	assert(pool_get_status() == POOL_INVALID_SIZE);
	assert(pool_get_stats().Failed_Allocations == 1);
	check_all_free();
}

/* TC05 - Reject oversized allocation */
static void test_oversized(void)
{
	assert(pool_alloc(BLOCK_SIZE + 1) == NULL);
	assert(pool_get_status() == POOL_INVALID_SIZE);
	assert(pool_get_stats().Failed_Allocations == 1);
	check_all_free();
}

/* TC06 - Allocate every block across all pools */
static void test_allocate_all(void)
{
	void *blocks[BLOCK_COUNT];
	allocate_all(blocks);
	assert(pool_get_stats().Successful_Allocations == BLOCK_COUNT);
	release_all(blocks);
}


/* TC07 - Allocation after exhaustion */
static void test_exhaustion(void)
{
	void *blocks[BLOCK_COUNT];
	allocate_all(blocks);

	assert(pool_alloc(1) == NULL);
	assert(pool_get_status() == POOL_EXHAUSTED);
	assert(pool_get_stats().Failed_Allocations == 1);

	release_all(blocks);
}

/* TC08 - Release an allocated block */
static void test_free(void)
{
	void *p = allocate(100);
	release(p);

	assert(pool_get_stats().Successful_Releases == 1);
	check_all_free();
}

/* TC09 - Reuse the released block */
static void test_reuse(void)
{
	void *p1 = allocate(100);
	release(p1);

	void *p2 = allocate(100);

	// Because of LIFO linked list
	assert(p1 == p2);

	release(p2);
	check_all_free();
}

/* TC10 - Double-free detection */
static void test_double_free(void)
{
	void *p = allocate(100);
	release(p);

	pool_free(p);
	assert(pool_get_status() == POOL_DOUBLE_FREE);
	assert(pool_get_stats().Double_Free_Errors == 1);
	assert(pool_get_stats().Successful_Releases == 1);
	check_all_free();
}

/* TC11 - Reject a pointer to a stack variable */
static void test_stack_pointer(void)
{
	int local = 10;

	pool_free(&local);
	assert(pool_get_status() == POOL_INVALID_POINTER);
	assert(pool_get_stats().Invalid_Free_Errors == 1);
	check_all_free();
}

/* TC12 - Safe handling of NULL */
static void test_null_pointer(void)
{
	pool_free(NULL);
	assert(pool_get_status() == POOL_NULL_POINTER);
	assert(pool_get_stats().Successful_Releases == 0);
	check_all_free();
}

/* TC13 - Reject an interior pointer */
static void test_interior_pointer(void)
{
	unsigned char *p = allocate(100);

	pool_free(p + 1);
	assert(pool_get_status() == POOL_INVALID_POINTER);
	assert(pool_get_stats().Invalid_Free_Errors == 1);
	assert(pool_get_stats().Total_Requested_Memory == 100);

	release(p);
	check_all_free();
}

/* TC14 - Check the alignment of every block */
static void test_alignment(void)
{
	void *blocks[BLOCK_COUNT];
	allocate_all(blocks);

	for (size_t i = 0; i < BLOCK_COUNT; ++i)
		assert((uintptr_t)blocks[i] % alignof(max_align_t) == 0);

	release_all(blocks);
}

/* TC15 - Peak reserved memory must remain after release */
static void test_peak(void)
{
	void *p1 = allocate(20);
	void *p2 = allocate(100);
	void *p3 = allocate(BLOCK_SIZE);
	size_t peak = 3 * BLOCK_SIZE;

	assert(pool_get_stats().Peak_Reserved_Memory == peak);

	release(p1);
	release(p2);
	release(p3);

	assert(pool_get_stats().Peak_Reserved_Memory == peak);
	check_all_free();
}

size_t pool_leak_report(void)
{
	size_t leak_count = 0;
	const int *block_status = get_block_status();
	for (size_t i = 0; i < BLOCK_COUNT; i++)
	{
		if (block_status[i] != BLOCK_FREE )
			leak_count++;
	}

	return leak_count;
}

/* TC16 - Verify printed outstanding allocation counts */
static void test_leaks(void)
{
	void *p1 = allocate(100);
	void *p2 = allocate(120);

	assert(pool_leak_report() == 2);

	release(p1);
	assert(pool_leak_report() == 1);

	release(p2);
	assert(pool_leak_report() == 0);

	check_all_free();
}

/* TC17 - Repeated allocation and release cycles */
static void test_repeated_cycles(void)
{
	for (size_t i = 0; i < 10000; ++i)
	{
		void *p = allocate(100);
		release(p);
		check_all_free();
	}

	memory_stats s = pool_get_stats();
	assert(s.Successful_Allocations == 10000);
	assert(s.Successful_Releases == 10000);
	assert(s.Failed_Allocations == 0);
}


/* TC18 - Verify allocation sizes and internal fragmentation */
static void test_size_boundaries(void)
{
	for (size_t requested = 1; requested <= BLOCK_SIZE; ++requested)
	{
		void *p = allocate(requested);
		memory_stats s = pool_get_stats();

		assert(s.Total_Requested_Memory == requested);
		assert(s.Total_Available_Memory == POOL_SIZE - BLOCK_SIZE);
		assert(s.Total_Internal_Fragmentation == BLOCK_SIZE - requested);
		check_stats();

		release(p);
		check_all_free();
	}
}

/* TC19 - Verify no blocks are lost or duplicated after reuse */
static void test_free_list_integrity(void)
{
	void *original[BLOCK_COUNT];
	void *reused[BLOCK_COUNT];

	allocate_all(original);

	/* Release blocks in a non-sequential order. */
	for (size_t i = 0; i < BLOCK_COUNT; i += 2)
		release(original[i]);

	for (size_t i = 1; i < BLOCK_COUNT; i += 2)
		release(original[i]);

	check_all_free();
	allocate_all(reused);

	for (size_t i = 0; i < BLOCK_COUNT; ++i)
	{
		size_t matches = 0;
		for (size_t j = 0; j < BLOCK_COUNT; ++j)
			if (original[i] == reused[j])
				++matches;

		assert(matches == 1);
	}

	assert(pool_alloc(1) == NULL);
	assert(pool_get_status() == POOL_EXHAUSTED);
	release_all(reused);
}

static void run_test(const char *name, void (*test)(void))
{
	printf("Running %s ", name);
	fflush(stdout);

	pool_init();
	test();
	printf("PASS\n");
}

int main(void)
{
	run_test("TC01 Initialize pool ...                  ", test_init);
	run_test("TC02 Allocate one block ...               ", test_allocate_one);
	run_test("TC03 Allocate maximum size ...            ", test_maximum_size);
	run_test("TC04 Allocate zero bytes ...              ", test_zero_size);
	run_test("TC05 Allocate oversized block ...         ", test_oversized);
	run_test("TC06 Allocate all blocks ...              ", test_allocate_all);
	run_test("TC07 Allocate after exhaustion ...        ", test_exhaustion);
	run_test("TC08 Release allocated block ...          ", test_free);
	run_test("TC09 Reallocate released block ...        ", test_reuse);
	run_test("TC10 Double free ...                       ", test_double_free);
	run_test("TC11 Free stack variable ...              ", test_stack_pointer);
	run_test("TC12 Free NULL ...                        ", test_null_pointer);
	run_test("TC13 Free interior pointer ...            ", test_interior_pointer);
	run_test("TC14 Check alignment ...                  ", test_alignment);
	run_test("TC15 Check peak usage ...                 ", test_peak);
	run_test("TC16 Outstanding allocation ...           ", test_leaks);
	run_test("TC17 Repeated allocation cycles ...       ", test_repeated_cycles);
	run_test("TC18 Allocation size and fragmentation ...", test_size_boundaries);
	run_test("TC19 Free-list integrity ...              ", test_free_list_integrity);

	puts("\nAll 19 tests passed\n");
	return EXIT_SUCCESS;
}
