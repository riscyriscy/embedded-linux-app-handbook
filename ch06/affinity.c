/* Pins a thread to one CPU and counts in thread-local storage. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include "../common/check.h"

/* [tls] */
static _Thread_local unsigned calls;    /* one copy in every thread */

static void count_call(void)
{
    calls++;
}
/* [/tls] */

/* [pin] */
static void *pinned(void *arg)
{
    int cpu = *(int *)arg;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    CHECK_PT(pthread_setaffinity_np(pthread_self(), sizeof set, &set));

    for (int i = 0; i < 1000 + cpu; i++)
        count_call();
    printf("thread pinned to CPU %d runs on CPU %d, %u calls\n",
           cpu, sched_getcpu(), calls);
    return NULL;
}
/* [/pin] */

int main(void)
{
    int cpus = (int)sysconf(_SC_NPROCESSORS_ONLN);
    if (cpus > 4)
        cpus = 4;
    pthread_t t[4];
    int id[4];
    for (int i = 0; i < cpus; i++) {
        id[i] = i;
        CHECK_PT(pthread_create(&t[i], NULL, pinned, &id[i]));
        CHECK_PT(pthread_join(t[i], NULL));
    }
    count_call();
    printf("main thread has made %u call\n", calls);
    return 0;
}
