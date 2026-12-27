/* The only part of the acquisition service that knows about hardware. */
#ifndef HAL_H
#define HAL_H
#include <stdint.h>

/* [hal] */
struct sensor {
    void *ctx;
    int (*read_milli_c)(void *ctx, int32_t *out);     /* 0 or -1 */
};
/* [/hal] */

/* [sim] */
struct sim_sensor { int32_t value; int step; };

static inline int sim_read(void *ctx, int32_t *out)
{
    struct sim_sensor *s = ctx;
    s->value += s->step;
    if (s->value > 23000 || s->value < 20000)
        s->step = -s->step;
    *out = s->value;
    return 0;
}
/* [/sim] */
#endif
