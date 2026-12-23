#include"pool.h"
#include<time.h>
#include<stdio.h>
#include<stdlib.h>

#define ITERATIONS 1000000

int main(void)
{

	void * volatile p = NULL;
	clock_t start, end;


	/*** Standard allocator ***/

	start = clock();

	for(int i = 0; i < ITERATIONS ; i++)
	{
		p = malloc(100);

		if(p == NULL)
		{
			printf("RETRUN : ON MALLOC \n ");
			return EXIT_FAILURE;
		}

		free(p);
	}

	end = clock();

	printf("malloc/free : %lf seconds \n ",(double)(end - start) / CLOCKS_PER_SEC);


	/*** Custom allocator ***/

	pool_init();

	start = clock();

	for(int i = 0; i < ITERATIONS ; i++)
	{
		p = pool_alloc(100);

		if(p == NULL)
		{
			printf("RETRUN : ON POOL \n");
			return EXIT_FAILURE;
		}

		pool_free(p);
	}

	end = clock();

	printf("pool_alloc/free : %lf seconds \n ",(double)(end - start) / CLOCKS_PER_SEC);

	return EXIT_SUCCESS;
}
