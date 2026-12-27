/* The log module in use. SIGUSR1 turns debug messages on and off. */
#define _GNU_SOURCE
#include <errno.h>
#include <unistd.h>
#include "log.h"

/* [main] */
static void toggle_debug(int sig)
{
    (void)sig;
    log_level = log_level == LOG_DEBUG ? LOG_INFO : LOG_DEBUG;
}

int main(void)
{
    struct sigaction sa = { .sa_handler = toggle_debug,
                            .sa_flags = SA_RESTART };
    sigaction(SIGUSR1, &sa, NULL);
    log_init("logdemo");
    log_info("started, sample period %d ms", 100);

    for (int n = 1; n <= 8; n++) {
        usleep(100000);
        log_debug("sample %d raw=0x%04x", n, 0x1900 + n);
        if (n % 4 == 0) {
            errno = EREMOTEIO;          /* stands in for a failed read */
            log_warn("/dev/i2c-1 0x48: read failed: %m");
        }
    }
    log_info("stopping");
    return 0;
}
/* [/main] */
