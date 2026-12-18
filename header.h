
#include<stdio.h>
#include<string.h>

 #define BLOCK_SIZE 128       // size of individual memory block
 #define BLOCK_COUNT 8   // Total number of memory blocks
 #define POOL_SIZE (BLOCK_SIZE *  BLOCK_COUNT)

void pool_init(void); // To initialise the memory_pool, pool_count variable to zero
void pool_dump(void); // Display pool details including address information
void *pool_alloc(size_t size);
void pool_free(void *); 
