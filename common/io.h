/* Loops for the partial transfers that read and write allow. */
#ifndef IO_H
#define IO_H
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

/* [io] */
/* Returns 1 when len bytes were read, 0 if the stream ended before the
   first one, -1 on error. An end partway through is an error, EPIPE. */
static inline int read_full(int fd, void *buf, size_t len)
{
    char *p = buf;
    while (len > 0) {
        ssize_t n = read(fd, p, len);
        if (n == 0) {
            if (p == (char *)buf)
                return 0;       /* nothing read: a clean end */
            errno = EPIPE;
            return -1;
        }
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += n;
        len -= (size_t)n;
    }
    return 1;
}

static inline int write_full(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    while (len > 0) {
        ssize_t n = write(fd, p, len);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += n;
        len -= (size_t)n;
    }
    return 0;
}
/* [/io] */
#endif
