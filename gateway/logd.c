/* Logger service: drains its ring and appends to a file in batches. */
#define _GNU_SOURCE
#include <signal.h>
#include "gw.h"

static volatile sig_atomic_t stop;
static void on_stop(int s) { (void)s; stop = 1; }

/* [flush] */
/* A failed write ends the service, and the unit restarts it. */
static void flush_or_die(FILE *f, const char *path)
{
    if (fflush(f) != 0 || ferror(f) || fdatasync(fileno(f)) == -1)
        die(path);
}
/* [/flush] */

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "samples.csv";
    struct sigaction sa = { .sa_handler = on_stop };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    struct ring *r = gw_ring(GW_RING_LOG);
    FILE *f = fopen(path, "a");
    if (!f)
        die(path);
    notify("READY=1");

    /* [drain] */
    unsigned written = 0, batch = 0, flushes = 0;
    uint64_t last_flush = gw_now_ns();
    while (!stop) {
        struct timespec limit;
        clock_gettime(CLOCK_MONOTONIC, &limit);
        limit.tv_sec += 1;                      /* wake to flush and to stop */
        sem_clockwait(&r->ready, CLOCK_MONOTONIC, &limit);
        struct sample s;
        while (ring_get(r, &s) == 0) {
            fprintf(f, "%llu,%u,%d\n", (unsigned long long)s.t_ns,
                    s.seq, s.milli_c);
            written++;
            batch++;
        }
        if (batch >= 500 ||
            (batch && gw_now_ns() - last_flush >= 5000000000u)) {
            flush_or_die(f, path);
            batch = 0;
            flushes++;
            last_flush = gw_now_ns();
        }
    }
    /* [/drain] */
    flush_or_die(f, path);
    if (fclose(f) != 0)
        die(path);
    fprintf(stderr, "<6>logd wrote %u records, %u flushes\n",
            written, flushes + 1);
    return 0;
}
