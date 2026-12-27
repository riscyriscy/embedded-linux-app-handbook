/* Counts page faults in a time critical section, with and without setup. */
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>
#include "../common/check.h"

#define BUF_SIZE (8u << 20)

static long faults(void)
{
    struct rusage u;
    getrusage(RUSAGE_SELF, &u);
    return u.ru_minflt + u.ru_majflt;
}

/* [prefault] */
static void prefault_stack(void)
{
    volatile char stack[64 * 1024];
    for (size_t i = 0; i < sizeof stack; i += 4096)
        stack[i] = 0;
}
/* [/prefault] */

static void critical_work(char *buf)
{
    volatile char local[32 * 1024];
    for (size_t i = 0; i < sizeof local; i += 4096)
        local[i] = 1;
    for (size_t i = 0; i < BUF_SIZE; i += 4096)
        buf[i]++;
}

int main(int argc, char **argv)
{
    (void)argv;
    int prepare = argc > 1;
    char *buf = malloc(BUF_SIZE);
    if (!buf)
        die("malloc");
    /* [lock] */
    if (prepare) {
        CHECK(mlockall(MCL_CURRENT | MCL_FUTURE));
        memset(buf, 0, BUF_SIZE);           /* touch every page now */
        prefault_stack();
    }
    /* [/lock] */
    long before = faults();
    critical_work(buf);
    long during = faults() - before;
    printf("%-10s page faults in the critical section: %ld\n",
           prepare ? "prepared" : "unprepared", during);
    return 0;
}
