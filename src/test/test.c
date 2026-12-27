#include <stdio.h>
#include <string.h>

#include "wbba.h"

int main(void)
{
    char pool[1024];
    char* a;
    char* b;

    wbba_init(pool, sizeof(pool));

    a = wbba_malloc(pool, 20);
    b = wbba_malloc(pool, 5);

    strcpy(a, "cheese");
    strcpy(b, "ab");

    printf("%s, %s\n", a, b);

    wbba_free(pool, a);
    wbba_free(pool, b);

    return 0;
}
