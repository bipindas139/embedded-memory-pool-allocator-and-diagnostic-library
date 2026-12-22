
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdalign.h>
#include <stddef.h>

#define BLOCK_SIZE 128       // size of individual memory block
#define BLOCK_COUNT 8   // Total number of memory blocks
#define POOL_SIZE (BLOCK_SIZE *  BLOCK_COUNT)
#define pool_alloc(size) pool_alloc_debug((size), __FILE__,__LINE__,__func__)

#define BLOCK_FREE (-1)

typedef struct free_node
{
	struct free_node *next;
}free_node;

typedef enum
{
	POOL_OK_INIT = 0,
	POOL_OK_ALLOC,
	POOL_OK_FREE,
	POOL_INVALID_POINTER,
	POOL_DOUBLE_FREE,
	POOL_INVALID_SIZE,
	POOL_EXHAUSTED,
	POOL_NULL_POINTER,
	POOL_STATUS_NOT_SET
} PoolStatus;

typedef struct memory_stats
{
	size_t Total_Requested_Memory;
	size_t Total_Available_Memory;
	size_t Total_Internal_Fragmentation;

	size_t Allocation_Requests;
	size_t Successful_Allocations;
	size_t Failed_Allocations;
	size_t Successful_Releases;
	size_t Double_Free_Errors;
	size_t Invalid_Free_Errors;
}memory_stats;

typedef struct
{
	const char *file;
	size_t line;
	const char *function;
}allocation_info;

void pool_init(void); // To initialise the memory_pool, pool_count variable to zero
void pool_dump(void); // Display pool details including address information
void *pool_alloc_debug(size_t size, const char *file, size_t line, const char *func);
void pool_free(void *); 

void check_status(void);
void pool_check_leaks(void);

