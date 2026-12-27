/* Drives an output line and waits for edges on an input, with the v2 API. */
#include <fcntl.h>
#include <linux/gpio.h>
#include <stdint.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "../common/check.h"

/* [request] */
static int request_line(int chip, unsigned offset, uint64_t flags,
                        unsigned debounce_us)
{
    struct gpio_v2_line_request req = { .num_lines = 1 };
    req.offsets[0] = offset;
    req.config.flags = flags;
    if (debounce_us) {              /* ignore changes shorter than this */
        req.config.num_attrs = 1;
        req.config.attrs[0].mask = 1;       /* bit 0 is offsets[0] */
        req.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_DEBOUNCE;
        req.config.attrs[0].attr.debounce_period_us = debounce_us;
    }
    snprintf(req.consumer, sizeof req.consumer, "gateway");
    CHECK(ioctl(chip, GPIO_V2_GET_LINE_IOCTL, &req));
    return req.fd;                  /* a descriptor for just these lines */
}

static void set_line(int fd, int on)
{
    struct gpio_v2_line_values v = { .bits = (uint64_t)on, .mask = 1 };
    CHECK(ioctl(fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v));
}
/* [/request] */

/* A line offset from the command line, below the chip's line count. */
static unsigned line_offset(const char *s, unsigned lines)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || errno || v < 0 || v >= (long)lines) {
        fprintf(stderr, "gpio: '%s' is not a line from 0 to %u\n", s, lines - 1);
        exit(2);
    }
    return (unsigned)v;
}

int main(int argc, char **argv)
{
    if (argc != 4 && argc != 5) {
        fprintf(stderr, "usage: gpio /dev/gpiochipN LED_OFFSET BUTTON_OFFSET"
                        " [DEBOUNCE_MS]\n");
        return 2;
    }
    unsigned debounce_us = 5000;            /* a typical push button */
    if (argc == 5) {
        char *end;
        unsigned long ms = strtoul(argv[4], &end, 10);
        if (end == argv[4] || *end != '\0' || ms > 1000) {
            fprintf(stderr, "gpio: '%s' is not 0 to 1000 ms\n", argv[4]);
            return 2;
        }
        debounce_us = (unsigned)ms * 1000;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    int chip = CHECK(open(argv[1], O_RDONLY | O_CLOEXEC));
    struct gpiochip_info info;
    CHECK(ioctl(chip, GPIO_GET_CHIPINFO_IOCTL, &info));
    printf("%s: %s, %u lines\n", info.name, info.label, info.lines);

    int led = request_line(chip, line_offset(argv[2], info.lines),
                           GPIO_V2_LINE_FLAG_OUTPUT, 0);
    int btn = request_line(chip, line_offset(argv[3], info.lines),
                           GPIO_V2_LINE_FLAG_INPUT |
                           GPIO_V2_LINE_FLAG_EDGE_FALLING |
                           GPIO_V2_LINE_FLAG_BIAS_PULL_UP, debounce_us);
    close(chip);                    /* the line descriptors remain */

    /* [edges] */
    int on = 0;
    struct pollfd p = { .fd = btn, .events = POLLIN };
    while (poll(&p, 1, 10000) > 0) {
        struct gpio_v2_line_event ev;
        CHECK(read(btn, &ev, sizeof ev));
        printf("press %u at %llu ns\n", ev.seqno,
               (unsigned long long)ev.timestamp_ns);
        set_line(led, on = !on);
    }
    /* [/edges] */
    return 0;
}
