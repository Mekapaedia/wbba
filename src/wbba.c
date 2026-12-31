#include "wbba.h"

#define MIN_SIZE 3
#define MAX_SIZE 30
#define pow2(x) (1UL << (x))
#define treebits(x) (pow2(x - MIN_SIZE)-1)
#define treebytes(x) ((treebits(x) + (8 - (treebits(x) % 8)) + 8) >> 3)
#define totalbytes(x) (pow2(x) + treebytes(x))
#define poolsetheader(pool, size) *(pool) = (((size) - MIN_SIZE) << 1)
#define poolsetnext(pool, next) *(pool) |= ((next) & 1)
#define poolsize(pool) ((*(pool) >> 1) + MIN_SIZE)
#define poolbytes(pool) (1UL << poolsize(pool))
#define poolnext(pool) (*(pool) & 1)
#define pooltotalbytes(pool) (totalbytes(poolsize(pool)))
#define nextpool(pool) ((pool) + pooltotalbytes(pool))
#define treeoffset(pool_size, size, block) (pow2((pool_size) - (size)) - 1 + (block))
#define treebyteoffset(pool_size, size, block) (treeoffset(pool_size, size, block) >> 3)
#define treebitoffset(pool_size, size, block) (treeoffset(pool_size, size, block) - (treebyteoffset(pool_size, size, block) << 3))
#define blockalloced(pool, size, block) ((*(pool + treebyteoffset(poolsize(pool), size, block) + 1) >> treebitoffset(poolsize(pool), size, block)) & 1)
#define blockaddralloced(addr) (blockalloced((addr).pool, (addr).size, (addr).block))
#define blockchildrenfree(pool, size, block) (!blockalloced(pool, (size)-1, (block) << 2) && !blockalloced(pool, (size)-1, ((block) << 2) + 1))
#define blockaddrchildrenfree(addr) (blockchildrenfree((addr).pool, (addr).size, (addr).block))
#define allocblock(pool, size, block) (*(pool + treebyteoffset(poolsize(pool), size, block) + 1) |= (1 << treebitoffset(poolsize(pool), size, block)))
#define freeblock(pool, size, block) (*(pool + treebyteoffset(poolsize(pool), size, block) + 1) &= ~(1 << treebitoffset(poolsize(pool), size, block)))
#define freeaddrblock(addr) (freeblock((addr).pool, (addr).size, (addr).block))
#define startblock(pool, size, block) ((pool) + treebytes(poolsize(pool)) + (block) * pow2(size))
#define startaddrblock(addr) (startblock((addr).pool, (addr).size, (addr).block))
#define MIN_BYTES (totalbytes(MIN_SIZE))

wbba_pool_t* wbba_init(wbba_pool_t* pool, wbba_size_t size)
{
    if (pool == NULL || size < MIN_BYTES)
        return NULL;
    do
    {
        wbba_size_t i = MIN_SIZE;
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

void wbba_find_free(wbba_block_addr_t* block_addr, wbba_size_t size)
{
    wbba_pool_t* smallest_pool = NULL;
    wbba_block_size_t block_size = 0;
    wbba_block_id_t block = 0;

    if (block_addr == NULL || block_addr->pool == NULL)
    {
        return;
    }
    else if (size == 0 || size > poolbytes(block_addr->pool))
    {
        block_addr->pool = NULL;
        return;
    }

    while (1)
    {
        if (size <= poolbytes(block_addr->pool))
        {
            wbba_block_id_t blocks = 1;

            block_size = 0;
            for (block_size = poolsize(block_addr->pool); block_size >= MIN_SIZE; block_size--)
            {
                block = 0;
                if (pow2(block_size) < size)
                    break;

                for (block = 0; block < blocks; block++)
                {
                    if (!blockalloced(block_addr->pool, block_size, block))
                    {
                        if (smallest_pool == NULL || block_size < block_addr->size)
                        {
                            /* This is kinda confusing but
                                1. If the block size is smallest than the biggest available size
                                2. And our parent is allocated
                                3. And we are the first child (our sibling would be odd)
                                4. And our sibling *isn't* allocated

                                This means our parent is the allocated leaf, so don't
                                try to allocate inside an allocated block

                                This is required because we only hold the size of the
                                largest block, and only have one bit for each possible
                                block allocation.
                            */

                            if (block_size < poolsize(block_addr->pool)
                            && blockalloced(block_addr->pool, block_size+1, block >> 1)
                            && block % 2 == 0
                            && !blockalloced(block_addr->pool, block_size, block+1))
                                goto skip_children;

                            smallest_pool = block_addr->pool;
                            block_addr->size = block_size;
                            block_addr->block = block;
                            break;
                        }
                        else if (block_size == block_addr->size)
                        {
                            break;
                        }
                    }
                }
                blocks <<= 1;
            }
        }

    /* Forgive me father for I have sinned (but saved a byte of stack memory so it's okay) */
    skip_children:

        if (!poolnext(block_addr->pool))
            break;
        block_addr->pool = nextpool(block_addr->pool);
    }

    if (smallest_pool)
        block_addr->pool = smallest_pool;
    else
        block_addr->pool = NULL;
}

void wbba_alloc_addr(wbba_block_addr_t* block_addr)
{
    wbba_block_id_t block = 0;
    wbba_block_size_t size = 0;

    if (block_addr == NULL || block_addr->pool == NULL)
        return;

    block = block_addr->block;
    size = block_addr->size;
    for (size = block_addr->size; size <= poolsize(block_addr->pool); size++)
    {
        allocblock(block_addr->pool, size, block);
        block >>= 1;
    }
}

wbba_alloc_t* wbba_malloc(wbba_pool_t* pool, wbba_size_t size)
{
    wbba_block_addr_t block_addr = {NULL, 0, 0};

    if (pool == NULL)
        return NULL;

    block_addr.pool = pool;

    wbba_find_free(&block_addr, size);
    if (block_addr.pool != NULL)
    {
        wbba_alloc_addr(&block_addr);
        return startaddrblock(block_addr);
    }

    return NULL;
}

wbba_alloc_t* wbba_calloc(wbba_pool_t* pool, wbba_size_t num, wbba_size_t size)
{
    wbba_pool_t* ret = NULL;

    if (pool == NULL)
        return NULL;

    ret = wbba_malloc(pool, num * size);
    if (ret)
    {
        wbba_size_t offset = 0;
        for (offset = 0; offset < size; size++)
            *(ret + offset) = 0;
    }

    return ret;
}

void wbba_find_alloced(wbba_block_addr_t* block_addr, wbba_alloc_t* ptr)
{
    if (block_addr == NULL || block_addr->pool == NULL)
    {
        return;
    }
    else if (ptr == NULL)
    {
        block_addr->pool = NULL;
        return;
    }

    while (1)
    {
        wbba_block_id_t blocks = 1;

        for (block_addr->size = poolsize(block_addr->pool); block_addr->size >= MIN_SIZE; block_addr->size--)
        {
            for (block_addr->block = 0; block_addr->block < blocks; block_addr->block++)
            {
                if ((wbba_pool_t*)ptr == startaddrblock(*block_addr)
                && blockaddralloced(*block_addr)
                && (block_addr->size == MIN_SIZE || blockaddrchildrenfree(*block_addr)))
                    return;
            }
            blocks <<= 1;
        }
        if (!poolnext(block_addr->pool))
            break;
        block_addr->pool = nextpool(block_addr->pool);
    }

    block_addr->pool = NULL;
}

void wbba_free_addr(wbba_block_addr_t* block_addr)
{
    wbba_block_id_t block = 0;
    wbba_block_size_t size = 0;

    if (block_addr == NULL || block_addr->pool == NULL)
        return;

    freeaddrblock(*block_addr);
    size = block_addr->size + 1;
    block = block_addr->block >> 1;
    while (size <= poolsize(block_addr->pool) && blockchildrenfree(block_addr->pool, size, block))
    {
        freeblock(block_addr->pool, size, block);
        size++;
        block >>= 1;
    }
}

void wbba_free(wbba_pool_t* pool, wbba_alloc_t* ptr)
{
    wbba_block_addr_t block_addr = {NULL, 0, 0};

    if (pool == NULL || ptr == NULL)
        return;

    block_addr.pool = pool;

    wbba_find_alloced(&block_addr, ptr);
    if (block_addr.pool != NULL)
        wbba_free_addr(&block_addr);
}

wbba_alloc_t* wbba_realloc(wbba_pool_t* pool, wbba_alloc_t* ptr, wbba_size_t size)
{
    wbba_block_addr_t orig_addr = {NULL, 0, 0};
    wbba_block_addr_t new_addr = {NULL, 0, 0};

    if (pool == NULL)
        return NULL;
    else if (ptr == NULL)
        return wbba_malloc(pool, size);

    orig_addr.pool = pool;

    wbba_find_alloced(&orig_addr, ptr);
    if (orig_addr.pool == NULL)
        return NULL;

    wbba_free_addr(&orig_addr);
    if (size > 0)
    {
        wbba_pool_t* ret;
        wbba_size_t offset = 0;

        new_addr.pool = pool;
        wbba_find_free(&new_addr, size);
        if (new_addr.pool == NULL)
        {
            wbba_alloc_addr(&orig_addr);
            return NULL;
        }
        wbba_alloc_addr(&new_addr);
        ret = startaddrblock(new_addr);
        for (offset = 0; offset < pow2(orig_addr.size); offset++)
            *(ret + offset) = *((wbba_pool_t*)ptr + offset);
        return ret;
    }

    return NULL;
}

