
#include "header.h"

int main(void)
{

	/*** Initialise the Memory pool ***/
	pool_init();
	
	check_status();

	/*** Display individual block information ***/
	pool_dump();
	check_status();
	/*** Allocate memory ***/
	void *p[8];
	for(int i=0; i < BLOCK_COUNT ; i++)
	p[i] = pool_alloc(100);

	if(p[0] != NULL)
	{
		strcpy(p[0],"Memory Allocated successfully");
		printf("%s\n",(char *)p[0]);
	}
	pool_dump();
pool_check_leaks();
	/*** Deallocate memory ***/
	for(int i=0; i< BLOCK_COUNT ; i++)
	pool_free(p[i]);
	
	pool_dump();
	
	p[0] = pool_alloc(100);
	p[4] = pool_alloc(100);

	pool_dump();
pool_check_leaks();	
	pool_free(p[0]);
	pool_free(p[4]);
	pool_free(p[5]);
	pool_free(p[0]);
		check_status();
	pool_dump();

pool_check_leaks();
	
	pool_alloc(100);
	
		check_status();
	pool_dump();
	pool_check_leaks();
	check_status();
}
