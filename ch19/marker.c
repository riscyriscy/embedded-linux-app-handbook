/* Puts the program's own messages into the kernel's trace. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdarg.h>
#include <unistd.h>
#include "../common/check.h"

/* [mark] */
static int marker = -1;

__attribute__((format(printf, 1, 2)))
static void mark(const char *fmt, ...)
{
    char s[128];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    if (n >= (int)sizeof s)
        n = sizeof s - 1;               /* n counts what did not fit, too */
    if (marker >= 0 && n > 0 && write(marker, s, (size_t)n) < 0)
        marker = -1;                    /* tracing is a debugging aid only */
}
/* [/mark] */

int main(void)
{
    marker = open("/sys/kernel/tracing/trace_marker",
                  O_WRONLY | O_CLOEXEC);
    for (int cycle = 1; cycle <= 2; cycle++) {
        mark("cycle %d: read start", cycle);
        usleep(2000);                       /* stands in for the read */
        mark("cycle %d: read done", cycle);
    }
    return 0;
}
