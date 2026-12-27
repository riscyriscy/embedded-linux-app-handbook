/* Sets up a serial port in raw mode and reads lines with a time limit. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#include "../common/check.h"

/* [open] */
static int open_serial(const char *path, speed_t speed)
{
    int fd = CHECK(open(path, O_RDWR | O_NOCTTY | O_CLOEXEC));
    struct termios t;
    CHECK(tcgetattr(fd, &t));
    cfmakeraw(&t);                      /* 8 bits, no echo, no editing */
    t.c_cflag |= CLOCAL | CREAD;
    t.c_cflag &= ~(CSTOPB | PARENB | CRTSCTS);
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    CHECK(cfsetispeed(&t, speed));
    CHECK(cfsetospeed(&t, speed));
    CHECK(tcsetattr(fd, TCSANOW, &t));
    CHECK(tcflush(fd, TCIOFLUSH));      /* discard what was already there */
    return fd;
}
/* [/open] */

/* [line] */
/* Returns the length of a line, or -1 when no more arrives within ms. */
static int read_line(int fd, char *out, size_t cap, int ms)
{
    size_t len = 0;
    struct pollfd p = { .fd = fd, .events = POLLIN };
    while (len + 1 < cap) {
        if (poll(&p, 1, ms) <= 0)
            return -1;                  /* silence: drop the partial line */
        char c;
        if (read(fd, &c, 1) != 1)
            return -1;
        if (c == '\n') {
            out[len] = '\0';
            return (int)len;
        }
        if (c != '\r')
            out[len++] = c;
    }
    return -1;                          /* too long */
}
/* [/line] */

/* [port] */
/* Reads lines from a port named on the command line. */
static int watch_port(const char *path)
{
    int fd = open_serial(path, B115200);
    printf("port %s opened\n", path);
    fflush(stdout);

    char line[80];
    while (read_line(fd, line, sizeof line, 1000) >= 0)
        printf("line: \"%s\"\n", line);
    printf("no complete line within 1000 ms\n");
    return 0;
}
/* [/port] */

/* With no argument, a pseudo terminal stands in for the other end. */
int main(int argc, char **argv)
{
    if (argc > 1)
        return watch_port(argv[1]);

    int master = CHECK(posix_openpt(O_RDWR | O_NOCTTY));
    CHECK(grantpt(master));
    CHECK(unlockpt(master));
    int fd = open_serial(ptsname(master), B115200);
    printf("port %s opened\n", ptsname(master));

    CHECK(write(master, "OK 21.50\r\nERR", 13));
    char line[80];
    while (read_line(fd, line, sizeof line, 200) >= 0)
        printf("line: \"%s\"\n", line);
    printf("no complete line within 200 ms\n");
    return 0;
}
