/* A moving average. Callers see the name of the type and nothing inside. */
#ifndef AVERAGE_H
#define AVERAGE_H
#include <stddef.h>

/* [interface] */
typedef struct average average_t;

average_t *average_create(size_t window);       /* NULL on failure */
void average_add(average_t *a, long value);
long average_value(const average_t *a);         /* 0 while empty */
void average_destroy(average_t *a);             /* accepts NULL */
/* [/interface] */

#endif
