/* A single-producer, single-consumer ring of samples in shared memory. */
#ifndef RING_H
#define RING_H
#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>

/* [layout] */
struct sample {
    uint64_t t_ns;              /* CLOCK_MONOTONIC */
    uint32_t seq;
    int32_t  milli_c;           /* temperature, thousandths of a degree */
};

#define RING_SLOTS 256u         /* a power of two */

struct ring {
    uint32_t magic, version;
    _Alignas(64) atomic_uint head;      /* written by the producer */
    _Alignas(64) atomic_uint tail;      /* written by the consumer */
    atomic_uint dropped;
    sem_t ready;                        /* one post for each sample */
    struct sample slot[RING_SLOTS];
};
#define RING_MAGIC 0x52494e47u
/* [/layout] */

/* [ops] */
static inline int ring_put(struct ring *r, const struct sample *s)
{
    unsigned head = atomic_load_explicit(&r->head, memory_order_relaxed);
    unsigned tail = atomic_load_explicit(&r->tail, memory_order_acquire);
    if (head - tail == RING_SLOTS) {
        atomic_fetch_add_explicit(&r->dropped, 1, memory_order_relaxed);
        return -1;                      /* full: never wait in the producer */
    }
    r->slot[head % RING_SLOTS] = *s;
    atomic_store_explicit(&r->head, head + 1, memory_order_release);
    sem_post(&r->ready);
    return 0;
}

static inline int ring_get(struct ring *r, struct sample *s)
{
    unsigned tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    unsigned head = atomic_load_explicit(&r->head, memory_order_acquire);
    if (head == tail)
        return -1;
    *s = r->slot[tail % RING_SLOTS];
    atomic_store_explicit(&r->tail, tail + 1, memory_order_release);
    return 0;
}
/* [/ops] */
#endif
