/* The definitions for log.h. Compile once and link into the program. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include "log.h"

/* [module] */
volatile sig_atomic_t log_level = LOG_INFO;

/* Private to this file. */
static enum { TO_STDERR, TO_JOURNAL, TO_SYSLOG } log_to;

/* One digit, 0 to 7. Anything else leaves the level as it was. */
static void set_level(const char *text)
{
    if (text && text[0] >= '0' && text[0] <= '7' && text[1] == '\0')
        log_level = text[0] - '0';
}

void log_init(const char *name)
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
    set_level(getenv("LOG_LEVEL"));
}
void log_write(int level, const char *file, int line, const char *fmt, ...)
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
/* [/module] */
