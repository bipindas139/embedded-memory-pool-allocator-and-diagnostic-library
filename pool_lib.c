#include "header.h"

static unsigned char block_status[BLOCK_COUNT];
static unsigned char memory_pool[ POOL_SIZE ];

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
   block_status[i] = 0;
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
  if(size > 128 || size < 0)
  {
    printf("\n size is not in range ( 0 - 128) \n");
    return NULL;
  }
  int i;
  
  for(i=0 ; i < BLOCK_COUNT ; i++)
  if(block_status[i] == 0)
  break;
  
  if(i >= BLOCK_COUNT)
  {
  printf("\n No memory blocks are available \n");
  return NULL;
  }
  
  block_status[i] = 1;
  
  printf("\n [ALLOC] %lu bytes -> Block %d \n",size,i);
  
  return &memory_pool[ i*BLOCK_SIZE ];
} 













void pool_init(void)
{
 
 for(int i=0 ; i < BLOCK_COUNT ; i++)
        block_status[i] = 0; // block_status zero means respected pool(memory block) is free , one means allocated
        
 printf("\n Memory Pool Initialized Successfully \n");       
} 

void pool_dump(void)
{
/* 
Total Memory     : 1024 bytes
Block Size       : 128 bytes
Total Blocks     : 8
Available Blocks : 8
Blocks In Use    : 0

Block   Address       Status
--------------------------------
0       0x1000        FREE
1       0x1080        FREE
2       0x1100        FREE
3       0x1180        FREE
4       0x1200        FREE
5       0x1280        FREE
6       0x1300        FREE
7       0x1380        FREE
*/

printf("\n Total Memory     : %u bytes \n",POOL_SIZE);
printf(" Block Size       : %u bytes \n",BLOCK_SIZE);
int a=0,f=0;

for(int i=0 ; i < BLOCK_COUNT ; i++)
block_status[i] == 0 ? f++ : a++;

printf(" Total Blocks     : %u \n",BLOCK_COUNT);
printf(" Available Blocks : %u \n",f);
printf(" Blocks In Use    : %u \n",a);

printf("\n Block       Address        Status\n");
printf("------------------------------------\n");

for(int i=0 ; i < BLOCK_COUNT ; i++)
printf("  %d      %p      %s \n",i,&memory_pool[i*BLOCK_COUNT],block_status[i] == 0 ? "FREE" : "OCCUPIED");

}


