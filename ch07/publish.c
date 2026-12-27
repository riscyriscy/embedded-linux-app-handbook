/* Publishing a new configuration to a reader with release and acquire. */
#include <pthread.h>
#include <stdatomic.h>
#include <unistd.h>
#include "../common/check.h"

struct cfg { int rate, limit; };

/* [publish] */
static struct cfg slots[2] = { { 100, 1000 }, { 0, 0 } };
static _Atomic(struct cfg *) current = &slots[0];

static void set_config(int rate, int limit)     /* one writer only */
{
    struct cfg *now = atomic_load_explicit(&current, memory_order_relaxed);
    struct cfg *next = now == &slots[0] ? &slots[1] : &slots[0];
    next->rate = rate;
    next->limit = limit;
    atomic_store_explicit(&current, next, memory_order_release);
}

static struct cfg get_config(void)
{
    return *atomic_load_explicit(&current, memory_order_acquire);
}
/* [/publish] */

static void *reader(void *arg)
{
    for (;;) {
        struct cfg c = get_config();
        if (c.rate == 200) {
            printf("reader sees rate %d, limit %d\n", c.rate, c.limit);
            return arg;
        }
        usleep(1000);
    }
}

int main(void)
{
    pthread_t t;
    CHECK_PT(pthread_create(&t, NULL, reader, NULL));
    usleep(20000);
    set_config(200, 2000);
    CHECK_PT(pthread_join(t, NULL));
    return 0;
}
