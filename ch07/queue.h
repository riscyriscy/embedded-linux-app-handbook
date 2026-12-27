/* A bounded queue of integers shared by threads. */
#ifndef QUEUE_H
#define QUEUE_H
#include <pthread.h>
#include <stdbool.h>

/* [type] */
#define QUEUE_CAP 8

struct queue {
    pthread_mutex_t lock;
    pthread_cond_t not_empty, not_full;
    int item[QUEUE_CAP];
    unsigned head, count;
    bool closed;
};

#define QUEUE_INIT { .lock = PTHREAD_MUTEX_INITIALIZER,         \
                     .not_empty = PTHREAD_COND_INITIALIZER,     \
                     .not_full = PTHREAD_COND_INITIALIZER }
/* [/type] */

/* [push] */
/* Waits for room. Returns false if the queue has been closed. */
static inline bool queue_push(struct queue *q, int v)
{
    pthread_mutex_lock(&q->lock);
    while (q->count == QUEUE_CAP && !q->closed)
        pthread_cond_wait(&q->not_full, &q->lock);
    bool ok = !q->closed;
    if (ok) {
        q->item[(q->head + q->count) % QUEUE_CAP] = v;
        q->count++;
        pthread_cond_signal(&q->not_empty);
    }
    pthread_mutex_unlock(&q->lock);
    return ok;
}
/* [/push] */

/* [pop] */
/* Waits for an item. Returns false when closed and drained. */
static inline bool queue_pop(struct queue *q, int *v)
{
    pthread_mutex_lock(&q->lock);
    while (q->count == 0 && !q->closed)
        pthread_cond_wait(&q->not_empty, &q->lock);
    bool ok = q->count > 0;
    if (ok) {
        *v = q->item[q->head];
        q->head = (q->head + 1) % QUEUE_CAP;
        q->count--;
        pthread_cond_signal(&q->not_full);
    }
    pthread_mutex_unlock(&q->lock);
    return ok;
}

static inline void queue_close(struct queue *q)
{
    pthread_mutex_lock(&q->lock);
    q->closed = true;
    pthread_cond_broadcast(&q->not_empty);
    pthread_cond_broadcast(&q->not_full);
    pthread_mutex_unlock(&q->lock);
}
/* [/pop] */
#endif
