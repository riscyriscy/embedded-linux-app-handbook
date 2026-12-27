/* Passes an open file descriptor to another process. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

/* [send] */
static void send_fd(int sock, int fd)
{
    char byte = 'F';
    struct iovec iov = { &byte, 1 };
    union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } u = {0};
    struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1,
                          .msg_control = u.buf, .msg_controllen = sizeof u.buf };
    struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
    c->cmsg_level = SOL_SOCKET;
    c->cmsg_type = SCM_RIGHTS;
    c->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(c), &fd, sizeof fd);
    CHECK(sendmsg(sock, &msg, 0));
}
/* [/send] */

/* [recv] */
static int recv_fd(int sock)
{
    char byte;
    struct iovec iov = { &byte, 1 };
    union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } u = {0};
    struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1,
                          .msg_control = u.buf, .msg_controllen = sizeof u.buf };
    CHECK(recvmsg(sock, &msg, MSG_CMSG_CLOEXEC));
    struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
    if (!c || c->cmsg_type != SCM_RIGHTS)
        return -1;
    int fd;
    memcpy(&fd, CMSG_DATA(c), sizeof fd);
    return fd;
}
/* [/recv] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    int s[2];
    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, s));
    if (CHECK(fork()) == 0) {
        close(s[0]);
        int fd = recv_fd(s[1]);         /* never opened the file itself */
        char line[64] = "";
        FILE *f = fdopen(fd, "r");
        if (!f || !fgets(line, sizeof line, f))
            die("read");
        printf("child read through descriptor %d: %s", fd, line);
        _exit(0);
    }
    close(s[1]);
    int fd = CHECK(open("/etc/os-release", O_RDONLY));
    send_fd(s[0], fd);
    close(fd);
    wait(NULL);
    return 0;
}
