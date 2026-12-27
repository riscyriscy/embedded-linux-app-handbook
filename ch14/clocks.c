/* The clocks a program can read, and a loop that does not drift. */
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static double seconds(clockid_t c)
{
    struct timespec t;
    CHECK(clock_gettime(c, &t));
    return (double)t.tv_sec + t.tv_nsec / 1e9;
}

/* [periodic] */
static void add_ns(struct timespec *t, long ns)
{
    t->tv_nsec += ns;
    while (t->tv_nsec >= 1000000000L) {
        t->tv_nsec -= 1000000000L;
        t->tv_sec++;
    }
}

static double run(int absolute)
{
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    double start = seconds(CLOCK_MONOTONIC);
    for (int i = 0; i < 50; i++) {
        usleep(3000);                           /* the work of one cycle */
        if (absolute) {
            add_ns(&next, 10000000L);
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        } else {
            usleep(10000);                      /* relative: drifts */
        }
    }
    return seconds(CLOCK_MONOTONIC) - start;
}
/* [/periodic] */

int main(void)
{
    printf("REALTIME  %.0f s\n", seconds(CLOCK_REALTIME));
    printf("MONOTONIC %.1f s\n", seconds(CLOCK_MONOTONIC));
    printf("BOOTTIME  %.1f s\n", seconds(CLOCK_BOOTTIME));
    printf("50 cycles of 10 ms, relative sleep: %.3f s\n", run(0));
    printf("50 cycles of 10 ms, absolute sleep: %.3f s\n", run(1));
    return 0;
}
