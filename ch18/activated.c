/* Accepts on a socket that the supervisor opened before starting us. */
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"
#include "../common/notify.h"

#define LISTEN_FD_START 3

/* [listen_fds] */
/* True if the variable holds one whole decimal number, stored in *out. */
static int env_number(const char *name, long *out)
{
    const char *s = getenv(name);
    if (!s)
        return 0;
    char *end;
    errno = 0;
    *out = strtol(s, &end, 10);
    return end != s && *end == '\0' && errno == 0;
}

static int inherited_socket(void)
{
    long pid, n;
    if (!env_number("LISTEN_PID", &pid) || pid != (long)getpid() ||
        !env_number("LISTEN_FDS", &n) || n < 1)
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
