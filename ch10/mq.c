/* A message queue: priorities, a full queue and a receive with a time limit. */
#include <fcntl.h>
#include <mqueue.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

#define NAME "/demo-events"

static struct timespec in_ms(int ms)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);      /* the clock mq calls use */
    t.tv_nsec += ms * 1000000L;
    t.tv_sec += t.tv_nsec / 1000000000L;
    t.tv_nsec %= 1000000000L;
    return t;
}

int main(void)
{
    /* [create] */
    mq_unlink(NAME);                        /* a leftover from a crash */
    struct mq_attr attr = { .mq_maxmsg = 4, .mq_msgsize = 64 };
    mqd_t q = mq_open(NAME, O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC,
                      0600, &attr);
    if (q == (mqd_t)-1)
        die("mq_open");
    /* [/create] */

    /* [send] */
    static const struct { const char *text; unsigned prio; } msgs[] = {
        { "sample 1", 0 }, { "sample 2", 0 },
        { "overtemperature", 9 }, { "sample 3", 0 },
    };
    for (size_t i = 0; i < 4; i++)
        CHECK(mq_send(q, msgs[i].text, strlen(msgs[i].text), msgs[i].prio));

    struct timespec limit = in_ms(100);
    if (mq_timedsend(q, "sample 4", 8, 0, &limit) == -1)
        printf("fifth send: %s\n", strerror(errno));
    /* [/send] */

    /* [receive] */
    char buf[64];
    unsigned prio;
    for (;;) {
        limit = in_ms(100);
        ssize_t n = mq_timedreceive(q, buf, sizeof buf, &prio, &limit);
        if (n == -1) {
            printf("receive: %s\n", strerror(errno));
            break;
        }
        printf("priority %u: %.*s\n", prio, (int)n, buf);
    }
    /* [/receive] */

    mq_close(q);
    mq_unlink(NAME);
    return 0;
}
