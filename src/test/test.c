#include "wbba.h"

#include <stdio.h>

int main(void)
{
    const char* cheese_str = "cheese";
    const char* ab_str = "ab";
    wbba_pool_t pool[1024];
    wbba_pool_t* poolp = NULL;
    wbba_pool_t* a = NULL;
    wbba_pool_t* b = NULL;
    unsigned int i = 00;

    poolp = wbba_init(pool, sizeof(pool));
    if (poolp == NULL)
    {
        puts("Initing pool failed");
        return 1;
    }

    a = wbba_malloc(pool, 20);
    if (a == NULL)
    {
        puts("Allocating a failed");
        return 1;
    }

    for (i = 0; i < 7; i++)
        *((char*)a + i) = cheese_str[i];

    for (i = 0; i < 7; i++)
    {
        if (*((char*)a + i) != cheese_str[i])
        {
            puts("a does not match cheese_str");
            return 1;
        }
    }

    puts(a);

    b = wbba_malloc(pool, 5);
    if (b == NULL)
    {
        puts("Allocating b failed");
        return 1;
    }

    b = wbba_realloc(pool, b, 25);
    if (b == NULL)
    {
        puts("Reallocing b failed");
        return 1;
    }

    for (i = 0; i < 3; i++)
        *((char*)b + i) = ab_str[i];

    for (i = 0; i < 3; i++)
    {
        if (*((char*)b + i) != ab_str[i])
        {
            puts("b does not match ab_str");
            return 1;
        }
    }

    puts(b);

    wbba_free(pool, a);
    wbba_free(pool, b);

    puts("All tests passed");

    return 0;
}
