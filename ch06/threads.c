/* Creating threads, passing them work and collecting a result. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include "../common/check.h"

/* [work] */
struct job {
    const char *name;
    int first, last;        /* input */
    long sum;               /* output, read after the join */
};

static void *sum_range(void *arg)
{
    struct job *j = arg;
    pthread_setname_np(pthread_self(), j->name);
    for (int i = j->first; i <= j->last; i++)
        j->sum += i;
    printf("%s on CPU %d\n", j->name, sched_getcpu());
    return NULL;
}

int main(void)
{
    struct job jobs[] = {
        { .name = "low",  .first = 1,       .last = 500000 },
        { .name = "high", .first = 500001,  .last = 1000000 },
    };
    pthread_t t[2];

    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_create(&t[i], NULL, sum_range, &jobs[i]));
    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_join(t[i], NULL));

    printf("total %ld\n", jobs[0].sum + jobs[1].sum);
    return 0;
}
/* [/work] */
