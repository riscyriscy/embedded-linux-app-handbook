/* Runs a child and kills it if it has not finished in time. */
#define _GNU_SOURCE
#include <poll.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

/* [pidfd] */
static void run_with_limit(char *const argv[], int limit_ms)
{
    pid_t pid = CHECK(fork());
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    int pidfd = CHECK((int)syscall(SYS_pidfd_open, pid, 0));

    struct pollfd p = { .fd = pidfd, .events = POLLIN };
    if (CHECK(poll(&p, 1, limit_ms)) == 0) {
        printf("%s %s: over %d ms, killing it\n", argv[0], argv[1], limit_ms);
        CHECK((int)syscall(SYS_pidfd_send_signal, pidfd, SIGKILL, NULL, 0));
    }
    int status;
    CHECK(waitpid(pid, &status, 0));
    if (WIFEXITED(status))
        printf("%s %s: exit %d\n", argv[0], argv[1], WEXITSTATUS(status));
    else
        printf("%s %s: signal %d\n", argv[0], argv[1], WTERMSIG(status));
    close(pidfd);
}
/* [/pidfd] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    char *quick[] = { "sleep", "0.1", NULL };
    char *slow[]  = { "sleep", "10", NULL };
    run_with_limit(quick, 500);
    run_with_limit(slow, 500);
    return 0;
}
