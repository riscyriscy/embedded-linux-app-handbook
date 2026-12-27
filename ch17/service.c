/* A foreground service: one instance, a configuration file, reload, stop. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/signalfd.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"
#include "../common/notify.h"

struct config { int sample_hz; char name[32]; };

/* [lock] */
static void take_instance_lock(const char *path)
{
    int fd = CHECK(open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644));
    if (flock(fd, LOCK_EX | LOCK_NB) == -1) {
        if (errno == EWOULDBLOCK) {
            fprintf(stderr, "<3>another instance is running\n");
            exit(1);
        }
        die("flock");
    }
    CHECK(ftruncate(fd, 0));
    dprintf(fd, "%d\n", (int)getpid());
    /* The descriptor stays open: the kernel drops the lock when we exit. */
}
/* [/lock] */

/* [parse] */
/* The whole text must be a number from min to max. */
static int number(const char *s, long min, long max, int *out)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || errno || v < min || v > max)
        return -1;
    *out = (int)v;
    return 0;
}

/* Reads "key=value" lines into *out. On any error *out is left unchanged. */
static int load_config(const char *path, struct config *out)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "<3>%s: %s\n", path, strerror(errno));
        return -1;
    }
    struct config c = { .sample_hz = 100, .name = "gateway" };
    char line[128];
    int count = 0, errors = 0;
    while (fgets(line, sizeof line, f)) {
        count++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '#' || line[0] == '\0')
            continue;
        if (strncmp(line, "sample_hz=", 10) == 0 &&
            number(line + 10, 1, 1000, &c.sample_hz) == 0)
            continue;
        size_t len = strncmp(line, "name=", 5) == 0 ? strlen(line + 5) : 0;
        if (len > 0 && len < sizeof c.name) {
            memcpy(c.name, line + 5, len + 1);
            continue;
        }
        fprintf(stderr, "<3>%s:%d: bad line\n", path, count);
        errors++;
    }
    fclose(f);
    if (errors)
        return -1;
    *out = c;
    return 0;
}
/* [/parse] */

/* [main] */
/* A unit of Type=notify-reload needs the time the reload began. */
static void notify_reloading(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    char state[64];
    snprintf(state, sizeof state, "RELOADING=1\nMONOTONIC_USEC=%lld",
             (long long)t.tv_sec * 1000000 + t.tv_nsec / 1000);
    notify(state);
}

int main(int argc, char **argv)
{
    const char *conf = argc > 1 ? argv[1] : "/etc/gateway.conf";
    struct config cfg;
    setvbuf(stderr, NULL, _IOLBF, 0);

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGHUP);
    CHECK(sigprocmask(SIG_BLOCK, &set, NULL));
    int sfd = CHECK(signalfd(-1, &set, SFD_CLOEXEC));

    take_instance_lock("/tmp/gateway.lock");
    if (load_config(conf, &cfg) == -1)
        return 78;                      /* configuration error */

    fprintf(stderr, "<6>ready: %s at %d Hz\n", cfg.name, cfg.sample_hz);
    notify("READY=1");

    for (;;) {
        struct pollfd p = { .fd = sfd, .events = POLLIN };
        CHECK(poll(&p, 1, -1));
        struct signalfd_siginfo si;
        CHECK(read(sfd, &si, sizeof si));
        if (si.ssi_signo != SIGHUP)
            break;
        notify_reloading();
        if (load_config(conf, &cfg) == 0)
            fprintf(stderr, "<6>reloaded: %s at %d Hz\n",
                    cfg.name, cfg.sample_hz);
        else
            fprintf(stderr, "<4>keeping the old configuration\n");
        notify("READY=1");
    }
    notify("STOPPING=1");
    fprintf(stderr, "<6>stopping\n");
    return 0;
}
/* [/main] */
