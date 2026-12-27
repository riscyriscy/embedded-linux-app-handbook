/* Shows the open and end-of-file rules of a named pipe. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

#define PATH "/tmp/demo.fifo"

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    unlink(PATH);
    CHECK(mkfifo(PATH, 0600));

    /* [nonblock] */
    int w = open(PATH, O_WRONLY | O_NONBLOCK);
    printf("writer with no reader: %s\n", w == -1 ? strerror(errno) : "open");
    /* [/nonblock] */

    /* [eof] */
    int r = CHECK(open(PATH, O_RDONLY | O_NONBLOCK));
    w = CHECK(open(PATH, O_WRONLY));
    CHECK(write(w, "start\n", 6));
    close(w);                               /* the only writer leaves */

    char buf[16];
    ssize_t n = read(r, buf, sizeof buf);
    printf("first read: %zd bytes\n", n);
    n = read(r, buf, sizeof buf);
    printf("second read: %zd (end of file)\n", n);
    /* [/eof] */

    /* [epipe] */
    w = CHECK(open(PATH, O_WRONLY));
    close(r);                               /* the reader leaves */
    n = write(w, "lost\n", 5);
    printf("write with no reader: %s\n", n == -1 ? strerror(errno) : "ok");
    /* [/epipe] */
    close(w);
    unlink(PATH);
    return 0;
}
