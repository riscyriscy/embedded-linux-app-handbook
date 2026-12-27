/* Store and forward: keep records on disk until the far end has them. */
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../common/check.h"

/* [open] */
struct spool {
    int dir;                    /* descriptor of the spool directory */
    unsigned long head, tail;   /* oldest record, and the next number */
    unsigned long limit, dropped;
};

static void spool_name(char *out, size_t size, unsigned long n)
{
    snprintf(out, size, "%010lu", n);
}

static void spool_open(struct spool *s, const char *path, unsigned long limit)
{
    *s = (struct spool){ .head = 1, .tail = 1, .limit = limit };
    if (mkdir(path, 0700) == -1 && errno != EEXIST)
        die("mkdir");
    s->dir = CHECK(open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC));

    DIR *d = opendir(path);
    if (!d)
        die("opendir");
    unsigned long low = 0, high = 0;
    for (struct dirent *e; (e = readdir(d)) != NULL; ) {
        char *end;
        unsigned long n = strtoul(e->d_name, &end, 10);
        if (n == 0 || *end != '\0')
            continue;           /* ".", ".." and unfinished "tmp" */
        if (low == 0 || n < low)
            low = n;
        if (n > high)
            high = n;
    }
    closedir(d);
    if (high) {
        s->head = low;
        s->tail = high + 1;
    }
}
/* [/open] */

/* [put] */
static void spool_put(struct spool *s, const char *record)
{
    char name[24];

    while (s->tail - s->head >= s->limit) {     /* full: drop the oldest */
        spool_name(name, sizeof name, s->head++);
        CHECK(unlinkat(s->dir, name, 0));
        s->dropped++;
    }
    int fd = CHECK(openat(s->dir, "tmp", O_WRONLY | O_CREAT | O_TRUNC, 0600));
    CHECK(write(fd, record, strlen(record)));
    CHECK(fsync(fd));
    CHECK(close(fd));
    spool_name(name, sizeof name, s->tail++);
    CHECK(renameat(s->dir, "tmp", s->dir, name));
    CHECK(fsync(s->dir));
}
/* [/put] */

/* [drain] */
static void spool_drain(struct spool *s, int (*send)(const char *))
{
    while (s->head != s->tail) {
        char name[24], record[256];
        spool_name(name, sizeof name, s->head);
        int fd = CHECK(openat(s->dir, name, O_RDONLY));
        ssize_t n = CHECK(read(fd, record, sizeof record - 1));
        close(fd);
        record[n] = '\0';
        if (send(record) != 0)
            return;                     /* keep it for next time */
        CHECK(unlinkat(s->dir, name, 0));
        s->head++;
    }
}
/* [/drain] */

static int link_up;

static int send_record(const char *record)
{
    if (!link_up)
        return -1;
    printf("sent: %s\n", record);
    return 0;
}

int main(void)
{
    const char *path = "/tmp/spool-demo";
    struct spool s;
    char record[32];

    spool_open(&s, path, 4);
    for (int i = 1; i <= 5; i++) {
        snprintf(record, sizeof record, "sample %d", i);
        spool_put(&s, record);
        spool_drain(&s, send_record);
    }
    printf("link down: %lu waiting, %lu dropped\n", s.tail - s.head, s.dropped);
    close(s.dir);

    spool_open(&s, path, 4);                        /* as after a restart */
    printf("restarted: %lu waiting\n", s.tail - s.head);
    link_up = 1;
    spool_drain(&s, send_record);
    printf("link up: %lu waiting\n", s.tail - s.head);
    close(s.dir);
    return 0;
}
