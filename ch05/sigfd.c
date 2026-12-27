/* Signals read from a descriptor, in the same loop as other input. */
#include <poll.h>
#include <signal.h>
#include <sys/signalfd.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* [signalfd] */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGHUP);
    CHECK(sigprocmask(SIG_BLOCK, &set, NULL));  /* stop normal delivery */
    int sfd = CHECK(signalfd(-1, &set, SFD_CLOEXEC));

    struct pollfd fds[] = {
        { .fd = sfd,          .events = POLLIN },
        { .fd = STDIN_FILENO, .events = POLLIN },
    };
    for (;;) {
        CHECK(poll(fds, 2, -1));
        if (fds[0].revents & POLLIN) {
            struct signalfd_siginfo si;
            CHECK(read(sfd, &si, sizeof si));
            printf("signal %s from pid %u\n",
                   strsignal((int)si.ssi_signo), si.ssi_pid);
            if (si.ssi_signo != SIGHUP)
                break;
            printf("reloading configuration\n");
        }
        if (fds[1].revents) {
            char line[64];
            ssize_t n = CHECK(read(STDIN_FILENO, line, sizeof line - 1));
            if (n == 0) {
                fds[1].fd = -1;         /* end of input: stop watching it */
                continue;
            }
            line[n] = '\0';
            printf("input: %s", line);
        }
    }
    /* [/signalfd] */
    return 0;
}
