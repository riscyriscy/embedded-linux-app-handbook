/* The classic sequence that detaches a program from its terminal. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../common/check.h"

/* [daemonize] */
static void daemonize(void)
{
    if (CHECK(fork()) > 0)
        _exit(0);               /* parent returns to the shell */
    CHECK(setsid());            /* new session, no controlling terminal */
    if (CHECK(fork()) > 0)
        _exit(0);               /* not a session leader: cannot acquire one */
    umask(027);
    CHECK(chdir("/"));          /* do not pin a mounted file system */

    int null = CHECK(open("/dev/null", O_RDWR));
    for (int fd = 0; fd <= 2; fd++)
        CHECK(dup2(null, fd));  /* keep 0, 1 and 2 occupied */
    if (null > 2)
        close(null);
}
/* [/daemonize] */

int main(void)
{
    daemonize();
    sleep(2);
    return 0;
}
