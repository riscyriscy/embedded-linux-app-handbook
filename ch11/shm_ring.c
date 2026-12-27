/* Two processes share the ring: a producer and a consumer. */
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"
#include "ring.h"

#define NAME "/demo-ring"
#define COUNT 100000u

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

/* [create] */
static struct ring *ring_create(const char *name)
{
    shm_unlink(name);
    int fd = CHECK(shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600));
    CHECK(ftruncate(fd, sizeof(struct ring)));
    struct ring *r = mmap(NULL, sizeof *r, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, 0);
    if (r == MAP_FAILED)
        die("mmap");
    close(fd);                              /* the mapping stays */
    CHECK(sem_init(&r->ready, 1, 0));       /* 1: shared between processes */
    r->version = 1;
    atomic_thread_fence(memory_order_release);
    r->magic = RING_MAGIC;                  /* last: marks it as ready */
    return r;
}
/* [/create] */

/* [consume] */
static void consume(struct ring *r)
{
    struct sample s;
    uint32_t expected = 0, gaps = 0, got = 0;
    uint64_t total_latency = 0;
    for (;;) {
        while (sem_wait(&r->ready) == -1 && errno == EINTR)
            ;
        if (ring_get(r, &s) == -1)
            continue;
        if (s.seq == UINT32_MAX)
            break;                          /* end marker */
        if (s.seq != expected)
            gaps += s.seq - expected;
        expected = s.seq + 1;
        total_latency += now_ns() - s.t_ns;
        got++;
    }
    printf("received %u, missing %u, mean latency %.1f us\n",
           got, gaps, got ? total_latency / 1e3 / got : 0.0);
}
/* [/consume] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    struct ring *r = ring_create(NAME);

    if (CHECK(fork()) == 0) {
        consume(r);
        _exit(0);
    }
    /* [produce] */
    for (uint32_t i = 0; i < COUNT; i++) {
        struct sample s = { now_ns(), i, 21500 };
        ring_put(r, &s);                    /* drops when full */
        if (i % 100 == 99)
            usleep(1000);                   /* 100 samples each millisecond */
    }
    struct sample end = { 0, UINT32_MAX, 0 };
    while (ring_put(r, &end) == -1)
        usleep(1000);
    /* [/produce] */
    wait(NULL);
    printf("sent %u, dropped %u\n", COUNT, atomic_load(&r->dropped));
    munmap(r, sizeof *r);
    shm_unlink(NAME);
    return 0;
}
