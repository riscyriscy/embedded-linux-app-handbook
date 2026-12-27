/* Command line parsing with getopt_long. */
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <sysexits.h>

/* [table] */
struct options {
    const char *config;
    long interval_ms;
    int foreground;
    int verbose;
};

static const struct option longopts[] = {
    { "config",     required_argument, NULL, 'c' },
    { "interval",   required_argument, NULL, 'i' },
    { "foreground", no_argument,       NULL, 'f' },
    { "verbose",    no_argument,       NULL, 'v' },
    { "help",       no_argument,       NULL, 'h' },
    { 0 }
};

static void usage(FILE *out, const char *prog)
{
    fprintf(out, "Usage: %s [options] [channel...]\n"
            "  -c, --config FILE   configuration file\n"
            "  -i, --interval MS   sampling interval, 10 to 60000\n"
            "  -f, --foreground    stay in the foreground\n"
            "  -v, --verbose       more messages; may be repeated\n"
            "  -h, --help          show this text and exit\n", prog);
}
/* [/table] */

/* [number] */
static int parse_long(const char *s, long min, long max, long *out)
{
    char *end;

    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || end == s || *end != '\0' || v < min || v > max)
        return -1;
    *out = v;
    return 0;
}
/* [/number] */

/* [parse] */
static int parse_options(int argc, char *argv[], struct options *o)
{
    int c;

    while ((c = getopt_long(argc, argv, "c:i:fvh", longopts, NULL)) != -1) {
        switch (c) {
        case 'c':
            o->config = optarg;
            break;
        case 'i':
            if (parse_long(optarg, 10, 60000, &o->interval_ms) == -1) {
                fprintf(stderr, "%s: bad interval '%s'\n", argv[0], optarg);
                return -1;
            }
            break;
        case 'f':
            o->foreground = 1;
            break;
        case 'v':
            o->verbose++;
            break;
        case 'h':
            usage(stdout, argv[0]);
            exit(EXIT_SUCCESS);
        default:                /* getopt_long has printed the reason */
            return -1;
        }
    }
    return 0;
}
/* [/parse] */

/* [main] */
int main(int argc, char *argv[])
{
    struct options o = { .config = "/etc/gateway.conf", .interval_ms = 1000 };

    if (parse_options(argc, argv, &o) == -1) {
        fprintf(stderr, "Try '%s --help'.\n", argv[0]);
        return EX_USAGE;
    }
    printf("config=%s interval=%ld foreground=%d verbose=%d\n",
           o.config, o.interval_ms, o.foreground, o.verbose);
    for (int i = optind; i < argc; i++)
        printf("channel %s\n", argv[i]);
    return 0;
}
/* [/main] */
