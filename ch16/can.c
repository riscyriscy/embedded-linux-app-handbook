/* Sends one CAN frame and prints the frames that arrive. */
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"

int main(int argc, char **argv)
{
    const char *ifname = argc > 1 ? argv[1] : "can0";

    /* [open] */
    int s = CHECK(socket(PF_CAN, SOCK_RAW, CAN_RAW));
    struct sockaddr_can a = { .can_family = AF_CAN,
                              .can_ifindex = (int)if_nametoindex(ifname) };
    if (a.can_ifindex == 0)
        die(ifname);
    struct can_filter only = { .can_id = 0x100, .can_mask = 0x700 };
    CHECK(setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &only, sizeof only));
    CHECK(bind(s, (struct sockaddr *)&a, sizeof a));
    /* [/open] */

    /* [frames] */
    struct can_frame tx = { .can_id = 0x123, .can_dlc = 2,
                            .data = { 0xde, 0xad } };
    CHECK(write(s, &tx, sizeof tx));

    struct can_frame rx;
    while (read(s, &rx, sizeof rx) == (ssize_t)sizeof rx) {
        printf("%03X [%u]", rx.can_id & CAN_SFF_MASK, rx.can_dlc);
        for (int i = 0; i < rx.can_dlc; i++)
            printf(" %02X", rx.data[i]);
        printf("\n");
    }
    /* [/frames] */
    return 0;
}
