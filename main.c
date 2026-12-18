
#include "header.h"

int main(void)
{
 
 /*** Initialise the Memory pool ***/
 pool_init();
 
 /*** Display individual block information ***/
 pool_dump();
 
 /** Allocate memory **/
 char * p = pool_alloc(100);
  
  if(p != NULL)
  {
  strcpy(p,"Memory Allocated successfully");
  printf("%s\n",p);
  }
   pool_dump();
 
 /** Deallocate memory **/
 pool_free(p);
 
  pool_dump();

}
