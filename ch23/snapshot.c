/* The latest value, from one writer to one reader, without a lock. */
#include <pthread.h>
#include <stdatomic.h>
#include "../common/check.h"

/* [latest] */
struct reading { long seq, temp_mc, check; };

#define FRESH 4u                /* set when the middle buffer is unread */

struct latest {
    struct reading buf[3];
    atomic_uint middle;         /* buffer index, possibly with FRESH */
    unsigned back;              /* used by the writer only */
    unsigned front;             /* used by the reader only */
};
#define LATEST_INIT { .middle = 1, .back = 0, .front = 2 }

static void latest_put(struct latest *l, const struct reading *r)
{
    l->buf[l->back] = *r;
    l->back = atomic_exchange(&l->middle, l->back | FRESH) & 3u;
}

static struct reading latest_get(struct latest *l)
{
    if (atomic_load(&l->middle) & FRESH)
        l->front = atomic_exchange(&l->middle, l->front) & 3u;
    return l->buf[l->front];
}
/* [/latest] */

#define COUNT 1000000L
static struct latest shared = LATEST_INIT;

static void *writer(void *arg)
{
    for (long i = 1; i <= COUNT; i++) {
        struct reading r = { i, 20000 + i % 100, 0 };
        r.check = r.seq ^ r.temp_mc;
        latest_put(&shared, &r);
    }
    return arg;
}

int main(void)
{
    pthread_t t;
    struct reading r = { 0, 0, 0 };
    long last = 0, torn = 0, backwards = 0;

    CHECK_PT(pthread_create(&t, NULL, writer, NULL));
    while (last < COUNT) {
        r = latest_get(&shared);
        torn += (r.seq ^ r.temp_mc) != r.check;
        backwards += r.seq < last;
        last = r.seq;
    }
    CHECK_PT(pthread_join(t, NULL));
    printf("published %ld, last seen %ld, torn %ld, out of order %ld\n",
           COUNT, last, torn, backwards);
    return 0;
}
