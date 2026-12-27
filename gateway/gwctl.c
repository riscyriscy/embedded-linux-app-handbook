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
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == -1)
        die(ctl);
    CHECK(send(fd, cmd, strlen(cmd), 0));
    char rsp[160];
    ssize_t n = CHECK(recv(fd, rsp, sizeof rsp - 1, 0));
    rsp[n] = '\0';
    puts(rsp);
    return strncmp(rsp, "ok", 2) == 0 ? 0 : 1;
}
