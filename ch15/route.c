/* Reports network interfaces going up and down, from route netlink. */
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* [bind] */
    int fd = CHECK(socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE));
    struct sockaddr_nl a = { .nl_family = AF_NETLINK,
                             .nl_groups = RTMGRP_LINK };
    CHECK(bind(fd, (struct sockaddr *)&a, sizeof a));
    /* [/bind] */
    printf("watching links\n");

    /* [messages] */
    _Alignas(struct nlmsghdr) char buf[8192];
    struct pollfd p = { .fd = fd, .events = POLLIN };
    while (poll(&p, 1, 1000) > 0) {
        ssize_t n = CHECK(recv(fd, buf, sizeof buf, 0));
        int len = (int)n;
        for (struct nlmsghdr *h = (struct nlmsghdr *)buf; NLMSG_OK(h, len);
             h = NLMSG_NEXT(h, len)) {
            if (h->nlmsg_type != RTM_NEWLINK)
                continue;
            struct ifinfomsg *i = NLMSG_DATA(h);
            char name[IF_NAMESIZE] = "?";
            if_indextoname((unsigned)i->ifi_index, name);
            printf("%s is %s\n", name, i->ifi_flags & IFF_UP ? "up" : "down");
        }
    }
    /* [/messages] */
    return 0;
}
