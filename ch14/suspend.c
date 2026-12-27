/* Suspends the board, wakes it after five seconds and shows which clocks
   counted the time asleep. Run it as root. */
#include <fcntl.h>
#include <stdint.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static double seconds(clockid_t id)
{
    struct timespec t;
    CHECK(clock_gettime(id, &t));
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(void)
{
    double mono = seconds(CLOCK_MONOTONIC), boot = seconds(CLOCK_BOOTTIME);

    /* [alarm] */
    int alarm_fd = CHECK(timerfd_create(CLOCK_BOOTTIME_ALARM, TFD_CLOEXEC));
    struct itimerspec in = { .it_value = { .tv_sec = 5 } };
    CHECK(timerfd_settime(alarm_fd, 0, &in, NULL));
    /* [/alarm] */

    /* [sleep] */
    int power = CHECK(open("/sys/power/state", O_WRONLY | O_CLOEXEC));
    CHECK(write(power, "mem", 3));          /* returns after resume */
    CHECK(close(power));

    uint64_t expired;
    CHECK(read(alarm_fd, &expired, sizeof expired));
    /* [/sleep] */

    printf("CLOCK_MONOTONIC advanced %.1f s\n",
           seconds(CLOCK_MONOTONIC) - mono);
    printf("CLOCK_BOOTTIME  advanced %.1f s\n",
           seconds(CLOCK_BOOTTIME) - boot);
    return 0;
}
