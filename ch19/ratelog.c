/* A log call that cannot flood the storage: a token bucket per message. */
#include <stdarg.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

/* [bucket] */
struct limiter {
    double tokens;          /* messages that may be written now */
    double per_second;      /* refill rate */
    double burst;           /* largest stored number of tokens */
    struct timespec last;
    unsigned suppressed;
};

static int allow(struct limiter *l)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double dt = (now.tv_sec - l->last.tv_sec) +
                (now.tv_nsec - l->last.tv_nsec) / 1e9;
    l->last = now;
    l->tokens += dt * l->per_second;
    if (l->tokens > l->burst)
        l->tokens = l->burst;
    if (l->tokens < 1.0) {
        l->suppressed++;
        return 0;
    }
    l->tokens -= 1.0;
    return 1;
}
/* [/bucket] */

/* [logit] */
__attribute__((format(printf, 3, 4)))
static void log_limited(struct limiter *l, int level, const char *fmt, ...)
{
    if (!allow(l))
        return;
    if (l->suppressed) {
        fprintf(stderr, "<%d>%u similar messages suppressed\n",
                level, l->suppressed);
        l->suppressed = 0;
    }
    char msg[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    fprintf(stderr, "<%d>%s\n", level, msg);
}
/* [/logit] */

int main(void)
{
    struct limiter l = { .tokens = 3, .per_second = 5, .burst = 3 };
    clock_gettime(CLOCK_MONOTONIC, &l.last);
    for (int i = 1; i <= 100; i++) {
        log_limited(&l, 3, "sensor read failed, attempt %d", i);
        usleep(5000);                       /* a failure every 5 ms */
    }
    return 0;
}
