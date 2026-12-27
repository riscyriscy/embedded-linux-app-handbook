/* Logger service: drains its ring and appends to a file in batches. */
#define _GNU_SOURCE
#include <signal.h>
#include "gw.h"

static volatile sig_atomic_t stop;
static void on_stop(int s) { (void)s; stop = 1; }

/* [flush] */
#define LOG_MAX_BYTES (64L * 1024 * 1024)

/* Returns 0, or -1 if the batch did not reach storage. */
static int flush_batch(FILE *f)
{
    if (fflush(f) != 0 || ferror(f) || fdatasync(fileno(f)) == -1) {
        clearerr(f);                /* a full disk must not stop the work */
        return -1;
    }
    return 0;
}

/* Keeps one old file, so the two stay near twice the limit at most. */
static FILE *rotate(FILE *f, const char *path, long max)
{
    if (ftell(f) < max)
        return f;
    char old[512];
    snprintf(old, sizeof old, "%s.1", path);
    if (rename(path, old) == -1 && errno != ENOENT)
        return f;
    FILE *next = fopen(path, "a");
    if (!next)
        return f;                   /* try again after the next batch */
    fclose(f);
    return next;
}
/* [/flush] */

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "samples.csv";
    long max = LOG_MAX_BYTES;
    if (argc > 2) {
        char *end;
        max = strtol(argv[2], &end, 10);
        if (*end != '\0' || max < 1024) {
            fprintf(stderr, "usage: logd [FILE [MAX_BYTES]]\n");
            return 2;
        }
    }
    struct sigaction sa = { .sa_handler = on_stop };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    struct ring *r = gw_ring(GW_RING_LOG);
    FILE *f = fopen(path, "a");
    if (!f)
        die(path);
    notify("READY=1");

    /* [drain] */
    unsigned written = 0, batch = 0, flushes = 0, lost = 0;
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
            if (flush_batch(f) == -1) {
                if (lost == 0)
                    fprintf(stderr, "<3>%s: %s\n", path, strerror(errno));
                lost += batch;
            }
            f = rotate(f, path, max);
            batch = 0;
            flushes++;
            last_flush = gw_now_ns();
        }
    }
    /* [/drain] */
    if (flush_batch(f) == -1)
        lost += batch;
    if (fclose(f) != 0)
        die(path);
    if (lost)
        fprintf(stderr, "<4>logd could not write %u records\n", lost);
    fprintf(stderr, "<6>logd wrote %u records, %u flushes\n",
            written - lost, flushes + 1);
    return 0;
}
