/* Feed the watchdog only while every part is making progress. */
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#include "../common/check.h"

static void sleep_ms(long ms)
{
    struct timespec t = { ms / 1000, (ms % 1000) * 1000000 };
    nanosleep(&t, NULL);
}

/* [monitor] */
struct part {
    const char *name;
    atomic_uint beats;          /* the part adds one for each cycle */
    unsigned seen;              /* the monitor's copy */
};

static int all_progressing(struct part *p, int count)
{
    int ok = 1;

    for (int i = 0; i < count; i++) {
        unsigned now = atomic_load(&p[i].beats);
        if (now == p[i].seen) {
            printf("no progress: %s\n", p[i].name);
            ok = 0;
        }
        p[i].seen = now;
    }
    return ok;
}
/* [/monitor] */

static struct part parts[] = { { .name = "sampler" }, { .name = "sender" } };
static atomic_int stop;

static void *sampler(void *arg)
{
    while (!atomic_load(&stop)) {
        sleep_ms(10);                               /* take a sample */
        atomic_fetch_add(&parts[0].beats, 1);
    }
    return arg;
}

static void *sender(void *arg)
{
    for (int i = 0; i < 5; i++) {
        sleep_ms(10);                               /* send a record */
        atomic_fetch_add(&parts[1].beats, 1);
    }
    while (!atomic_load(&stop))                     /* and now it hangs */
        sleep_ms(10);
    return arg;
}

int main(void)
{
    pthread_t a, b;

    CHECK_PT(pthread_create(&a, NULL, sampler, NULL));
    CHECK_PT(pthread_create(&b, NULL, sender, NULL));
    for (int check = 1; check <= 3; check++) {
        sleep_ms(200);
        if (all_progressing(parts, 2))
            printf("check %d: feed the watchdog\n", check);
        else
            printf("check %d: withhold\n", check);
    }
    atomic_store(&stop, 1);
    CHECK_PT(pthread_join(a, NULL));
    CHECK_PT(pthread_join(b, NULL));
    return 0;
}
