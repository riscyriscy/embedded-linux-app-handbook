/* Keeps the hardware watchdog alive while the application is healthy. */
#include <fcntl.h>
#include <linux/watchdog.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "../common/check.h"

static int healthy(void)
{
    return 1;               /* replace with checks of the real work */
}

int main(void)
{
    /* [watchdog] */
    int fd = CHECK(open("/dev/watchdog0", O_WRONLY | O_CLOEXEC));
    int seconds = 10;
    CHECK(ioctl(fd, WDIOC_SETTIMEOUT, &seconds));
    printf("timeout %d s\n", seconds);

    for (int i = 0; i < 6; i++) {
        if (healthy())
            CHECK(ioctl(fd, WDIOC_KEEPALIVE, 0));
        sleep(seconds / 3);
    }
    /* Magic close: stop the timer on a deliberate exit, if allowed. */
    CHECK(write(fd, "V", 1));
    close(fd);
    /* [/watchdog] */
    return 0;
}
