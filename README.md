# Embedded Memory Pool Allocator and Diagnostic Library

A fixed-block memory allocator in C designed for predictable memory usage in embedded systems. It uses a static memory pool and an intrusive singly linked free list without heap allocation in its core operations. Developed and tested on Linux using GCC.

## Features

- O(1) allocation and deallocation through the free list, with aligned block addresses.
- Detection of invalid requests, invalid pointers, double free, pool exhaustion and use before initialization.
- Memory usage statistics, internal fragmentation and peak reserved memory tracking.
- Outstanding allocation reporting. Debug builds (`POOL_DEBUG`) also track allocation file, line and function, and poison released memory with `0xEE`.

## Memory Pool Design

| Parameter | Value |
|---|---:|
| Block size | 128 bytes |
| Number of blocks | 8 |
| Managed pool capacity | 1,024 bytes |
| Supported request size | 1–128 bytes |

Each available block stores the next free-block pointer within its own memory. Allocation removes a block from the head of the free list. Deallocation returns the block to the head for reuse.

A request of 100 bytes reserves a complete 128-byte block, resulting in 28 bytes of internal fragmentation. Allocator metadata is stored separately, except for the next pointer inside free blocks.

## Project Files

| File | Description |
|---|---|
| `pool_lib.c` | Allocator and diagnostic functions |
| `pool.h` | Configuration, data structures and API declarations |
| `main.c` | Sample allocator usage |
| `test.c` | Automated unit tests |
| `benchmark.c` | Allocation performance comparison |
| `Makefile` | Build configuration |

## Build and Run

Requires GCC and GNU Make.

```bash
make
./allocator
./test
./benchmark
```

The demonstration and test targets enable `POOL_DEBUG`. The benchmark uses `-O2 -DNDEBUG` for an optimized build without assertions.

Use `make clean` to remove the generated executables.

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

Call `pool_init()` before using the allocator.

| Function | Purpose |
|---|---|
| `pool_init()` | Initialize the memory pool and free list |
| `pool_alloc(size)` | Allocate a memory block |
| `pool_free(ptr)` | Release a memory block |
| `pool_dump()` | Display block information and statistics |
| `pool_check_leaks()` | Report outstanding allocations |
| `pool_get_stats()` | Retrieve memory statistics |
| `pool_get_status()` | Retrieve the last operation status |
| `check_status()` | Display and clear the last operation status |

## Testing

All 19 unit tests passed on Linux. The test suite covers initialization, valid and invalid allocations, pool exhaustion, pointer validation, double-free detection, alignment, peak usage, outstanding allocations, free-list integrity and 10,000 repeated allocation/release cycles.

## Performance

The benchmark performs 1,000,000 allocation/free pairs per allocator, requesting 100 bytes each time.

| Allocator | Median CPU time (9 runs) |
|---|---:|
| Standard `malloc/free` | 10.081 ms |
| Custom `pool_alloc/free` | 5.243 ms |

In this workload, the pool allocator was **1.92× faster** with approximately **48% lower CPU time**. Measurements used `clock()` and compiler flags `-O2 -DNDEBUG`.

## Current Limitations

- Single-threaded allocator with a fixed 128-byte maximum request.
- Outstanding allocations and poisoned bytes are diagnostic information. Debug builds support memory poisoning, but do not automatically detect use-after-free accesses.

**Planned improvements:** thread safety and multiple block-size pools.
