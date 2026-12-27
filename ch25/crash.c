/* A crash to examine with a core dump. */
#include <stdio.h>

struct reading { const char *name; int value; };

/* [crash] */
static int scale(const struct reading *r, int factor)
{
    return r->value * factor;           /* r may be NULL */
}

static int report(const struct reading *table, int n, int wanted)
{
    const struct reading *found = NULL;
    for (int i = 0; i < n; i++)
        if (table[i].value == wanted)
            found = &table[i];
    return scale(found, 10);
}
/* [/crash] */

int main(void)
{
    static const struct reading t[] = { { "a", 1 }, { "b", 2 } };
    printf("%d\n", report(t, 2, 3));
    return 0;
}
