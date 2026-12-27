/* Retry with a growing delay, and a circuit breaker. */
#include <stdio.h>
#include <stdlib.h>

/* [backoff] */
struct backoff { unsigned first_ms, max_ms, step_ms; };

/* Delay before the next attempt. Set step_ms to 0 after a success. */
static unsigned backoff_next(struct backoff *b)
{
    b->step_ms = b->step_ms ? b->step_ms * 2 : b->first_ms;
    if (b->step_ms > b->max_ms)
        b->step_ms = b->max_ms;
    /* Between half the step and the whole step. */
    return b->step_ms / 2 + (unsigned)rand() % (b->step_ms / 2 + 1);
}
/* [/backoff] */

/* [breaker] */
enum state { CLOSED, OPEN, HALF_OPEN };

struct breaker {
    enum state state;
    int failures, limit;
    long open_ms, retry_at_ms;
};

static int breaker_allows(struct breaker *b, long now_ms)
{
    if (b->state == OPEN && now_ms >= b->retry_at_ms)
        b->state = HALF_OPEN;           /* let one call through */
    return b->state != OPEN;
}

static void breaker_result(struct breaker *b, int ok, long now_ms)
{
    if (ok) {
        b->state = CLOSED;
        b->failures = 0;
    } else if (b->state == HALF_OPEN || ++b->failures >= b->limit) {
        b->state = OPEN;
        b->retry_at_ms = now_ms + b->open_ms;
    }
}
/* [/breaker] */

int main(void)
{
    static const char *const names[] = { "closed", "open", "half open" };
    struct backoff back = { .first_ms = 100, .max_ms = 2000 };
    struct breaker br = { .limit = 3, .open_ms = 2000 };

    srand(1);
    printf("delays:");
    for (int i = 0; i < 7; i++)
        printf(" %u", backoff_next(&back));
    printf(" ms\n");

    /* A simulated device that fails until 3.5 s; one request each 500 ms. */
    for (long now = 0; now <= 5000; now += 500) {
        if (!breaker_allows(&br, now)) {
            printf("%4ld ms  refused at once\n", now);
            continue;
        }
        int ok = now >= 3500;
        breaker_result(&br, ok, now);
        printf("%4ld ms  called: %-6s breaker %s\n",
               now, ok ? "ok" : "failed", names[br.state]);
    }
    return 0;
}
