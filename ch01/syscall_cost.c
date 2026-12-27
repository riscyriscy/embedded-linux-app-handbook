/* Compares the cost of a function call, a vDSO call and a system call. */
#define _GNU_SOURCE
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

#define N 1000000

static volatile long sink;

__attribute__((noinline)) static long plain_function(long x)
{
    return x + 1;
}

static double ns_per_call(struct timespec a, struct timespec b)
{
    return ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec)) / N;
}

/* [timing] */
#define TIME(label, expr)                                       \
    do {                                                        \
        struct timespec t0, t1;                                 \
        clock_gettime(CLOCK_MONOTONIC, &t0);                    \
        for (long i = 0; i < N; i++)                            \
            sink = (expr);                                      \
        clock_gettime(CLOCK_MONOTONIC, &t1);                    \
        printf("%-28s %7.1f ns\n", label, ns_per_call(t0, t1)); \
    } while (0)

int main(void)
{
    struct timespec ts;

    TIME("function call", plain_function(i));
    TIME("clock_gettime (vDSO)", clock_gettime(CLOCK_MONOTONIC, &ts));
    TIME("getppid (system call)", getppid());
    TIME("clock_gettime (system call)",
         syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &ts));
    return 0;
}
/* [/timing] */
