/* A framed TCP server and a client with time limits: tcp serve | tcp send. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <time.h>
#include "../common/check.h"
#include "../common/frame.h"

#define PORT "5510"

/* [listen] */
static int listen_tcp(const char *port)
{
    struct addrinfo hints = { .ai_socktype = SOCK_STREAM,
                              .ai_flags = AI_PASSIVE };
    struct addrinfo *ai, *p;
    int e = getaddrinfo(NULL, port, &hints, &ai);
    if (e != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(e));
        exit(1);
    }
    /* Prefer IPv6, which can serve IPv4 clients too, if the kernel has it. */
    int fd = -1;
    for (int want = AF_INET6; fd == -1; want = AF_INET) {
        for (p = ai; p; p = p->ai_next)
            if (p->ai_family == want &&
                (fd = socket(want, SOCK_STREAM | SOCK_CLOEXEC, 0)) != -1)
                break;
        if (want == AF_INET)
            break;
    }
    if (fd == -1)
        die("socket");
    int on = 1, off = 0;
    CHECK(setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on));
    if (p->ai_family == AF_INET6)
        CHECK(setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof off));
    CHECK(bind(fd, p->ai_addr, p->ai_addrlen));
    CHECK(listen(fd, 8));
    printf("listening on port %s, IPv%d\n", port,
           p->ai_family == AF_INET6 ? 6 : 4);
    freeaddrinfo(ai);
    return fd;
}
/* [/listen] */

/* [connect] */
/* Tries every address of the host, each with a time limit. */
static int connect_within(const char *host, const char *port, int ms)
{
    struct addrinfo hints = { .ai_socktype = SOCK_STREAM }, *ai, *p;
    if (getaddrinfo(host, port, &hints, &ai) != 0)
        return -1;
    int fd = -1;
    for (p = ai; p; p = p->ai_next) {
        fd = socket(p->ai_family, p->ai_socktype | SOCK_NONBLOCK, 0);
        if (fd == -1)
            continue;
        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0)
            break;
        struct pollfd w = { .fd = fd, .events = POLLOUT };
        int err = 0;
        socklen_t len = sizeof err;
        if (errno == EINPROGRESS) {
            int ready = poll(&w, 1, ms);
            if (ready == 1 &&
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) == 0 &&
                err == 0)
                break;
            if (ready == 0)
                errno = ETIMEDOUT;      /* poll leaves errno alone here */
        }
        if (err)
            errno = err;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(ai);
    return fd;
}
/* [/connect] */

/* [options] */
static void tune(int fd)
{
    int on = 1, idle = 10, interval = 5, probes = 3;
    unsigned unacked_ms = 25000;    /* idle + interval * probes */
    struct timeval limit = { .tv_sec = 2 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
    setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on);
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof interval);
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &probes, sizeof probes);
    setsockopt(fd, IPPROTO_TCP, TCP_USER_TIMEOUT, &unacked_ms,
               sizeof unacked_ms);
}
/* [/options] */

static void serve(void)
{
    int lfd = listen_tcp(PORT);
    for (;;) {
        int c = accept(lfd, NULL, NULL);
        if (c == -1)
            continue;
        tune(c);
        char buf[FRAME_MAX];
        struct frame_hdr h;
        int r;
        while ((r = frame_recv(c, &h, buf, sizeof buf)) == 1)
            printf("received %.*s\n", (int)h.length, buf);
        printf("client gone: %s\n", r == 0 ? "closed" : strerror(errno));
        close(c);
    }
}

/* [retry] */
static int send_with_retry(const char *host, const char *text)
{
    int delay_ms = 100;
    for (int attempt = 1; attempt <= 5; attempt++) {
        int fd = connect_within(host, PORT, 1000);
        if (fd != -1) {
            int flags = fcntl(fd, F_GETFL);
            fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
            tune(fd);
            int rc = frame_send(fd, 1, text, (uint32_t)strlen(text));
            close(fd);
            return rc;
        }
        printf("attempt %d: %s, waiting %d ms\n",
               attempt, strerror(errno), delay_ms);
        struct timespec t = { delay_ms / 1000, delay_ms % 1000 * 1000000L };
        nanosleep(&t, NULL);
        delay_ms *= 2;                      /* back off */
    }
    return -1;
}
/* [/retry] */

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    if (argc == 2 && strcmp(argv[1], "serve") == 0)
        serve();
    if (argc == 3 && strcmp(argv[1], "send") == 0)
        return send_with_retry("localhost", argv[2]) == 0 ? 0 : 1;
    fprintf(stderr, "usage: tcp serve | tcp send TEXT\n");
    return 2;
}
