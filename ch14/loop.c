/* One thread, one epoll set: a timer, signals, another thread and input. */
#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/signalfd.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include "../common/check.h"

/* [source] */
struct source {
    int fd;
    void (*ready)(struct source *s);
};

static int ep;
static int running = 1;

static void watch(struct source *s)
{
    struct epoll_event ev = { .events = EPOLLIN, .data.ptr = s };
    CHECK(epoll_ctl(ep, EPOLL_CTL_ADD, s->fd, &ev));
}
/* [/source] */

/* [handlers] */
static void on_timer(struct source *s)
{
    uint64_t expirations;
    CHECK(read(s->fd, &expirations, sizeof expirations));
    printf("tick (%llu)\n", (unsigned long long)expirations);
}

static void on_signal(struct source *s)
{
    struct signalfd_siginfo si;
    CHECK(read(s->fd, &si, sizeof si));
    printf("got %s, leaving\n", strsignal((int)si.ssi_signo));
    running = 0;
}

static void on_event(struct source *s)
{
    uint64_t n;
    CHECK(read(s->fd, &n, sizeof n));
    printf("worker reports %llu results\n", (unsigned long long)n);
}
/* [/handlers] */

static void *worker(void *arg)
{
    int efd = *(int *)arg;
    for (int i = 0; i < 2; i++) {
        usleep(130000);
        uint64_t one = 1;
        CHECK(write(efd, &one, sizeof one));
    }
    return NULL;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* [setup] */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    CHECK_PT(pthread_sigmask(SIG_BLOCK, &set, NULL));

    ep = CHECK(epoll_create1(EPOLL_CLOEXEC));

    struct source timer = { CHECK(timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC)),
                            on_timer };
    struct itimerspec its = { .it_interval.tv_nsec = 100000000,
                              .it_value.tv_nsec = 100000000 };
    CHECK(timerfd_settime(timer.fd, 0, &its, NULL));

    struct source sig = { CHECK(signalfd(-1, &set, SFD_CLOEXEC)), on_signal };
    struct source evt = { CHECK(eventfd(0, EFD_CLOEXEC)), on_event };
    watch(&timer);
    watch(&sig);
    watch(&evt);
    /* [/setup] */

    pthread_t t;
    CHECK_PT(pthread_create(&t, NULL, worker, &evt.fd));
    if (CHECK(fork()) == 0) {
        usleep(420000);
        kill(getppid(), SIGTERM);
        _exit(0);
    }

    /* [run] */
    while (running) {
        struct epoll_event ev[8];
        int n = epoll_wait(ep, ev, 8, -1);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            die("epoll_wait");
        }
        for (int i = 0; i < n; i++) {
            struct source *s = ev[i].data.ptr;
            s->ready(s);
        }
    }
    /* [/run] */
    CHECK_PT(pthread_join(t, NULL));
    return 0;
}
