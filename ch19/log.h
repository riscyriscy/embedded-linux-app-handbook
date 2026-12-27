/* Levelled logging for a service under systemd, another init or a shell. */
#ifndef LOG_H
#define LOG_H
#include <signal.h>
#include <syslog.h>

/* [api] */
/* A syslog level, LOG_EMERG (0) to LOG_DEBUG (7). Defined in log.c. */
extern volatile sig_atomic_t log_level;

void log_init(const char *name);
void log_write(int level, const char *file, int line, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));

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
/* [/api] */
#endif
