/* Accepts on a socket that the supervisor opened before starting us. */
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"
#include "../common/notify.h"

#define LISTEN_FD_START 3

/* [listen_fds] */
static int inherited_socket(void)
{
    const char *pid = getenv("LISTEN_PID");
    const char *n = getenv("LISTEN_FDS");
    if (!pid || !n || atoi(pid) != (int)getpid() || atoi(n) < 1)
        return -1;
    return LISTEN_FD_START;             /* the first passed descriptor */
}
/* [/listen_fds] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    int lfd = inherited_socket();
    if (lfd == -1) {
        fprintf(stderr, "no socket was passed in\n");
        return 1;
    }
    notify("READY=1");
    int c = CHECK(accept(lfd, NULL, NULL));
    const char *msg = "hello from a socket activated service\n";
    CHECK(write(c, msg, strlen(msg)));
    printf("served one client on descriptor %d\n", lfd);
    close(c);
    return 0;
}
