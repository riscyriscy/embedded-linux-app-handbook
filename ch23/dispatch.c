/* A command table: one row for each command. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct device { int rate_hz; };

/* [handlers] */
typedef int (*command_fn)(struct device *d, char **argv);

static int do_status(struct device *d, char **argv)
{
    (void)argv;
    printf("rate %d Hz\n", d->rate_hz);
    return 0;
}

static int do_rate(struct device *d, char **argv)
{
    char *end;
    long hz = strtol(argv[1], &end, 10);

    if (*end != '\0' || hz < 1 || hz > 1000)
        return -1;
    d->rate_hz = (int)hz;
    puts("ok");
    return 0;
}
/* [/handlers] */

/* [table] */
static const struct command {
    const char *name;
    int argc;                   /* words expected, including the name */
    command_fn run;
    const char *usage;
} commands[] = {
    { "status", 1, do_status, "status" },
    { "rate",   2, do_rate,   "rate HZ, 1 to 1000" },
};

static void dispatch(struct device *d, char *line)
{
    char *argv[4], *save;
    int argc = 0;

    for (char *w = strtok_r(line, " \n", &save); w && argc < 4;
         w = strtok_r(NULL, " \n", &save))
        argv[argc++] = w;
    if (argc == 0)
        return;
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        const struct command *c = &commands[i];
        if (strcmp(argv[0], c->name) != 0)
            continue;
        if (argc != c->argc || c->run(d, argv) != 0)
            printf("error: usage: %s\n", c->usage);
        return;
    }
    printf("error: unknown command '%s'\n", argv[0]);
}
/* [/table] */

int main(void)
{
    struct device d = { .rate_hz = 10 };
    const char *input[] = { "status", "rate 50", "rate fast", "rate",
                            "reboot", "status" };

    for (size_t i = 0; i < sizeof input / sizeof input[0]; i++) {
        char line[64];
        snprintf(line, sizeof line, "%s", input[i]);
        printf("> %s\n", line);
        dispatch(&d, line);
    }
    return 0;
}
