/* How a failing system call reports its error. */
#include <fcntl.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    /* [open] */
    int fd = open("/etc/does-not-exist", O_RDONLY);
    if (fd == -1) {
        int saved = errno;      /* the next call may overwrite errno */
        printf("open failed: errno %d, %s\n", saved, strerror(saved));
        if (saved == ENOENT)
            printf("the file is missing, use the built-in defaults\n");
    }
    /* [/open] */

    /* [closed] */
    fd = CHECK(open("/dev/null", O_WRONLY));
    printf("/dev/null opened as descriptor %d\n", fd);
    CHECK(close(fd));

    ssize_t n = write(fd, "x", 1);          /* fd is closed now */
    if (n == -1)
        printf("write after close: %s\n", strerror(errno));
    /* [/closed] */
    return 0;
}
