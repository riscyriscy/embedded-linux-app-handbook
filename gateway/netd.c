/* Network service: sends one summary each second to a server. */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/time.h>
#include "gw.h"
#include "../common/frame.h"

static volatile sig_atomic_t stop;
static void on_stop(int s) { (void)s; stop = 1; }

static int dial(const char *ip, int port)
{
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port) };
    inet_pton(AF_INET, ip, &a.sin_addr);
    struct timeval limit = { .tv_sec = 1 };
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
    unsigned unacked_ms = 10000;    /* give up on data that is never acked */
    setsockopt(fd, IPPROTO_TCP, TCP_USER_TIMEOUT, &unacked_ms,
               sizeof unacked_ms);
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == -1) {
        close(fd);
        return -1;
    }
    return fd;
}

/* [retry] */
#define RETRY_FIRST_MS 1000u
#define RETRY_MAX_MS   30000u

/* Doubles the step and returns the time of the next attempt. */
static uint64_t retry_time(unsigned *step_ms)
{
    *step_ms = *step_ms ? *step_ms * 2 : RETRY_FIRST_MS;
    if (*step_ms > RETRY_MAX_MS)
        *step_ms = RETRY_MAX_MS;
    unsigned r = 0;
    if (getrandom(&r, sizeof r, GRND_NONBLOCK) != (ssize_t)sizeof r)
        r = 0;
    /* between half the step and the whole step */
    unsigned ms = *step_ms / 2 + r % (*step_ms / 2 + 1);
    return gw_now_ns() + ms * 1000000ull;
}
/* [/retry] */

int main(int argc, char **argv)
{
    const char *ip = argc > 1 ? argv[1] : "127.0.0.1";
    struct sigaction sa = { .sa_handler = on_stop };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    struct in_addr checked;
    if (inet_pton(AF_INET, ip, &checked) != 1) {
        fprintf(stderr, "<3>%s: not an IPv4 address\n", ip);
        return 78;                  /* configuration error */
    }

    struct ring *r = gw_ring(GW_RING_NET);
    notify("READY=1");

    /* [summarise] */
    int fd = -1;
    uint64_t window = gw_now_ns();
    int64_t sum = 0;
    unsigned count = 0, sent = 0, lost = 0;
    unsigned step_ms = 0;               /* 0 while the link works */
    uint64_t retry_at = 0;
    while (!stop) {
        struct timespec limit;
        clock_gettime(CLOCK_MONOTONIC, &limit);
        limit.tv_sec += 1;
        sem_clockwait(&r->ready, CLOCK_MONOTONIC, &limit);
        struct sample s;
        while (ring_get(r, &s) == 0) {
            sum += s.milli_c;
            count++;
        }
        if (gw_now_ns() - window < 1000000000u || count == 0)
            continue;
        char msg[96];
        int len = snprintf(msg, sizeof msg, "mean_milli_c=%lld n=%u",
                           (long long)(sum / count), count);
        int dialling = fd == -1 && gw_now_ns() >= retry_at;
        if (dialling)
            fd = dial(ip, 5510);
        if (fd != -1 && frame_send(fd, 2, msg, (uint32_t)len) == 0) {
            sent++;
            step_ms = 0;
        } else {
            lost++;
            if (dialling || fd != -1)       /* an attempt failed */
                retry_at = retry_time(&step_ms);
            if (fd != -1)
                close(fd);
            fd = -1;
        }
        window = gw_now_ns();
        sum = 0;
        count = 0;
    }
    /* [/summarise] */
    fprintf(stderr, "<6>netd sent %u summaries, lost %u\n", sent, lost);
    return 0;
}
