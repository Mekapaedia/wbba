#ifndef __WBBA__ALLOC_H__
#define __WBBA__ALLOC_H__

#ifdef WBBA_USE_SIZE_T
#include <stddef.h>
#define wbba_size_t size_t
#else
#define wbba_size_t unsigned long
#endif

#ifndef NULL
#define NULL ((void*)0)
#endif

#define wbba_pool_t char
#define wbba_block_id_t unsigned int
#define wbba_block_size_t unsigned char
#define wbba_alloc_t void

/* Public interface */
wbba_pool_t* wbba_init(wbba_pool_t* pool, wbba_size_t size);
wbba_alloc_t* wbba_malloc(wbba_pool_t* pool, wbba_size_t size);
wbba_alloc_t* wbba_calloc(wbba_pool_t* pool, wbba_size_t num, wbba_size_t size);
void wbba_free(wbba_pool_t* pool, wbba_alloc_t* ptr);
wbba_alloc_t* wbba_realloc(wbba_pool_t* pool, wbba_alloc_t* ptr, wbba_size_t size);

/* Internal functions */
typedef struct _wbba_block_addr_t
{
    wbba_pool_t* pool;
    wbba_block_size_t size;
    wbba_block_id_t block;
}
wbba_block_addr_t;

void wbba_find_alloced(wbba_block_addr_t* block_addr, wbba_alloc_t* ptr);
void wbba_free_addr(wbba_block_addr_t* block_addr);
void wbba_find_free(wbba_block_addr_t* block_addr, wbba_size_t size);
void wbba_alloc_addr(wbba_pool_t* pool, wbba_size_t size, wbba_block_id_t block);

#endif /* __WBBA__ALLOC_H__ */
