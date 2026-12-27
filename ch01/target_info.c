/* Prints the facts about a target that shape the design of an application. */
#define _GNU_SOURCE
#include <gnu/libc-version.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    struct utsname u;
    struct sysinfo si;
    struct timespec up;

    CHECK(uname(&u));
    CHECK(sysinfo(&si));
    CHECK(clock_gettime(CLOCK_BOOTTIME, &up));

    printf("kernel     %s %s (%s)\n", u.sysname, u.release, u.machine);
    printf("C library  glibc %s\n", gnu_get_libc_version());
    printf("CPUs       %ld online\n", sysconf(_SC_NPROCESSORS_ONLN));
    printf("page size  %ld bytes\n", sysconf(_SC_PAGESIZE));
    printf("RAM        %llu MiB total, %llu MiB free\n",
           (unsigned long long)si.totalram * si.mem_unit >> 20,
           (unsigned long long)si.freeram * si.mem_unit >> 20);
    printf("swap       %llu MiB\n",
           (unsigned long long)si.totalswap * si.mem_unit >> 20);
    printf("uptime     %lld s\n", (long long)up.tv_sec);
    return 0;
}
