#ifndef __WBBA__
#define __WBBA__

#include <stddef.h>

char* wbba_init(char* pool, size_t size);
void* wbba_malloc(char* pool, size_t size);
void wbba_free(char* pool, void* ptr);
void* wbba_realloc(char* pool, void* ptr, size_t size);

#endif /* __WBBA__ */
