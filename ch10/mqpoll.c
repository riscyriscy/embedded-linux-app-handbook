/* On Linux a queue descriptor can be waited for with poll. */
#include <fcntl.h>
#include <mqueue.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

#define NAME "/demo-poll"

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    mq_unlink(NAME);
    struct mq_attr attr = { .mq_maxmsg = 8, .mq_msgsize = 32 };
    mqd_t q = mq_open(NAME, O_CREAT | O_RDONLY | O_NONBLOCK, 0600, &attr);
    if (q == (mqd_t)-1)
        die("mq_open");

    if (CHECK(fork()) == 0) {               /* a separate sender */
        mqd_t tx = mq_open(NAME, O_WRONLY);
        for (int i = 1; i <= 3; i++) {
            usleep(50000);
            char m[32];
            int len = snprintf(m, sizeof m, "event %d", i);
            CHECK(mq_send(tx, m, (size_t)len, 0));
        }
        _exit(0);
    }

    /* [poll] */
    struct pollfd p = { .fd = (int)q, .events = POLLIN };
    int seen = 0;
    while (seen < 3 && CHECK(poll(&p, 1, 1000)) > 0) {
        char buf[32];
        ssize_t n;
        while ((n = mq_receive(q, buf, sizeof buf, NULL)) >= 0) {
            printf("got %.*s\n", (int)n, buf);
            seen++;
        }
        if (errno != EAGAIN)
            die("mq_receive");
    }
    /* [/poll] */
    wait(NULL);
    mq_close(q);
    mq_unlink(NAME);
    return 0;
}
