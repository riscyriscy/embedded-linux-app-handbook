/* Level and edge triggering compared on the same unread data. */
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>
#include "../common/check.h"

/* [compare] */
static void demo(uint32_t mode, const char *name)
{
    int p[2];
    CHECK(pipe(p));
    int ep = CHECK(epoll_create1(0));
    struct epoll_event ev = { .events = EPOLLIN | mode, .data.fd = p[0] };
    CHECK(epoll_ctl(ep, EPOLL_CTL_ADD, p[0], &ev));
    CHECK(write(p[1], "abcdef", 6));

    for (int round = 1; round <= 3; round++) {
        struct epoll_event out;
        int n = CHECK(epoll_wait(ep, &out, 1, 100));
        char c = '-';
        if (n == 1)
            CHECK(read(p[0], &c, 1));        /* take only one byte */
        printf("%s wait %d: %d event, read %c\n", name, round, n, c);
    }
    close(p[0]);
    close(p[1]);
    close(ep);
}
/* [/compare] */

int main(void)
{
    demo(0, "level");
    demo(EPOLLET, "edge ");
    return 0;
}
