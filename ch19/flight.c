/* A flight recorder: recent events held in memory, written out on a fault. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

/* [record] */
#define SLOTS 64                        /* a power of two */

struct event {
    uint64_t t_us;
    const char *what;                   /* a string literal */
    long a, b;
};

static struct event ring[SLOTS];
static atomic_uint head;

/* No formatting and no system call: cheap enough for the inner loop. */
static void record(const char *what, long a, long b)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    unsigned i = atomic_fetch_add(&head, 1);
    ring[i % SLOTS] = (struct event){
        (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u,
        what, a, b };
}
/* [/record] */

/* [dump] */
/* snprintf is not safe in a signal handler, so format by hand. */
static char *put(char *p, const char *s)
{
    for (int i = 0; s[i] && i < 40; i++)
        *p++ = s[i];
    return p;
}

static char *put_num(char *p, uint64_t v, int width)
{
    char d[24];
    int n = 0;
    do {
        d[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (width-- > n)
        *p++ = '0';
    while (n)
        *p++ = d[--n];
    return p;
}

static char *put_long(char *p, long v)
{
    if (v < 0) {
        *p++ = '-';
        return put_num(p, -(uint64_t)v, 1);
    }
    return put_num(p, (uint64_t)v, 1);
}

static void dump(int fd)
{
    unsigned end = atomic_load(&head);
    unsigned count = end < SLOTS ? end : SLOTS;
    for (unsigned k = end - count; k != end; k++) {     /* oldest first */
        const struct event *e = &ring[k % SLOTS];
        char line[128], *p = line;
        p = put_num(p, e->t_us / 1000000u, 1);
        *p++ = '.';
        p = put_num(p, e->t_us % 1000000u, 6);
        p = put(put(p, " "), e->what);
        p = put_long(put(p, " a="), e->a);
        p = put_long(put(p, " b="), e->b);
        *p++ = '\n';
        if (write(fd, line, (size_t)(p - line)) < 0)
            return;
    }
}
/* [/dump] */

/* [crash] */
static int dump_fd = -1;
static char crash_stack[65536];

static void on_crash(int sig)
{
    record("fatal signal", sig, 0);
    dump(dump_fd);
    raise(sig);             /* SA_RESETHAND: the default action, and a core */
}

static void install(const char *path)
{
    dump_fd = CHECK(open(path, O_WRONLY | O_CREAT | O_TRUNC, 0640));
    stack_t st = { .ss_sp = crash_stack, .ss_size = sizeof crash_stack };
    CHECK(sigaltstack(&st, NULL));      /* works after a stack overflow */
    struct sigaction sa = { .sa_handler = on_crash,
                            .sa_flags = SA_RESETHAND | SA_ONSTACK };
    int fatal[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
    for (int i = 0; i < 5; i++)
        CHECK(sigaction(fatal[i], &sa, NULL));
}
/* [/crash] */

int main(int argc, char **argv)
{
    install(argc > 1 ? argv[1] : "flight.txt");
    int *volatile reading = NULL;

    for (int n = 1; n <= 200; n++) {
        record("sample", n, 21000 + n % 7);
        if (n % 50 == 0)
            record("flushed", n, 0);
        if (n == 173) {
            record("sensor gone", n, 0);
            *reading = n;                       /* the bug */
        }
        usleep(1000);
    }
    return 0;
}
