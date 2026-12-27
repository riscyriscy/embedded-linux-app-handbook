#include <stdio.h>
#include <stdlib.h>
#include "average.h"

/* [private] */
struct average {
    size_t window, used, next;
    long sum;
    long value[];               /* window entries follow the structure */
};

average_t *average_create(size_t window)
{
    if (window == 0 || window > 4096)
        return NULL;
    average_t *a = calloc(1, sizeof *a + window * sizeof a->value[0]);
    if (a)
        a->window = window;
    return a;
}

void average_add(average_t *a, long value)
{
    if (a->used == a->window)
        a->sum -= a->value[a->next];
    else
        a->used++;
    a->value[a->next] = value;
    a->sum += value;
    a->next = (a->next + 1) % a->window;
}
/* [/private] */

long average_value(const average_t *a)
{
    return a->used ? a->sum / (long)a->used : 0;
}

void average_destroy(average_t *a)
{
    free(a);
}

/* A caller, using only what the header declares. */
int main(void)
{
    average_t *a = average_create(3);
    if (!a)
        return EXIT_FAILURE;

    for (long v = 10; v <= 60; v += 10) {
        average_add(a, v);
        printf("added %ld, average %ld\n", v, average_value(a));
    }
    average_destroy(a);
    return 0;
}
