/* An active object: one thread owns the data and serves a mailbox. */
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include "../common/check.h"

/* [object] */
enum kind { MSG_SAMPLE, MSG_QUERY, MSG_STOP };
struct answer { sem_t ready; long count, mean; };
struct msg { enum kind kind; long value; struct answer *answer; };
struct stats { int box[2]; pthread_t thread; };

static void *stats_run(void *arg)
{
    struct stats *s = arg;
    long sum = 0, count = 0;            /* only this thread uses them */
    struct msg m;

    while (CHECK(read(s->box[0], &m, sizeof m)) == sizeof m) {
        if (m.kind == MSG_STOP)
            break;
        if (m.kind == MSG_SAMPLE) {
            sum += m.value;
            count++;
        } else {
            m.answer->count = count;
            m.answer->mean = count ? sum / count : 0;
            sem_post(&m.answer->ready);
        }
    }
    return NULL;
}
/* [/object] */

/* [interface] */
static void stats_post(struct stats *s, struct msg m)
{
    /* A write of up to PIPE_BUF bytes is atomic; a full pipe blocks. */
    CHECK(write(s->box[1], &m, sizeof m));
}

static void stats_query(struct stats *s, struct answer *a)
{
    CHECK(sem_init(&a->ready, 0, 0));
    stats_post(s, (struct msg){ MSG_QUERY, 0, a });
    while (sem_wait(&a->ready) == -1 && errno == EINTR)
        ;
    sem_destroy(&a->ready);
}
/* [/interface] */

struct source { struct stats *stats; long value; };

static void *source_run(void *arg)
{
    struct source *src = arg;

    for (int i = 0; i < 10000; i++)
        stats_post(src->stats, (struct msg){ MSG_SAMPLE, src->value, NULL });
    return NULL;
}

int main(void)
{
    struct stats s;
    struct source src[2] = { { &s, 20000 }, { &s, 24000 } };
    pthread_t t[2];
    struct answer a;

    CHECK(pipe(s.box));
    CHECK_PT(pthread_create(&s.thread, NULL, stats_run, &s));
    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_create(&t[i], NULL, source_run, &src[i]));
    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_join(t[i], NULL));

    stats_query(&s, &a);
    printf("samples %ld, mean %ld\n", a.count, a.mean);

    stats_post(&s, (struct msg){ MSG_STOP, 0, NULL });
    CHECK_PT(pthread_join(s.thread, NULL));
    return 0;
}
