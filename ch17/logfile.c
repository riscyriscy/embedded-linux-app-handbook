/* A service that keeps its own log file and reopens it after rotation. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <sys/signalfd.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

/* [open] */
struct logfile { char path[256]; int fd; unsigned lost; };

static int log_open(struct logfile *l)
{
    int fd = open(l->path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0640);
    if (fd == -1)
        return -1;                  /* keep writing to the old file */
    if (l->fd >= 0)
        close(l->fd);
    l->fd = fd;
    return 0;
}
/* [/open] */

/* [line] */
/* One record, one write(). O_APPEND puts each one at the end of the file. */
__attribute__((format(printf, 2, 3)))
static void log_line(struct logfile *l, const char *fmt, ...)
{
    char line[256];
    struct timespec t;
    struct tm utc;
    clock_gettime(CLOCK_REALTIME, &t);
    gmtime_r(&t.tv_sec, &utc);
    size_t n = strftime(line, sizeof line, "%Y-%m-%dT%H:%M:%S", &utc);
    n += (size_t)snprintf(line + n, sizeof line - n, ".%03ldZ ",
                          t.tv_nsec / 1000000);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof line - n - 1, fmt, ap);
    va_end(ap);
    n = strlen(line);
    line[n++] = '\n';
    if (write(l->fd, line, n) != (ssize_t)n)
        l->lost++;                  /* a full disk must not stop the work */
}
/* [/line] */

/* [main] */
int main(int argc, char **argv)
{
    struct logfile log = { .fd = -1 };
    const char *dir = getenv("LOGS_DIRECTORY");     /* from LogsDirectory= */
    snprintf(log.path, sizeof log.path, "%s/samples.log",
             argc > 1 ? argv[1] : dir ? dir : ".");

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGHUP);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    CHECK(sigprocmask(SIG_BLOCK, &set, NULL));
    int sfd = CHECK(signalfd(-1, &set, SFD_CLOEXEC));
    if (log_open(&log) == -1)
        die(log.path);

    for (unsigned seq = 1;; ) {
        struct pollfd p = { .fd = sfd, .events = POLLIN };
        if (CHECK(poll(&p, 1, 100)) == 0) {
            log_line(&log, "sample %u", seq++);
            continue;
        }
        struct signalfd_siginfo si;
        CHECK(read(sfd, &si, sizeof si));
        if (si.ssi_signo != SIGHUP)
            break;
        if (log_open(&log) == -1)
            fprintf(stderr, "<3>%s: %s\n", log.path, strerror(errno));
        log_line(&log, "log reopened, %u records lost", log.lost);
    }
    log_line(&log, "stopping");
    return 0;
}
/* [/main] */
