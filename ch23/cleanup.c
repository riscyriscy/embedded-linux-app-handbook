/* One exit for every failure: two by hand, one with a compiler extension. */
#include <stdio.h>
#include <stdlib.h>

/* [goto] */
static int first_line(const char *path, char **out)
{
    int ret = -1;
    char *buf = NULL;
    FILE *f = fopen(path, "r");

    if (!f)
        goto done;
    buf = malloc(128);
    if (!buf)
        goto close;
    if (!fgets(buf, 128, f))
        goto close;             /* empty file */
    *out = buf;
    buf = NULL;                 /* the caller owns it now */
    ret = 0;
close:
    free(buf);
    fclose(f);
done:
    return ret;
}
/* [/goto] */

/* [do] */
static int first_line_once(const char *path, char **out)
{
    int ret = -1;
    char *buf = NULL;
    FILE *f = fopen(path, "r");

    do {
        if (!f)
            break;              /* no file, so there is nothing to read */
        buf = malloc(128);
        if (!buf || !fgets(buf, 128, f))
            break;              /* no memory or empty file: no line to give */
        *out = buf;
        buf = NULL;             /* the caller owns it now */
        ret = 0;
    } while (0);                /* runs once; break arrives here */

    free(buf);                  /* accepts NULL */
    if (f)                      /* fclose does not */
        fclose(f);
    return ret;
}
/* [/do] */

/* [auto] */
static void close_file(FILE **f) { if (*f) fclose(*f); }
static void free_text(char **p)  { free(*p); }

#define AUTO_FILE __attribute__((cleanup(close_file)))
#define AUTO_TEXT __attribute__((cleanup(free_text)))

static int first_line_auto(const char *path, char **out)
{
    AUTO_FILE FILE *f = fopen(path, "r");
    AUTO_TEXT char *buf = malloc(128);

    if (!f || !buf || !fgets(buf, 128, f))
        return -1;
    *out = buf;
    buf = NULL;                 /* the caller owns it now */
    return 0;
}
/* [/auto] */

static void show(int (*read_line)(const char *, char **), const char *path)
{
    char *line = NULL;

    if (read_line(path, &line) == 0)
        printf("%s: %s", path, line);
    else
        printf("%s: failed\n", path);
    free(line);
}

int main(void)
{
    FILE *f = fopen("/tmp/name.txt", "w");
    if (!f)
        return EXIT_FAILURE;
    fputs("gateway-7\n", f);
    fclose(f);

    show(first_line, "/tmp/name.txt");
    show(first_line, "/dev/null");
    show(first_line_once, "/tmp/name.txt");
    show(first_line_once, "/dev/null");
    show(first_line_auto, "/tmp/name.txt");
    show(first_line_auto, "/tmp/no-such-file");
    return 0;
}
