/* Four ways to count from several threads, with the time each takes. */
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#include "../common/check.h"

#define THREADS 4
#define PER_THREAD 1000000L

static long plain;
static long locked;
static atomic_long atomic;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

/* [modes] */
static void *add_plain(void *arg)
{
    for (long i = 0; i < PER_THREAD; i++)
        *(volatile long *)&plain += 1;          /* a data race */
    return arg;
}

static void *add_mutex(void *arg)
{
    for (long i = 0; i < PER_THREAD; i++) {
        pthread_mutex_lock(&m);
        locked++;
        pthread_mutex_unlock(&m);
    }
    return arg;
}

static void *add_atomic(void *arg)
{
    for (long i = 0; i < PER_THREAD; i++)
        atomic_fetch_add_explicit(&atomic, 1, memory_order_relaxed);
    return arg;
}

static void *add_local(void *arg)
{
    long mine = 0;
    for (long i = 0; i < PER_THREAD; i++)
        *(volatile long *)&mine += 1;
    pthread_mutex_lock(&m);                     /* combine once */
    locked += mine;
    pthread_mutex_unlock(&m);
    return arg;
}
/* [/modes] */

static double run(void *(*fn)(void *))
{
    struct timespec a, b;
    pthread_t t[THREADS];
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < THREADS; i++)
        CHECK_PT(pthread_create(&t[i], NULL, fn, NULL));
    for (int i = 0; i < THREADS; i++)
        CHECK_PT(pthread_join(t[i], NULL));
    clock_gettime(CLOCK_MONOTONIC, &b);
    return (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
}

int main(void)
{
    long want = THREADS * PER_THREAD;
    double ms = run(add_plain);
    printf("no protection    %8ld of %ld  %7.1f ms\n", plain, want, ms);
    ms = run(add_mutex);
    printf("mutex            %8ld of %ld  %7.1f ms\n", locked, want, ms);
    ms = run(add_atomic);
    printf("atomic           %8ld of %ld  %7.1f ms\n", atomic_load(&atomic), want, ms);
    locked = 0;
    ms = run(add_local);
    printf("local, then add  %8ld of %ld  %7.1f ms\n", locked, want, ms);
    return 0;
}
