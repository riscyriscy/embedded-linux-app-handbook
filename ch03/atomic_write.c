/* Replaces a file so that a reader, or the next boot, sees the old or the new. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <libgen.h>
#include <limits.h>
#include <unistd.h>
#include "../common/check.h"

/* [write_all] */
static int write_all(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    while (len > 0) {
        ssize_t n = write(fd, p, len);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += n;                 /* a write can be partial */
        len -= (size_t)n;
    }
    return 0;
}
/* [/write_all] */

/* [atomic] */
static int replace_file(const char *path, const void *data, size_t len)
{
    char tmp[PATH_MAX], copy[PATH_MAX];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) {
        errno = ENAMETOOLONG;
        return -1;
    }
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd == -1)
        return -1;
    if (write_all(fd, data, len) == -1 || fsync(fd) == -1) {
        close(fd);
        unlink(tmp);
        return -1;
    }
    if (close(fd) == -1 || rename(tmp, path) == -1) {
        unlink(tmp);
        return -1;
    }
    /* The new name is in the directory. Make the directory durable too. */
    snprintf(copy, sizeof copy, "%s", path);
    int dir = open(dirname(copy), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir == -1)
        return -1;
    int rc = fsync(dir);
    close(dir);
    return rc;
}
/* [/atomic] */

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: atomic_write FILE TEXT\n");
        return 2;
    }
    char line[512];
    int n = snprintf(line, sizeof line, "%s\n", argv[2]);
    CHECK(replace_file(argv[1], line, (size_t)n));
    return 0;
}
