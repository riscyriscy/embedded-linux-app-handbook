/* Listens for kernel device events on a netlink socket. */
#include <linux/netlink.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* [open] */
    int fd = CHECK(socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC,
                          NETLINK_KOBJECT_UEVENT));
    struct sockaddr_nl a = { .nl_family = AF_NETLINK, .nl_groups = 1 };
    CHECK(bind(fd, (struct sockaddr *)&a, sizeof a));
    /* [/open] */
    printf("listening\n");

    /* [parse] */
    char buf[4096];
    struct pollfd p = { .fd = fd, .events = POLLIN };
    while (poll(&p, 1, 1000) > 0) {
        ssize_t n = CHECK(recv(fd, buf, sizeof buf - 1, 0));
        buf[n] = '\0';
        printf("event %s\n", buf);              /* "action@devpath" */
        for (char *s = buf + strlen(buf) + 1; s < buf + n; s += strlen(s) + 1)
            if (!strncmp(s, "SUBSYSTEM=", 10) || !strncmp(s, "ACTION=", 7))
                printf("  %s\n", s);
    }
    /* [/parse] */
    return 0;
}
