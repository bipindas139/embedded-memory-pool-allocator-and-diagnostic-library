#include "header.h"

static int block_status[BLOCK_COUNT];
alignas(max_align_t) static unsigned char memory_pool[ POOL_SIZE ];

static size_t total_requested_memory;
static size_t total_available_memory;
static size_t total_internal_fragmentation;

PoolStatus status;

static free_node *head = NULL;

void check_status(const char * s)
{
 if(status == POOL_OK )
  printf(" %s : POOL_OK \n",s);
 else if(status == POOL_INVALID_POINTER )
  printf(" %s : POOL_INVALID_POINTER \n",s);
  else if(status == POOL_DOUBLE_FREE )
  printf(" %s : POOL_DOUBLE_FREE \n",s);
  else if(status == POOL_INVALID_SIZE )
  printf(" %s : POOL_INVALID_SIZE \n",s);
  else if(status == POOL_EXHAUSTED )
  printf(" %s : POOL_EXHAUSTED \n",s);
  else if(status == POOL_CORRUPTION )
  printf(" %s : POOL_CORRUPTION \n",s);
  else if(status == POOL_NULL_POINTER )
  printf(" %s : POOL_NULL_POINTER \n",s);
else
printf(" %s : ERROR : status \n",s);
return ;
}

void pool_free(void * p)
{

	if(p == NULL)
	{
		printf("\n Error : Null ptr \n");
		status = POOL_NULL_POINTER;
		return ;
	}

	int flag = 0;
	int i;
	
	uintptr_t addr = (uintptr_t)p;
	uintptr_t base = (uintptr_t)memory_pool;

	if((unsigned char *)p >= memory_pool && (unsigned char *)p <= &memory_pool[POOL_SIZE - BLOCK_SIZE] && (addr - base)%BLOCK_SIZE == 0 )
	{
	
		i = (int)((addr- base) / BLOCK_SIZE) ; 
		
	if(block_status[i] == BLOCK_FREE)
	{
		printf("\n Double Free or Freeing Unalocatted Memory \n");
		status = POOL_DOUBLE_FREE ; 
		return;
	}

        ((free_node *)p)->next = head;
        head = (free_node *)p;

		total_requested_memory -= block_status[i];
		total_available_memory += BLOCK_SIZE;  
		total_internal_fragmentation -= BLOCK_SIZE - block_status[i];
		block_status[i] = BLOCK_FREE;

		assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation);
		
		printf("\n [FREE] Block %d released \n",i);
		status = POOL_OK;
		return ;
	}
	else
	{
		printf("\n ERROR : Incorrect Memory Address \n");
		status = POOL_INVALID_POINTER ; 
		return ;
	}

}

void *pool_alloc(size_t size)
{
	if(size > BLOCK_SIZE)
	{
		printf("\n size is not in range ( 0 - 128) \n");
		status = POOL_INVALID_SIZE;
		return NULL;
	}


	if(head == NULL )
	{
		printf("\n No memory blocks are available \n");
		status = POOL_EXHAUSTED;
		return NULL;
	}

	free_node * temp = head;
	head = head->next;
	
	uintptr_t addr = (uintptr_t)temp;
	uintptr_t base = (uintptr_t)memory_pool;
	
	
	int i = (int)((addr- base) / BLOCK_SIZE) ;

	block_status[i] = size;

	printf("\n [ALLOC] %zu bytes -> Block %d \n",size,i);

	total_requested_memory += size;
	total_available_memory -= BLOCK_SIZE;  
	total_internal_fragmentation += BLOCK_SIZE - size;

	assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation); // checks this case is true or false, if true continues execution , else print error message to stderr and terminate
          status  = POOL_OK;
	return &memory_pool[i * BLOCK_SIZE];
} 



void pool_dump(void)
{
	/* 
	   Total Memory     : 1024 bytes
	   Block Size       : 128 bytes
	   Total Blocks     : 8
	   Available Blocks : 8
	   Blocks In Use    : 0

	   Block   Address       Status    Requested     Fragmentation
	   ------------------------------------------------------------
	   0       0x1000        OCCUPIED     100            28
	   1       0x1080        FREE         0              0
	   2       0x1100        FREE         0              0   
	   3       0x1180        FREE         0              0          
	   4       0x1200        FREE         0              0
	   5       0x1280        FREE         0              0
	   6       0x1300        FREE         0              0
	   7       0x1380        FREE         0              0

	   Total Requested Memory       : 0 bytes
	   Total Available Memory       : 1024 bytes
	   Total Internal Fragmentation : 0 bytes
	   */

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
		printf("  %d      %p    %8s       %3u          %3u\n",i,(void *)&memory_pool[i*BLOCK_SIZE],block_status[i] == BLOCK_FREE ? "FREE" : "OCCUPIED",block_status[i]==BLOCK_FREE ? 0 : block_status[i] , block_status[i]==BLOCK_FREE ? 0 : BLOCK_SIZE - block_status[i]);

	printf("\n Total Requested Memory       : %zu bytes \n",total_requested_memory);
	printf(" Total Available Memory       : %zu bytes \n",total_available_memory);
	printf(" Total Internal Fragmentation : %zu bytes \n\n",total_internal_fragmentation);
	
	status = POOL_OK;
	return; 
}


void pool_init(void)
{

	total_requested_memory = 0;
	total_available_memory = POOL_SIZE;
	total_internal_fragmentation = 0;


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

	printf("\n Memory Pool Initialized Successfully \n");    
	status = POOL_OK;
	return;   
} 

