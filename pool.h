
#ifndef MEMORY_POOL_H
#define MEMORY_POOL_H

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdalign.h>
#include <stddef.h>


#define BLOCK_SIZE 128   // Size of individual memory block
#define BLOCK_COUNT 8   // Total number of memory blocks
#define POOL_SIZE (BLOCK_SIZE *  BLOCK_COUNT)
#define pool_alloc(size) pool_alloc_debug((size), __FILE__,__LINE__,__func__)

#define BLOCK_FREE (-1)
#define RELEASED_MEMORY_FILLING 0xEE

typedef struct
{
	const char *file;
	size_t line;
	const char *function;
}allocation_info;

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
	POOL_STATUS_NOT_SET,
	POOL_NOT_INITIALIZED
} PoolStatus;

typedef struct memory_stats
{
	size_t Total_Requested_Memory;
	size_t Total_Available_Memory;
	size_t Total_Internal_Fragmentation;
	size_t Peak_Reserved_Memory;

	size_t Allocation_Requests;
	size_t Successful_Allocations;
	size_t Failed_Allocations;
	size_t Successful_Releases;
	size_t Double_Free_Errors;
	size_t Invalid_Free_Errors;
}memory_stats;


void pool_init(void);  
void pool_dump(void); 
void *pool_alloc_debug(size_t size, const char *file, size_t line, const char *func);
void pool_free(void *); 

void check_status(void);
void pool_check_leaks(void);
memory_stats pool_get_stats(void);
PoolStatus pool_get_status(void);
const int * get_block_status(void);

#endif
