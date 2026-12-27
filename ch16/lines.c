/* Sets DTR and RTS on one port and shows the input lines of its partner. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include "../common/check.h"

/* [lines] */
static void show(const char *when, int fd)
{
    int m;
    if (ioctl(fd, TIOCMGET, &m) == -1) {
        printf("%-16s TIOCMGET: %s\n", when, strerror(errno));
        exit(1);                    /* this port has no modem lines */
    }
    printf("%-16s CTS=%d DSR=%d CD=%d\n", when,
           !!(m & TIOCM_CTS), !!(m & TIOCM_DSR), !!(m & TIOCM_CAR));
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s PORT PARTNER\n", argv[0]);
        return 2;
    }
    int a = CHECK(open(argv[1], O_RDWR | O_NOCTTY));
    int b = CHECK(open(argv[2], O_RDWR | O_NOCTTY));
    int dtr = TIOCM_DTR, rts = TIOCM_RTS;

    show("after open", b);
    CHECK(ioctl(a, TIOCMBIS, &dtr));
    show("DTR set", b);
    CHECK(ioctl(a, TIOCMBIS, &rts));
    show("RTS set", b);
    CHECK(ioctl(a, TIOCMBIC, &dtr));
    show("DTR cleared", b);
    return 0;
}
/* [/lines] */
