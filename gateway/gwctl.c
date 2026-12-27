/* Control tool: gwctl status | gwctl "rate N". */
#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/un.h>
#include "gw.h"

int main(int argc, char **argv)
{
    const char *cmd = argc > 1 ? argv[1] : "status";
    int fd = CHECK(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    const char *ctl = access(GW_CTL_RUN, F_OK) == 0 ? GW_CTL_RUN : GW_CTL_DEV;
    strcpy(a.sun_path, ctl);
    /* [limit] */
    struct timeval limit = { .tv_sec = 2 };  /* acqd may have stopped */
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
    /* [/limit] */
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == -1)
        die(ctl);
    CHECK(send(fd, cmd, strlen(cmd), 0));
    char rsp[160];
    /* [reply] */
    ssize_t n = recv(fd, rsp, sizeof rsp - 1, 0);
    if (n <= 0) {
        fprintf(stderr, "gwctl: no reply from acqd\n");
        return 1;
    }
    /* [/reply] */
    rsp[n] = '\0';
    puts(rsp);
    return strncmp(rsp, "ok", 2) == 0 ? 0 : 1;
}
