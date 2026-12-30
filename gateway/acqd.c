/* Acquisition service: samples on a timer, feeds the rings, answers control. */
#define _GNU_SOURCE
#include <signal.h>
#include <sys/epoll.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <sys/un.h>
#include "gw.h"
#include "hal.h"

static int rate_hz = 100;
static uint32_t seq, read_errors;

static void set_rate(int timer, int hz)
{
    long ns = 1000000000L / hz;
    struct itimerspec its = {
        .it_interval = { ns / 1000000000L, ns % 1000000000L },
        .it_value    = { ns / 1000000000L, ns % 1000000000L },
    };
    CHECK(timerfd_settime(timer, 0, &its, NULL));
    rate_hz = hz;
}

/* [sample] */
static int take_sample(struct sensor *sensor, struct ring *log_ring,
                       struct ring *net_ring)
{
    struct sample s = { .t_ns = gw_now_ns(), .seq = seq++ };
    if (sensor->read_milli_c(sensor->ctx, &s.milli_c) == -1) {
        read_errors++;
        return -1;
    }
    ring_put(log_ring, &s);             /* each drops alone when full */
    ring_put(net_ring, &s);
    return 0;
}
/* [/sample] */

/* [control] */
struct server {
    int timer;
    struct ring *log_ring, *net_ring;
};

/* A command returns NULL for the status line, or the error to send. */
static const char *do_status(struct server *s, const char *arg)
{
    (void)s;
    return *arg ? "error unknown command" : NULL;
}

static const char *do_rate(struct server *s, const char *arg)
{
    char *end;
    long hz = strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || hz < 1 || hz > 1000)
        return "error rate is 1 to 1000";
    set_rate(s->timer, (int)hz);
    return NULL;
}

static const struct command {
    const char *name;
    const char *(*run)(struct server *s, const char *arg);
} commands[] = {
    { "status", do_status },
    { "rate",   do_rate },
};

/* The name ends at a space or at the end; the rest is the argument. */
static const char *dispatch(struct server *s, const char *req)
{
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        size_t len = strlen(commands[i].name);
        if (strncmp(req, commands[i].name, len) == 0 &&
            (req[len] == '\0' || req[len] == ' '))
            return commands[i].run(s, req + len);
    }
    return "error unknown command";
}

static void control(int lfd, int timer, struct ring *a, struct ring *b)
{
    int c = accept4(lfd, NULL, NULL, SOCK_CLOEXEC);
    if (c == -1)
        return;
    struct timeval limit = { .tv_usec = 100000 };
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    char req[64], rsp[160];
    ssize_t n = recv(c, req, sizeof req - 1, 0);
    if (n > 0) {
        req[n - (req[n - 1] == '\n')] = '\0';     /* drop a typed newline */
        struct server s = { timer, a, b };
        const char *bad = dispatch(&s, req);
        if (bad)
            snprintf(rsp, sizeof rsp, "%s", bad);
        else
            snprintf(rsp, sizeof rsp,
                     "ok rate=%d samples=%u errors=%u dropped=%u/%u",
                     rate_hz, seq, read_errors,
                     atomic_load(&a->dropped), atomic_load(&b->dropped));
        send(c, rsp, strlen(rsp), MSG_NOSIGNAL);
    }
    close(c);
}
/* [/control] */

static int listen_ctl(const char *path)
{
    int fd = CHECK(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    strcpy(a.sun_path, path);
    unlink(path);
    mode_t old = umask(0117);
    CHECK(bind(fd, (struct sockaddr *)&a, sizeof a));
    umask(old);
    CHECK(listen(fd, 4));
    return fd;
}

static void watch(int ep, int fd)
{
    struct epoll_event ev = { .events = EPOLLIN, .data.fd = fd };
    CHECK(epoll_ctl(ep, EPOLL_CTL_ADD, fd, &ev));
}

int main(void)
{
    struct sim_sensor sim = { 21000, 25 };
    struct sensor sensor = { &sim, sim_read };

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    CHECK(sigprocmask(SIG_BLOCK, &set, NULL));

    struct ring *log_ring = gw_ring(GW_RING_LOG);
    struct ring *net_ring = gw_ring(GW_RING_NET);
    int sfd = CHECK(signalfd(-1, &set, SFD_CLOEXEC));
    int timer = CHECK(timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC));
    /* systemd sets RUNTIME_DIRECTORY for a unit with RuntimeDirectory= */
    const char *ctl = getenv("RUNTIME_DIRECTORY") ? GW_CTL_RUN : GW_CTL_DEV;
    int lfd = listen_ctl(ctl);
    set_rate(timer, rate_hz);

    int ep = CHECK(epoll_create1(EPOLL_CLOEXEC));
    watch(ep, sfd);
    watch(ep, timer);
    watch(ep, lfd);
    fprintf(stderr, "<6>acqd ready at %d Hz\n", rate_hz);
    notify("READY=1");

    /* [loop] */
    for (;;) {
        struct epoll_event ev[4];
        int n = epoll_wait(ep, ev, 4, -1);
        if (n == -1 && errno != EINTR)
            die("epoll_wait");
        for (int i = 0; i < n; i++) {
            if (ev[i].data.fd == sfd)
                goto stop;
            if (ev[i].data.fd == lfd) {
                control(lfd, timer, log_ring, net_ring);
            } else {
                uint64_t due;
                CHECK(read(timer, &due, sizeof due));
                if (take_sample(&sensor, log_ring, net_ring) == 0)
                    notify("WATCHDOG=1");   /* a sample proves health */
            }
        }
    }
    /* [/loop] */
stop:
    notify("STOPPING=1");
    fprintf(stderr, "<6>acqd stopping after %u samples\n", seq);
    unlink(ctl);
    return 0;
}
