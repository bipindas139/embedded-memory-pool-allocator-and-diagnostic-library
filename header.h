
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdalign.h>
#include <stddef.h>

#define BLOCK_SIZE 128       // size of individual memory block
#define BLOCK_COUNT 8   // Total number of memory blocks
#define POOL_SIZE (BLOCK_SIZE *  BLOCK_COUNT)

#define BLOCK_FREE (-1)

typedef struct free_node
{
	struct free_node *next;
}free_node;

typedef enum
{
    POOL_OK = 0,
    POOL_INVALID_POINTER,
    POOL_DOUBLE_FREE,
    POOL_INVALID_SIZE,
    POOL_EXHAUSTED,
    POOL_CORRUPTION,
    POOL_NULL_POINTER
} PoolStatus;

void pool_init(void); // To initialise the memory_pool, pool_count variable to zero
void pool_dump(void); // Display pool details including address information
void *pool_alloc(size_t size);
void pool_free(void *); 

void check_status(const char *);
