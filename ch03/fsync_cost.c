/* Times small appends with and without a flush to the storage device. */
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static double ms_since(const struct timespec *a)
{
    struct timespec b;
    clock_gettime(CLOCK_MONOTONIC, &b);
    return (b.tv_sec - a->tv_sec) * 1e3 + (b.tv_nsec - a->tv_nsec) / 1e6;
}

static double run(const char *path, int sync_each, int count)
{
    char rec[64];
    memset(rec, 'r', sizeof rec);
    int fd = CHECK(open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644));
    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < count; i++) {
        CHECK(write(fd, rec, sizeof rec));
        if (sync_each)
            CHECK(fdatasync(fd));
    }
    double ms = ms_since(&t0);
    CHECK(close(fd));
    unlink(path);
    return ms;
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "records.bin";
    int count = 1000;
    printf("%d records of 64 bytes to %s\n", count, path);
    printf("write only        %8.1f ms\n", run(path, 0, count));
    printf("write + fdatasync %8.1f ms\n", run(path, 1, count));
    return 0;
}
