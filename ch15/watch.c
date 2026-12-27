/* Watches a directory and reports what happens to the files in it. */
#include <limits.h>
#include <poll.h>
#include <sys/inotify.h>
#include <unistd.h>
#include "../common/check.h"

static const char *describe(uint32_t m)
{
    if (m & IN_CREATE)      return "created";
    if (m & IN_CLOSE_WRITE) return "written and closed";
    if (m & IN_MOVED_FROM)  return "moved from";
    if (m & IN_MOVED_TO)    return "moved to";
    if (m & IN_DELETE)      return "deleted";
    if (m & IN_IGNORED)     return "watch removed";
    return "other";
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    const char *dir = argc > 1 ? argv[1] : ".";

    /* [add] */
    int fd = CHECK(inotify_init1(IN_CLOEXEC));
    CHECK(inotify_add_watch(fd, dir, IN_CREATE | IN_CLOSE_WRITE | IN_DELETE |
                                     IN_MOVED_FROM | IN_MOVED_TO));
    /* [/add] */
    printf("watching %s\n", dir);

    /* [read] */
    _Alignas(struct inotify_event) char buf[4096];
    struct pollfd p = { .fd = fd, .events = POLLIN };
    while (poll(&p, 1, 1000) > 0) {
        ssize_t n = CHECK(read(fd, buf, sizeof buf));
        for (char *q = buf; q < buf + n; ) {
            struct inotify_event *e = (struct inotify_event *)q;
            if (e->mask & IN_Q_OVERFLOW)
                printf("queue overflow: rescan the directory\n");
            else
                printf("%-20s %s%s\n", describe(e->mask),
                       e->len ? e->name : "",
                       e->cookie ? " (rename pair)" : "");
            q += sizeof *e + e->len;
        }
    }
    /* [/read] */
    return 0;
}
