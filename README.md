# Overview

This project implements a custom dynamic memory allocator that operates on a fixed 4096-byte static array, simulating a bare-metal heap environment. It is useful for understanding memory management internals on resource-constrained embedded targets where standard library allocators may be unavailable or too heavy.

### Features

- **First-fit allocation** with 8-byte alignment enforcement
- **Block splitting** to minimize internal fragmentation
- **Coalescing** of adjacent free blocks on every `free()` call
- **Reallocation** (`my_realloc`) with in-place resize when possible
- **Bounds checking** on `free()` to catch out-of-range pointers
- **Usage statistics** tracking (allocation count, freed bytes, leak detection)
- **Heap dump** utility for runtime inspection of block layout

## Architecture

```
+----------+----------+----------+------------------+
| Header_0 | Data_0   | Header_1 | Data_1   | ...   |
| (24B)    | (N bytes)| (24B)    | (M bytes)|       |
+----------+----------+----------+----------+-------+
           ^                     ^
           returned by           returned by
           my_malloc()           my_malloc()
```

Each block consists of a `block_header_t` (containing size, free flag, and next pointer) followed by the usable data region. Headers are aligned to 8-byte boundaries to avoid unaligned access faults on ARM Cortex-M and similar architectures.

### Allocation Strategy

The allocator uses **first-fit search** — it walks the block list linearly and returns the first free block that satisfies the requested size. If the selected block is significantly larger than needed, it is **split** into an allocated portion and a new free block.

### Fragmentation Handling

On every call to `my_free()`, the allocator performs a **forward coalescing pass**, merging any adjacent free blocks into a single larger block. This prevents the heap from degrading into many small unusable fragments over time.

## API Reference

| Function | Description |
|----------|-------------|
| `void my_init(void)` | Initialize the heap. Must be called before any allocation. |
| `void *my_malloc(size_t size)` | Allocate `size` bytes. Returns `NULL` on failure. |
| `void my_free(void *ptr)` | Free a previously allocated block. |
| `void *my_realloc(void *ptr, size_t new_size)` | Resize an allocation. Copies data if block must move. |
| `void my_heap_dump(void)` | Print the current block list (address, size, status). |
| `void my_print_stats(void)` | Print allocation/free counters and leak warnings. |

## Build & Run

**Requirements:** GCC (or any C11-compatible compiler), Make

```
make run
```

Manual build:
```
gcc -Wall -Wextra -std=c11 -o test_allocator allocator.c test_allocator.c
./test_allocator
```

### Sample Output

```
testing custom allocator

allocated 3 blocks OK

Heap blocks:
  0: [0x...] 104 bytes, used
  1: [0x...] 200 bytes, used
  2: [0x...] 56 bytes, used
  3: [0x...] 3672 bytes, free

freed c (adjacent to b), checking coalesce...

Heap blocks:
  0: [0x...] 104 bytes, used
  1: [0x...] 3960 bytes, free

done, all tests passed
```

## Testing

The test suite (`test_allocator.c`) covers:

- Basic allocation and data integrity (read-back verification)
- Free and coalescing of adjacent blocks
- Reuse of merged free space
- Edge cases: `malloc(0)`, `free(NULL)`, oversized allocation
- `realloc`: grow, shrink, `realloc(NULL, n)`, `realloc(ptr, 0)`
- Final heap state validation (single coalesced free block)
- Leak detection via alloc/free counter comparison

All tests use `assert()` for validation.

## Project Structure

```
memory_allocator/
├── allocator.h          # Public API declarations
├── allocator.c          # Allocator implementation
├── test_allocator.c     # Test suite
├── Makefile             # Build configuration
└── .gitignore
```

## Design Decisions

- **First-fit over best-fit**: Chosen for simplicity and O(n) time per allocation. Best-fit would reduce fragmentation but requires scanning the entire list on every call.
- **Immediate coalescing**: Free blocks are merged on every `my_free()` call rather than deferring it (lazy coalescing), keeping the implementation straightforward at the cost of slightly higher per-free overhead.
- **Split threshold**: Blocks are only split if the remainder exceeds `HEADER_SIZE + ALIGNMENT`, preventing the creation of unusably small fragments.
- **Static heap**: No `sbrk`/`mmap` — the entire heap is a compile-time array, making this suitable for bare-metal or RTOS environments with no MMU.

## Limitations & Future Work

- No thread safety — would need a mutex or spinlock around allocator state for concurrent use
- Forward-only coalescing — backward merging requires boundary tag footers (O(1) lookup) which are not implemented
- No double-free detection — a magic number in the header could catch this
- Fixed heap size — could be extended with a secondary buffer or chained heap regions
