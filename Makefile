all: allocator test benchmark

allocator: pool_lib.c main.c pool.h
	gcc -g -DPOOL_DEBUG pool_lib.c main.c -o allocator

test: pool_lib.c test.c pool.h
	gcc -g -DPOOL_DEBUG pool_lib.c test.c -o test

benchmark: pool_lib.c benchmark.c pool.h
	gcc -O2 -DNDEBUG pool_lib.c benchmark.c -o benchmark

clean:
	rm -f allocator test benchmark

.PHONY: all clean
