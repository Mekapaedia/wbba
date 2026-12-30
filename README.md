# WBBA

## Widdle Buddy Block Allocator

WBBA is a small buddy block allocator, designed to be used in small systems with fixed blocks of memory.
It's probably not optimal, but it is small and simple.

Usage is fairly straightforward. The standard malloc/free interface is used, but with an init step.

See `src/tests/test.c` for an example, but as an overview:

```
{
    #include "wbba.h"

    #define POOL_SIZE 1024

    wbba_pool_t* pool[POOL_SIZE]; /* Preallocated block of usable mem */
    wbba_pool_t* poolp; /* Optional - check for init failure */
    wbba_alloc_t* a = NULL;
    void* b = NULL;

    /* wbba_alloc_t is defined to void, so either should work. */

    poolp = wbba_init(pool, POOL_SIZE);
    if (poolp == NULL)
        return 1; /* Failed to init */

    a = wbba_malloc(pool, 15); /* Attempt to malloc 15 bytes */
    if (a == NULL) /* null pointer check as normal */
        return 1;
    ..
    b = wbba_calloc(pool, 1, 15); /* calloc also works */
    ..

    b = wbba_realloc(pool, b, 25); /* relloc is also supported */

    ..
    wbba_free(a);
    wbba_free(b); /* Always free! */
}
```

Run `make tests` to make it work.

## Requirements

Should work with any C89 compiler. In the future, I hope to add K&R compatibility.

## Design

Design seems like a big work for this, but this is a very simple best-fit buddy allocator. The accounting looks like:

```
bits:   0    1-7  (SIZE-MIN_SIZE)^2)-1
fields: |next|size|tree_nodes          |blocks|...|next pool|

next: has next pool
size: pool size
tree_nodes: 1 bit for each possible block
blocks: where memory is actually allocated
next_pool: the same for the next pool
```

Pools are power-of-two, and there are as many pools as fit in the block, allocating in descending order.
Since there is accounting overhead, the maximum block size for something like 1024 bytes is 512, the next
largest power of two. The fit is generally good, with 1.5%-3% overhead from the accounting, though that
does mean that a porition is in quite small blocks (default minimum is 8 bytes).

