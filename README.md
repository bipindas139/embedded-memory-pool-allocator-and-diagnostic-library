# Embedded Memory Pool Allocator and Diagnostic Library

A fixed-block memory allocator in C that allocates 128-byte blocks from a static memory pool without using the heap in its core operations. Developed and tested on Linux with GCC.

## Why fixed blocks?

General-purpose memory allocation can suffer from fragmentation and variable execution time. A fixed-block pool provides predictable memory usage, avoids external fragmentation for supported requests and performs allocation and release in constant time.

## Design

| Parameter | Value |
| --- | --- |
| Block size | 128 bytes |
| Number of blocks | 8 |
| Pool capacity | 1,024 bytes |
| Request size | 1–128 bytes |
| Alignment | `alignof(max_align_t)` |

Free blocks form a singly linked list. The next pointer is stored inside each free block, so separate list nodes are not required. Allocation removes the head of the list, and release returns the block to the head for reuse. Other allocator metadata is stored separately from the pool.

Each request reserves one full block. A 100-byte request therefore results in 28 bytes of internal fragmentation.

**Double-free detection:** The `block_status` array stores the requested size of each allocated block and `BLOCK_FREE` (-1) for each free block. Before releasing a block, the allocator validates its address and checks its status. If the block is already free, the operation is rejected with `POOL_DOUBLE_FREE`.

## Diagnostics

- Reports invalid sizes, invalid pointers, NULL pointers, double free, pool exhaustion and use before initialization.
- Tracks requested, reserved and available memory, internal fragmentation and peak reserved memory.
- Counts allocation requests, successful allocations, failures, releases, double-free errors and invalid-pointer errors.
- Reports outstanding allocations.
- With `POOL_DEBUG`, records the file, line and function of each allocation and fills released blocks with `0xEE`, except for the bytes subsequently used by the free-list pointer.

## Build and run

Requires GCC and GNU Make.

```sh
make
./allocator
./test
./benchmark
make clean
```

The demonstration and tests use `POOL_DEBUG`. The benchmark uses `-O2 -DNDEBUG`, without debug tracking, poisoning or assertions.

## Usage

```c
#include "pool.h"

int main(void)
{
    pool_init();

    unsigned char *data = pool_alloc(100);
    if (data == NULL)
        return 1;

    data[0] = 0xAA;
    pool_dump();

    pool_free(data);
    pool_check_leaks();
    return 0;
}
```

Sample `pool_dump()` output (excerpt):

```text
 Total Memory     : 1024 bytes
 Block Size       : 128 bytes
 Total Blocks     : 8
 Available Blocks : 7
 Blocks In Use    : 1

 Total Requested Memory       : 100 bytes
 Total Reserved Memory        : 128 bytes
 Total Available Memory       : 896 bytes
 Total Internal Fragmentation : 28 bytes
 Peak Reserved Memory         : 128 bytes

 Memory Utilization     : 12.50%
```

## API

| Function | Purpose |
| --- | --- |
| `pool_init()` | Initialize the pool and free list |
| `pool_alloc(size)` | Allocate a block |
| `pool_free(ptr)` | Release a block |
| `pool_dump()` | Display block state and statistics |
| `pool_check_leaks()` | Report outstanding allocations |
| `pool_get_stats()` | Retrieve memory statistics |
| `pool_get_status()` | Retrieve the last operation status |
| `check_status()` | Print and clear the last operation status |
| `get_block_status()` | Read block status for diagnostics |

Call `pool_init()` before using the allocator. Do not reinitialize the pool while allocations are still in use.

## Tests

All 19 unit tests passed on Linux. They cover initialization, valid and invalid requests, exhaustion, pointer validation, double-free detection, alignment, peak usage, outstanding allocation counts, free-list integrity and 10,000 allocation/release cycles.

## Benchmark

The benchmark performs 1,000,000 allocation/free pairs of 100 bytes each. The following results are the median CPU times of nine runs, measured using `clock()` on Linux with GCC and `-O2 -DNDEBUG`.

| Allocator | Median CPU time |
| --- | ---: |
| `malloc` / `free` | 10.081 ms |
| `pool_alloc` / `pool_free` | 5.243 ms |

The pool allocator achieved a 1.92× speedup with approximately 48% lower CPU time in this workload.

These results are specific to this fixed-size allocation pattern and host system. They do not establish performance on a microcontroller or under mixed allocation workloads.

## Files

| File | Contents |
| --- | --- |
| `pool.h` | Configuration, data structures and API |
| `pool_lib.c` | Allocator and diagnostics |
| `main.c` | Usage demonstration |
| `test.c` | Unit tests |
| `benchmark.c` | Performance comparison |
| `Makefile` | Build rules |

## Limitations

- Single-threaded implementation; not designed for concurrent or interrupt-context access.
- One fixed block size, with a maximum request of 128 bytes.
- Memory poisoning does not automatically detect use-after-free.
- Accessing free-list metadata through structure pointers into the static byte array has a strict C effective-type portability limitation.
- Tested on Linux, not on embedded hardware.

Planned improvements: thread safety, multiple block sizes and portable free-list metadata access.
