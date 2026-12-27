/* Sets a PWM output through sysfs: pwm CHIPDIR CHANNEL PERIOD_NS DUTY_NS. */
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#include "../common/check.h"

/* [write] */
/* Each sysfs attribute takes one value in one write. Returns 0 or -1. */
static int put_value(const char *dir, const char *name, unsigned long value)
{
    char path[PATH_MAX], text[24];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd == -1)
        return -1;
    int n = snprintf(text, sizeof text, "%lu", value);
    int rc = write(fd, text, (size_t)n) == n ? 0 : -1;
    int saved = errno;
    close(fd);
    errno = saved;
    return rc;
}

static void set_value(const char *dir, const char *name, unsigned long value)
{
    if (put_value(dir, name, value) == -1)
        die(name);
}
/* [/write] */

static unsigned long number(const char *s)
{
    char *end;
    errno = 0;
    unsigned long v = strtoul(s, &end, 10);
    if (*s < '0' || *s > '9' || *end != '\0' || errno) {
        fprintf(stderr, "pwm: '%s' is not a number\n", s);
        exit(2);
    }
    return v;
}

int main(int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "usage: pwm CHIPDIR CHANNEL PERIOD_NS DUTY_NS\n");
        return 2;
    }
    const char *chip = argv[1];
    unsigned long channel = number(argv[2]);
    unsigned long period = number(argv[3]), duty = number(argv[4]);
    if (duty > period) {
        fprintf(stderr, "pwm: the duty time is longer than the period\n");
        return 2;
    }

    /* [set] */
    char dir[PATH_MAX];
    snprintf(dir, sizeof dir, "%s/pwm%lu", chip, channel);
    if (put_value(chip, "export", channel) == -1 && errno != EBUSY)
        die("export");                  /* EBUSY: already exported */
    put_value(dir, "duty_cycle", 0);    /* may fail while period is 0 */
    set_value(dir, "period", period);
    set_value(dir, "duty_cycle", duty);
    set_value(dir, "enable", 1);
    /* [/set] */
    printf("%s: %lu ns high in every %lu ns\n", dir, duty, period);
    return 0;
}
