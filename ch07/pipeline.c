/* One producer and two consumers on a bounded queue. */
#include <unistd.h>
#include "../common/check.h"
#include "queue.h"

static struct queue q = QUEUE_INIT;

/* [consumer] */
struct stats { int id, items; long sum; };

static void *consumer(void *arg)
{
    struct stats *s = arg;
    int v;
    while (queue_pop(&q, &v)) {
        s->items++;
        s->sum += v;
        usleep(1000);           /* slow work, so the queue fills */
    }
    return NULL;
}
/* [/consumer] */

int main(void)
{
    struct stats s[2] = { { .id = 1 }, { .id = 2 } };
    pthread_t t[2];
    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_create(&t[i], NULL, consumer, &s[i]));

    for (int v = 1; v <= 200; v++)
        queue_push(&q, v);              /* blocks when the queue is full */
    queue_close(&q);

    long total = 0;
    for (int i = 0; i < 2; i++) {
        CHECK_PT(pthread_join(t[i], NULL));
        printf("consumer %d: %d items\n", s[i].id, s[i].items);
        total += s[i].sum;
    }
    printf("sum %ld, expected %d\n", total, 200 * 201 / 2);
    return 0;
}
