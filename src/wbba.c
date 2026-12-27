#include "wbba.h"

#include <stdio.h>

#define MIN_SIZE 3
#define MAX_SIZE 30
#define pow2(x) (1UL << (x))
#define treebits(x) (pow2(x - MIN_SIZE)-1)
#define treebytes(x) ((treebits(x) + (8 - (treebits(x) % 8)) + 8) >> 3)
#define totalbytes(x) (pow2(x) + treebytes(x))
#define poolsetheader(pool, size) *(pool) = (((size) - MIN_SIZE) << 1)
#define poolsetnext(pool, next) *(pool) |= ((next) & 1)
#define poolsize(pool) ((*(pool) >> 1) + MIN_SIZE)
#define poolbytes(pool) (1 << poolsize(pool))
#define poolnext(pool) (*(pool) & 1)
#define pooltotalbytes(pool) (totalbytes(poolsize(pool)))
#define nextpool(pool) ((pool) + pooltotalbytes(pool))
#define treeoffset(pool_size, size, block) (pow2((pool_size) - (size)) - 1 + (block))
#define treebyteoffset(pool_size, size, block) (treeoffset(pool_size, size, block) >> 3)
#define treebitoffset(pool_size, size, block) (treeoffset(pool_size, size, block) - (treebyteoffset(pool_size, size, block) << 3))
#define blockalloced(pool, size, block) ((*(pool + treebyteoffset(poolsize(pool), size, block) + 1) >> treebitoffset(poolsize(pool), size, block)) & 1)
#define allocblock(pool, size, block) (*(pool + treebyteoffset(poolsize(pool), size, block) + 1) |= (1 << treebitoffset(poolsize(pool), size, block)))
#define startblock(pool, size, block) ((pool) + treebytes(poolsize(pool)) + (block) * pow2(size))
#define endblock(pool, size, block) (startblock(pool, size, block) + pow2(size) - 1)
#define MIN_BYTES (totalbytes(MIN_SIZE))

char* wbba_init(char* pool, size_t size)
{
    if (pool == NULL || size < MIN_BYTES)
        return NULL;
    do
    {
        size_t i = MIN_SIZE;
        for (i = MIN_SIZE; i < MAX_SIZE; i++)
        {
            if (totalbytes(i + 1) > size)
                break;
        }
        poolsetheader(pool, i);
        i = totalbytes(i);
        size -= i;
        poolsetnext(pool, size > MIN_BYTES);
        pool++;
        i--;
        while (i)
        {
            *pool = 0;
            pool++;
            i--;
        }
    }
    while (size >= MIN_BYTES);

    return pool;
}

void* wbba_malloc(char* pool, size_t size)
{
    char* smallest_pool = NULL;
    unsigned char smallest_size = 0;
    unsigned int smallest_block = 0;
    unsigned char block_size = 0;
    unsigned int block = 0;

    if (pool == NULL || size == 0 || size > poolbytes(pool))
        return NULL;

    while (1)
    {
        if (size <= poolbytes(pool))
        {
            block_size = 0;
            unsigned int blocks = 1;
            char skip_children = 0;
            for (block_size = poolsize(pool); block_size >= MIN_SIZE; block_size--)
            {
                block = 0;
                if (pow2(block_size) < size)
                    break;

                for (block = 0; block < blocks; block++)
                {
                    if (!blockalloced(pool, block_size, block))
                    {
                        if (smallest_pool == NULL || block_size < smallest_size)
                        {
                            if (block_size < poolsize(pool) && blockalloced(pool, block_size+1, block >> 1) && block % 2 == 0 && !blockalloced(pool, block_size, block+1))
                            {
                                printf("%u, %u, %u\n",  block_size, block, block+1);
                                skip_children = 1;
                                break;
                            }
                            smallest_pool = pool;
                            smallest_size = block_size;
                            smallest_block = block;
                            break;
                        }
                        else if (block_size == smallest_size)
                        {
                            break;
                        }
                    }
                }
                if (skip_children)
                    break;
                blocks <<= 1;
            }
        }
        if (!poolnext(pool))
            break;
        pool = nextpool(pool);
    }

    if (!smallest_pool)
        return NULL;


    block = smallest_block;
    for (block_size = smallest_size; block_size <= poolsize(smallest_pool); block_size++)
    {
        allocblock(smallest_pool, block_size, block);
        block >>= 1;
    }

    return startblock(smallest_pool, smallest_size, smallest_block);
}

void wbba_free(char* pool, void* ptr)
{
    printf("Freeing 0x%lu\n", (unsigned long)ptr);
}

void* wbba_realloc(char* pool, void* ptr, size_t size)
{
    return NULL;
}
