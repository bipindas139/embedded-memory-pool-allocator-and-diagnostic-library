#include "header.h"

static int block_status[BLOCK_COUNT];
static unsigned char memory_pool[ POOL_SIZE ];

static size_t total_requested_memory;
static size_t total_available_memory;
static size_t total_internal_fragmentation;

typedef struct free_node
{
	int block_number;
	struct free_node *next;
}free_node;

free_node *head = NULL;



void pool_free(void * p)
{

	if(p == NULL)
	{
		printf("\n Error : Null ptr \n");
		return ;
	}

	int flag = 0;
	int i;
	if(((size_t)p - (size_t) memory_pool) == 0)
		i=0;
	else
		i = (int)(((size_t)p- (size_t) memory_pool) / BLOCK_SIZE) ; 
	if(block_status[i] == BLOCK_FREE)
	{
		printf("\n Double Free or Freeing Unalocatted Memory \n");
		return;
	}

	if((unsigned char *)p >= memory_pool && (unsigned char *)p <= &memory_pool[POOL_SIZE - BLOCK_SIZE] && ((size_t)p - (size_t)memory_pool)%BLOCK_SIZE == 0 )
	{


		free_node * temp = head, *prev = NULL , *og = (free_node *)p;

		if(head == 0 || og < head)
		{
			head = og;
			og->next = temp;
			flag = 1;
		}

		while(flag == 0)
		{
			if(og < temp || temp == 0)
			{
				prev->next = og;
				og->next = temp;
				break;
			}

			prev = temp;
			temp = temp->next;
		}

		total_requested_memory -= block_status[i];
		total_available_memory += BLOCK_SIZE;  
		total_internal_fragmentation -= BLOCK_SIZE - block_status[i];
		block_status[i] = BLOCK_FREE;

		og->block_number = i;

		assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation);
		printf("\n [FREE] Block %d released \n",i);
	}
	else
	{
		printf("\n ERROR : Incorrect Memory Address \n");
		return ;
	}

}

void *pool_alloc(size_t size)
{
	if(size > BLOCK_SIZE)
	{
		printf("\n size is not in range ( 0 - 128) \n");
		return NULL;
	}


	if(head == NULL )
	{
		printf("\n No memory blocks are available \n");
		return NULL;
	}

	free_node * temp = head;
	head = head->next;

	int i = temp->block_number  ;

	block_status[i] = size;

	printf("\n [ALLOC] %zu bytes -> Block %d \n",size,i);

	total_requested_memory += size;
	total_available_memory -= BLOCK_SIZE;  
	total_internal_fragmentation += BLOCK_SIZE - size;

	assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation); // checks this case is true or false, if true continues execution , else print error message to stderr and terminate

	return temp;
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

}


void pool_init(void)
{

	total_requested_memory = 0;
	total_available_memory = POOL_SIZE;
	total_internal_fragmentation = 0;


	int i;
	head = (free_node *)&memory_pool;
	head->block_number = 0;

	free_node *temp=NULL, *prev = head;
	for(i=1 ; i < BLOCK_COUNT ; i++)
	{
		temp = (free_node *)&memory_pool[i * BLOCK_SIZE];
		prev->next = temp;
		temp->block_number = i;
		temp->next = 0;
		prev = temp;
	}

	for(int i=0 ; i < BLOCK_COUNT ; i++)
		block_status[i] = BLOCK_FREE; // block_status BLOCK_FREE means respected pool(memory block) is free , other values incidate the size of the perticular block

	printf("\n Memory Pool Initialized Successfully \n");       
} 





/*
   void pool_free(void * p)
   {
   if(p == NULL)
   {
   printf("\n Error : Null ptr \n");
   return ;
   }

   int i;

   for(i=0; i < BLOCK_COUNT ; i++)
   {
   if((&memory_pool[i*BLOCK_SIZE]) == p)
   {
   if( block_status[i] == BLOCK_FREE )
   {
   printf("\n ERROR : Double Free or Unallocaded Memory \n"); 
   return;
   }
   total_requested_memory -= block_status[i];
   total_available_memory += BLOCK_SIZE;  
   total_internal_fragmentation -= BLOCK_SIZE - block_status[i];
   block_status[i] = BLOCK_FREE;

   assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation);

   break;
   }
   }
   if(i<BLOCK_COUNT)
   printf("\n [FREE] Block %d released \n",i);
   else
   printf("\n ERROR : Incorrect Memory Address \n");
   }


   void *pool_alloc(size_t size)
   {
   if(size > BLOCK_SIZE)
   {
   printf("\n size is not in range ( 0 - 128) \n");
   return NULL;
   }
   int i;

   for(i=0 ; i < BLOCK_COUNT ; i++)
   if(block_status[i] == BLOCK_FREE)
   break;

   if(i >= BLOCK_COUNT)
   {
   printf("\n No memory blocks are available \n");
   return NULL;
   }

   block_status[i] = size;

   printf("\n [ALLOC] %zu bytes -> Block %d \n",size,i);

   total_requested_memory += size;
   total_available_memory -= BLOCK_SIZE;  
   total_internal_fragmentation += BLOCK_SIZE - size;

   assert(POOL_SIZE == total_requested_memory + total_available_memory + total_internal_fragmentation); // checks this case is true or false, if true continues execution , else print error message to stderr and terminate

   return &memory_pool[ i*BLOCK_SIZE ];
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
	/*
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

	   }


	   void pool_init(void)
	   {

	   total_requested_memory = 0;
	   total_available_memory = POOL_SIZE;
	   total_internal_fragmentation = 0;

	   for(int i=0 ; i < BLOCK_COUNT ; i++)
	   block_status[i] = BLOCK_FREE; // block_status BLOCK_FREE means respected pool(memory block) is free , other values incidate the size of the perticular block

	   printf("\n Memory Pool Initialized Successfully \n");       
	   } 

*/
