/* Shared definitions of the sensor gateway. */
#ifndef GW_H
#define GW_H
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "../ch11/ring.h"
#include "../common/check.h"
#include "../common/notify.h"

/* [names] */
/* One ring for each consumer: a ring has exactly one reader. */
#define GW_RING_LOG "/gw-ring-log"
#define GW_RING_NET "/gw-ring-net"
#define GW_CTL_RUN  "/run/gateway/ctl"      /* under the systemd unit */
#define GW_CTL_DEV  "/tmp/gateway.ctl"      /* started by hand */
/* [/names] */

/* [attach] */
#define GW_ATTACH_MS 2000          /* longest wait for the creator */

static inline void gw_stale(const char *name)
{
    fprintf(stderr, "<3>%s: stale or unfinished, remove /dev/shm%s\n",
            name, name);
    exit(1);
}

/* Creates the ring if it is missing, or attaches to the existing one. */
static inline struct ring *gw_ring(const char *name)
{
    int created = 1;
    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0660);
    if (fd == -1 && errno == EEXIST) {
        created = 0;
        fd = shm_open(name, O_RDWR, 0);
    }
    if (fd == -1)
        die(name);
    if (created)
        CHECK(ftruncate(fd, sizeof(struct ring)));
    else {
        struct stat st;
        for (int ms = 0; ; ms++) {          /* the creator may be busy */
            CHECK(fstat(fd, &st));
            if (st.st_size == (off_t)sizeof(struct ring))
                break;
            if (st.st_size != 0 || ms == GW_ATTACH_MS)
                gw_stale(name);             /* another layout, or no creator */
            usleep(1000);
        }
    }
    struct ring *r = mmap(NULL, sizeof *r, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, 0);
    if (r == MAP_FAILED)
        die("mmap");
    close(fd);
    if (created) {
        CHECK(sem_init(&r->ready, 1, 0));
        r->version = 1;
        atomic_thread_fence(memory_order_release);
        r->magic = RING_MAGIC;
    } else {
        for (int ms = 0; *(volatile uint32_t *)&r->magic != RING_MAGIC; ms++) {
            if (ms == GW_ATTACH_MS)
                gw_stale(name);
            usleep(1000);
        }
        atomic_thread_fence(memory_order_acquire);
        if (r->version != 1) {
            fprintf(stderr, "%s: wrong version\n", name);
            exit(1);
        }
    }
    return r;
}
/* [/attach] */

static inline uint64_t gw_now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}
#endif
