/* A service loop that finishes its work when it is asked to stop. */
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

/* [handler] */
static volatile sig_atomic_t stop_requested;

static void on_stop(int signo)
{
    (void)signo;
    stop_requested = 1;
}

static void install_handlers(void)
{
    struct sigaction sa = { .sa_handler = on_stop };
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;            /* no SA_RESTART: blocking calls return */
    CHECK(sigaction(SIGTERM, &sa, NULL));
    CHECK(sigaction(SIGINT, &sa, NULL));
    signal(SIGPIPE, SIG_IGN);   /* report EPIPE from write instead */
}
/* [/handler] */

/* [loop] */
int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    install_handlers();
    printf("running, pid %d\n", (int)getpid());

    int cycles = 0;
    struct timespec period = { .tv_nsec = 100 * 1000 * 1000 };
    while (!stop_requested) {
        if (nanosleep(&period, NULL) == -1 && errno != EINTR)
            die("nanosleep");
        cycles++;
    }
    printf("stop requested after %d cycles, saving state\n", cycles);
    printf("done\n");
    return 0;
}
/* [/loop] */
