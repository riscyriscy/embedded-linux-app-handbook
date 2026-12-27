/* Writes a log one byte at a time: a fault that strace shows at once. */
#include <fcntl.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    const char *msg = "sample=21500 state=ok\n";
    int fd = CHECK(open("/tmp/slow.log", O_WRONLY | O_CREAT | O_TRUNC, 0644));
    /* [bytes] */
    for (int i = 0; i < 200; i++)
        for (const char *p = msg; *p; p++)
            CHECK(write(fd, p, 1));         /* one system call per byte */
    /* [/bytes] */
    close(fd);
    return 0;
}
