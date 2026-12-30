/* A control socket for a service: "ctl serve" and "ctl COMMAND". */
#define _GNU_SOURCE
#include <signal.h>
#include <stddef.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include "../common/check.h"

#define PATH "/tmp/gateway.ctl"

/* [address] */
static struct sockaddr_un address(void)
{
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s", PATH);
    return a;
}
/* [/address] */

/* [listen] */
static int listen_ctl(void)
{
    int fd = CHECK(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    struct sockaddr_un a = address();
    unlink(PATH);                               /* stale from a crash */
    mode_t old = umask(0177);                   /* owner only */
    CHECK(bind(fd, (struct sockaddr *)&a, sizeof a));
    umask(old);
    CHECK(listen(fd, 4));
    return fd;
}
/* [/listen] */

/* [serve] */
/* The whole text must be a number from 1 to 1000. */
static int parse_rate(const char *s, int *rate)
{
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || v < 1 || v > 1000)
        return -1;
    *rate = (int)v;
    return 0;
}

static void serve(void)
{
    int rate = 100, lfd = listen_ctl();
    printf("listening\n");
    for (;;) {
        int c = accept4(lfd, NULL, NULL, SOCK_CLOEXEC);
        if (c == -1)
            continue;
        struct ucred who;
        socklen_t len = sizeof who;
        CHECK(getsockopt(c, SOL_SOCKET, SO_PEERCRED, &who, &len));

        char req[128], rsp[160];
        ssize_t n = recv(c, req, sizeof req - 1, 0);
        if (n > 0) {
            req[n - (req[n - 1] == '\n')] = '\0';     /* drop a typed newline */
            int v;
            if (strcmp(req, "status") == 0)
                snprintf(rsp, sizeof rsp, "ok rate=%d", rate);
            else if (strncmp(req, "rate ", 5) == 0 &&
                     parse_rate(req + 5, &v) == 0) {
                if (who.uid != 0 && who.uid != geteuid())
                    snprintf(rsp, sizeof rsp, "error not permitted");
                else
                    snprintf(rsp, sizeof rsp, "ok rate=%d", rate = v);
            } else
                snprintf(rsp, sizeof rsp, "error unknown command");
            printf("uid %u asked \"%s\"\n", who.uid, req);
            send(c, rsp, strlen(rsp), MSG_NOSIGNAL);
        }
        close(c);
    }
}
/* [/serve] */

/* [client] */
static int request(const char *cmd)
{
    int fd = CHECK(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    struct sockaddr_un a = address();
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == -1)
        die("connect");
    CHECK(send(fd, cmd, strlen(cmd), 0));
    char rsp[160];
    ssize_t n = CHECK(recv(fd, rsp, sizeof rsp - 1, 0));
    rsp[n] = '\0';
    printf("%s\n", rsp);
    return strncmp(rsp, "ok", 2) == 0 ? 0 : 1;
}
/* [/client] */

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    if (argc < 2) {
        fprintf(stderr, "usage: ctl serve | ctl COMMAND\n");
        return 2;
    }
    if (strcmp(argv[1], "serve") == 0)
        serve();
    return request(argv[1]);
}
