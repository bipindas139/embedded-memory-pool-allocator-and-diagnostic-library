#include "pool.h"

static int block_status[BLOCK_COUNT];
alignas(max_align_t) static unsigned char memory_pool[ POOL_SIZE ];

static int initialized = 0;
static memory_stats stats;
static PoolStatus status = POOL_STATUS_NOT_SET;
static free_node *head = NULL;
static int block;

#ifdef POOL_DEBUG
static allocation_info block_info[BLOCK_COUNT];
#endif

const int * get_block_status(void)
{
 return block_status;
}

memory_stats pool_get_stats(void)
{
    return stats;
}

PoolStatus pool_get_status(void)
{
    return status;
}


void pool_check_leaks(void)
{
/* 
 ========= Outstanding ALLOCATIONS ========

	   Block 0
Requested : 100 bytes
Reserved  : 128 bytes
File      : main.c
Line      : 21
Function  : process_1

Block 2
Requested : 120 bytes
Reserved  : 128 bytes
File      : main.c
Line      : 56
Function  : UART0

Outstanding blocks   : 2
Outstanding capacity : 256 bytes

============================================
*/
	if(initialized == 0)
	{
		status = POOL_NOT_INITIALIZED;
		return;
	}
	printf("\n ============================================= \n"); 
	printf("            Outstanding ALLOCATIONS           \n");
	printf(" =============================================\n");  

	int count = 0;
	for(int i=0 ; i < BLOCK_COUNT ; i++)
	{
		if(block_status[i] != BLOCK_FREE )
		{
			count ++;
			printf("\n Block %d\n",i);
			printf(" Requested : %d bytes\n Reserved  : %d bytes\n",block_status[i], BLOCK_SIZE);

#ifdef POOL_DEBUG
			printf(" File      : %s\n Line      : %zu\n Function  : %s\n",block_info[i].file,block_info[i].line,block_info[i].function); 
#endif
		}
	}
	printf("\n Outstanding blocks   : %d\n Outstanding capacity : %d bytes\n",count, count*BLOCK_SIZE); 
	printf("\n ============================================= \n"); 

	return;
}


void check_status(void)
{
	if(status == POOL_OK_INIT )
		printf("\n Memory Pool Initialized Successfully \n");   
	else if(status == POOL_OK_ALLOC )
		printf("\n [ALLOC] %d bytes -> Block %d \n",block_status[block],block);
	else if(status == POOL_OK_FREE )
		printf("\n [FREE] Block %d released \n",block);
	else if(status == POOL_INVALID_POINTER )
		printf(" POOL_INVALID_POINTER \n");
	else if(status == POOL_DOUBLE_FREE )
		printf(" POOL_DOUBLE_FREE \n");
	else if(status == POOL_INVALID_SIZE )
		printf(" POOL_INVALID_SIZE \n");
	else if(status == POOL_EXHAUSTED )
		printf(" POOL_EXHAUSTED \n");
	else if(status == POOL_NULL_POINTER )
		printf(" POOL_NULL_POINTER \n");
	else if(status == POOL_STATUS_NOT_SET)
		printf("STATUS EMPTY \n");	
	else if(status == POOL_NOT_INITIALIZED)
		printf(" POOL_NOT_INITIALIZED \n");
	else
		printf(" ERROR : STATUS \n");
	status = POOL_STATUS_NOT_SET;
	return ;
}


void pool_free(void * p)
{
	if(initialized == 0)
	{
		status = POOL_NOT_INITIALIZED;
		return;
	}

	if(p == NULL)
	{
		status = POOL_NULL_POINTER;
		return ;
	}

	uintptr_t addr = (uintptr_t)p;
	uintptr_t base = (uintptr_t)memory_pool;

	if(addr >= base && (addr - base) < POOL_SIZE && (addr - base) % BLOCK_SIZE == 0 )
	{
		block = (int)((addr- base) / BLOCK_SIZE) ; 

		if(block_status[block] == BLOCK_FREE)
		{
			status = POOL_DOUBLE_FREE ; 
			stats.Double_Free_Errors ++;
			return;
		}

#ifdef POOL_DEBUG
		memset(p, RELEASED_MEMORY_FILLING, BLOCK_SIZE);
#endif

		((free_node *)p)->next = head;
		head = (free_node *)p;

		stats.Total_Requested_Memory -= block_status[block];
		stats.Total_Available_Memory += BLOCK_SIZE;  
		stats.Total_Internal_Fragmentation -= BLOCK_SIZE - block_status[block];
		block_status[block] = BLOCK_FREE;

		assert(POOL_SIZE == stats.Total_Requested_Memory + stats.Total_Available_Memory + stats.Total_Internal_Fragmentation);

		status = POOL_OK_FREE;
		stats.Successful_Releases ++;

#ifdef POOL_DEBUG
		block_info[block] = (allocation_info){0};
#endif

		return ;
	}
	else
	{
		status = POOL_INVALID_POINTER ; 
		stats.Invalid_Free_Errors ++;
		return ;
	}

}


void *pool_alloc_debug(size_t size, const char *file, size_t line, const char *func)
{
	if(initialized == 0)
	{
		status = POOL_NOT_INITIALIZED;
		return NULL;
	}

	stats.Allocation_Requests ++;
	if(size == 0)
	{
		status = POOL_INVALID_SIZE;
		stats.Failed_Allocations ++;
		return NULL;
	}

	if(size > BLOCK_SIZE)
	{
		status = POOL_INVALID_SIZE;
		stats.Failed_Allocations ++;
		return NULL;
	}


	if(head == NULL )
	{
		status = POOL_EXHAUSTED;
		stats.Failed_Allocations ++;
		return NULL;
	}

	free_node * temp = head;
	head = head->next;

	uintptr_t addr = (uintptr_t)temp;
	uintptr_t base = (uintptr_t)memory_pool;


	block = (int)((addr- base) / BLOCK_SIZE) ;

	block_status[block] = size;

	stats.Total_Requested_Memory += size;
	stats.Total_Available_Memory -= BLOCK_SIZE;  
	stats.Total_Internal_Fragmentation += BLOCK_SIZE - size;

	size_t reserved = POOL_SIZE - stats.Total_Available_Memory;

	if(reserved > stats.Peak_Reserved_Memory)
		stats.Peak_Reserved_Memory = reserved;

	assert(POOL_SIZE == stats.Total_Requested_Memory + stats.Total_Available_Memory + stats.Total_Internal_Fragmentation); // checks this case is true or false, if true continues execution , else print error message to stderr and terminate
	status  = POOL_OK_ALLOC;
	stats.Successful_Allocations++;
#ifdef POOL_DEBUG
	block_info[block].file = file;
	block_info[block].line = line;
	block_info[block].function = func;
#else
	(void)file;
	(void)line;
	(void)func;
#endif

	return &memory_pool[block * BLOCK_SIZE];
} 



void pool_dump(void)
{
	/* 
	   ========================================
	   MEMORY POOL STATISTICS
	   ========================================

	   Total Memory     : 1024 bytes
	   Block Size       : 128 bytes
	   Total Blocks     : 8
	   Available Blocks : 6
	   Blocks In Use    : 2

	   Block   Address       Status    Requested     Fragmentation
	   ------------------------------------------------------------
	   0       0x1000        OCCUPIED     100            28
	   1       0x1080        FREE         100            28
	   2       0x1100        FREE         0              0   
	   3       0x1180        FREE         0              0          
	   4       0x1200        FREE         0              0
	   5       0x1280        FREE         0              0
	   6       0x1300        FREE         0              0
	   7       0x1380        FREE         0              0

	   Total Requested Memory       : 200 bytes
	   Total Available Memory       : 1024 bytes
	   Total Internal Fragmentation : 56 bytes
	   Peak Reserved Memory         : 200 bytes

	   Allocation Requests    : 3
	   Successful Allocations : 3
	   Failed Allocations     : 0
	   Successful Releases    : 1
	   Double Free Errors     : 0
	   Invalid Free Errors    : 0

	   Memory Utilization     : 25.00%
	   ========================================
	   */

	if(initialized == 0)
	{
		status = POOL_NOT_INITIALIZED;
		return ;
	}

	printf("\n =======================================================================\n                         MEMORY POOL STATISTICS                         \n =======================================================================\n");
	printf("\n Total Memory     : %u bytes \n",POOL_SIZE);
	printf(" Block Size       : %u bytes \n",BLOCK_SIZE);
	int a=0,f=0;

	for(int i=0 ; i < BLOCK_COUNT ; i++)
		block_status[i] == BLOCK_FREE ? f++ : a++;

	printf(" Total Blocks     : %u \n",BLOCK_COUNT);
	printf(" Available Blocks : %d \n",f);
	printf(" Blocks In Use    : %d \n",a);

	printf("\n Block       Address          Status    Requested   Fragmentation\n");
	printf("-------------------------------------------------------------------\n");

	for(int i=0 ; i < BLOCK_COUNT ; i++)
		printf("  %d      %p    %8s       %3d          %3d\n",i,(void *)&memory_pool[i*BLOCK_SIZE],block_status[i] == BLOCK_FREE ? "FREE" : "OCCUPIED",block_status[i]==BLOCK_FREE ? 0 : block_status[i] , block_status[i]==BLOCK_FREE ? 0 : BLOCK_SIZE - block_status[i]);

	printf("\n Total Requested Memory       : %zu bytes \n",stats.Total_Requested_Memory);
	printf(" Total Reserved Memory        : %zu bytes \n",stats.Total_Requested_Memory + stats.Total_Internal_Fragmentation);
	printf(" Total Available Memory       : %zu bytes \n",stats.Total_Available_Memory);
	printf(" Total Internal Fragmentation : %zu bytes \n",stats.Total_Internal_Fragmentation);
	printf(" Peak Reserved Memory         : %zu bytes\n\n",stats.Peak_Reserved_Memory);

	printf(" Allocation Requests    : %zu \n",stats.Allocation_Requests);
	printf(" Successful Allocations : %zu \n",stats.Successful_Allocations);
	printf(" Failed Allocations     : %zu \n",stats.Failed_Allocations);
	printf(" Successful Releases    : %zu \n",stats.Successful_Releases);
	printf(" Double Free Errors     : %zu \n",stats.Double_Free_Errors);
	printf(" Invalid Free Errors    : %zu \n",stats.Invalid_Free_Errors);

	printf("\n Memory Utilization     : %.2lf%% \n",((stats.Total_Requested_Memory + stats.Total_Internal_Fragmentation)/ (double)POOL_SIZE)*100);
	printf("\n =======================================================================\n\n");
	return; 
}


void pool_init(void)
{

	stats.Total_Requested_Memory = 0;
	stats.Total_Available_Memory = POOL_SIZE;
	stats.Total_Internal_Fragmentation = 0;
	stats.Peak_Reserved_Memory = 0;

	stats.Allocation_Requests = 0;
	stats.Successful_Allocations = 0;
	stats.Failed_Allocations = 0;
	stats.Successful_Releases = 0;
	stats.Double_Free_Errors = 0;
	stats.Invalid_Free_Errors = 0;

	status = POOL_STATUS_NOT_SET;

	int i;
	head = (free_node *)&memory_pool;
	head->next = NULL;

	free_node *temp=NULL, *prev = head;
	for(i=1 ; i < BLOCK_COUNT ; i++)
	{
		temp = (free_node *)&memory_pool[i * BLOCK_SIZE];
		prev->next = temp;
		temp->next = 0;
		prev = temp;
	}

	for(int i=0 ; i < BLOCK_COUNT ; i++)
		block_status[i] = BLOCK_FREE; // block_status BLOCK_FREE means respected pool(memory block) is free , other values incidate the size of the perticular block

	status = POOL_OK_INIT;
	initialized = 1;
	return;   
} 

