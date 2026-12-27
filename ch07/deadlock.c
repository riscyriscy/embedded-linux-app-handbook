/* Two locks taken in opposite orders, detected with a timed lock. */
#define _GNU_SOURCE
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static pthread_mutex_t config = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t log_ = PTHREAD_MUTEX_INITIALIZER;

/* [timed] */
static int lock_within(pthread_mutex_t *m, int ms)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    t.tv_nsec += ms * 1000000L;
    t.tv_sec += t.tv_nsec / 1000000000L;
    t.tv_nsec %= 1000000000L;
    return pthread_mutex_clocklock(m, CLOCK_MONOTONIC, &t);
}

static void take_both(const char *who, pthread_mutex_t *first,
                      pthread_mutex_t *second)
{
    pthread_mutex_lock(first);
    usleep(50000);                      /* widen the window */
    int e = lock_within(second, 200);
    printf("%s: second lock %s\n", who, e ? strerror(e) : "taken");
    if (e == 0)
        pthread_mutex_unlock(second);
    pthread_mutex_unlock(first);
}
/* [/timed] */

static void *reload(void *arg)
{
    take_both("reload", &config, &log_);
    return arg;
}

static void *rotate(void *arg)
{
    take_both("rotate", arg ? &config : &log_, arg ? &log_ : &config);
    return NULL;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    pthread_t a, b;
    for (int fixed = 0; fixed < 2; fixed++) {
        printf("%s\n", fixed ? "same order:" : "opposite order:");
        CHECK_PT(pthread_create(&a, NULL, reload, NULL));
        CHECK_PT(pthread_create(&b, NULL, rotate, fixed ? &b : NULL));
        CHECK_PT(pthread_join(a, NULL));
        CHECK_PT(pthread_join(b, NULL));
    }
    return 0;
}
