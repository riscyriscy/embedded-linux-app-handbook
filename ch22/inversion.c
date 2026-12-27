/* Priority inversion with three threads on one CPU, then inheritance. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static pthread_mutex_t lock;
static volatile int stop;

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static void spin_ms(double ms)          /* consume CPU time, not wall time */
{
    struct timespec a, b;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a);
    do
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b);
    while ((b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6 < ms);
}

static void *low(void *arg)
{
    pthread_mutex_lock(&lock);
    spin_ms(20);                        /* holds the lock while working */
    pthread_mutex_unlock(&lock);
    return arg;
}

static void *medium(void *arg)
{
    spin_ms(200);                       /* never touches the lock */
    return arg;
}

static void *high(void *arg)
{
    double t0 = now_ms();
    pthread_mutex_lock(&lock);
    printf("high waited %6.1f ms for the lock\n", now_ms() - t0);
    pthread_mutex_unlock(&lock);
    return arg;
}

static pthread_t start(void *(*fn)(void *), int prio, const char *name)
{
    pthread_attr_t a;
    pthread_t t;
    struct sched_param sp = { .sched_priority = prio };
    cpu_set_t one;
    CPU_ZERO(&one);
    CPU_SET(0, &one);
    CHECK_PT(pthread_attr_init(&a));
    CHECK_PT(pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED));
    CHECK_PT(pthread_attr_setschedpolicy(&a, SCHED_FIFO));
    CHECK_PT(pthread_attr_setschedparam(&a, &sp));
    CHECK_PT(pthread_attr_setaffinity_np(&a, sizeof one, &one));
    CHECK_PT(pthread_create(&t, &a, fn, NULL));
    pthread_setname_np(t, name);
    return t;
}

static void run(int protocol, const char *name)
{
    /* [inherit] */
    pthread_mutexattr_t at;
    CHECK_PT(pthread_mutexattr_init(&at));
    CHECK_PT(pthread_mutexattr_setprotocol(&at, protocol));
    CHECK_PT(pthread_mutex_init(&lock, &at));
    /* [/inherit] */
    printf("%s: ", name);
    fflush(stdout);
    /* [order] */
    pthread_t l = start(low, 10, "low");
    usleep(2000);                       /* low has the lock */
    pthread_t h = start(high, 30, "high");    /* high blocks on it */
    pthread_t m = start(medium, 20, "medium");/* medium preempts low */
    /* [/order] */
    pthread_join(h, NULL);
    pthread_join(m, NULL);
    pthread_join(l, NULL);
    pthread_mutex_destroy(&lock);
}

int main(void)
{
    struct sched_param sp = { .sched_priority = 50 };
    CHECK_PT(pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp));
    cpu_set_t other;
    CPU_ZERO(&other);
    CPU_SET(sysconf(_SC_NPROCESSORS_ONLN) > 1 ? 1 : 0, &other);
    CHECK_PT(pthread_setaffinity_np(pthread_self(), sizeof other, &other));
    run(PTHREAD_PRIO_NONE, "plain mutex  ");
    run(PTHREAD_PRIO_INHERIT, "inheritance  ");
    return 0;
}
