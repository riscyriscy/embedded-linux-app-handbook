/* Measures how late a periodic thread wakes, under a chosen policy. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <sys/mman.h>
#include <time.h>
#include "../common/check.h"

#define PERIOD_NS 1000000L          /* 1 ms */
#define CYCLES 5000

/* [measure] */
static long long diff_ns(struct timespec a, struct timespec b)
{
    return (a.tv_sec - b.tv_sec) * 1000000000LL + (a.tv_nsec - b.tv_nsec);
}

static void measure(const char *name)
{
    struct timespec next, now;
    long long worst = 0, total = 0;
    int over_100us = 0;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (int i = 0; i < CYCLES; i++) {
        next.tv_nsec += PERIOD_NS;
        if (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        clock_gettime(CLOCK_MONOTONIC, &now);
        long long late = diff_ns(now, next);
        total += late;
        if (late > worst)
            worst = late;
        if (late > 100000)
            over_100us++;
    }
    printf("%-12s mean %6.1f us  worst %8.1f us  over 100 us: %d\n",
           name, total / 1e3 / CYCLES, worst / 1e3, over_100us);
}
/* [/measure] */

int main(int argc, char **argv)
{
    int fifo = argc > 1 && strcmp(argv[1], "fifo") == 0;

    /* [policy] */
    if (fifo) {
        struct sched_param sp = { .sched_priority = 80 };
        CHECK_PT(pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp));
        CHECK(mlockall(MCL_CURRENT | MCL_FUTURE));
    }
    /* [/policy] */
    measure(fifo ? "SCHED_FIFO" : "SCHED_OTHER");
    return 0;
}
