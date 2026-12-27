/* Levelled logging for a service under systemd, another init or a shell. */
#ifndef LOG_H
#define LOG_H
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <syslog.h>
#include <time.h>

/* [macros] */
/* The level can change while the program runs. */
static volatile sig_atomic_t log_level = LOG_INFO;

/* The test comes first, so a disabled call does not evaluate its arguments. */
#define LOG_AT(level, ...)                                      \
    do {                                                        \
        if ((level) <= log_level)                               \
            log_write((level), __FILE_NAME__, __LINE__,         \
                      __VA_ARGS__);                             \
    } while (0)
#define log_err(...)    LOG_AT(LOG_ERR, __VA_ARGS__)
#define log_warn(...)   LOG_AT(LOG_WARNING, __VA_ARGS__)
#define log_info(...)   LOG_AT(LOG_INFO, __VA_ARGS__)
#define log_debug(...)  LOG_AT(LOG_DEBUG, __VA_ARGS__)
/* [/macros] */

/* [init] */
static enum { TO_STDERR, TO_JOURNAL, TO_SYSLOG } log_to;

static void log_init(const char *name)
{
    struct stat st;
    unsigned long long dev, ino;
    const char *journal = getenv("JOURNAL_STREAM");     /* "device:inode" */
    if (fstat(2, &st) == -1)
        log_to = TO_SYSLOG;
    else if (journal && sscanf(journal, "%llu:%llu", &dev, &ino) == 2 &&
             st.st_dev == dev && st.st_ino == ino)
        log_to = TO_JOURNAL;
    else if (S_ISCHR(st.st_mode) && st.st_rdev == makedev(1, 3))
        log_to = TO_SYSLOG;                 /* stderr is /dev/null */
    else
        log_to = TO_STDERR;
    openlog(name, LOG_PID, LOG_DAEMON);
    const char *level = getenv("LOG_LEVEL");            /* 0 to 7 */
    if (level)
        log_level = atoi(level);
}
/* [/init] */

/* [write] */
__attribute__((format(printf, 4, 5), unused))
static void log_write(int level, const char *file, int line,
                      const char *fmt, ...)
{
    char msg[256], at[64] = "";
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);        /* %m is strerror(errno) */
    va_end(ap);
    if (level == LOG_DEBUG)                     /* where it came from */
        snprintf(at, sizeof at, "%s:%d: ", file, line);

    if (log_to == TO_JOURNAL) {
        fprintf(stderr, "<%d>%s%s\n", level, at, msg);
    } else if (log_to == TO_SYSLOG) {
        syslog(level, "%s%s", at, msg);
    } else {
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        fprintf(stderr, "%6lld.%03ld <%d> %s%s\n", (long long)t.tv_sec,
                t.tv_nsec / 1000000, level, at, msg);
    }
}
/* [/write] */
#endif
