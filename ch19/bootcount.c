/* Counts starts that never reached a healthy state, to break a restart loop. */
#include <fcntl.h>
#include <unistd.h>
#include "../common/check.h"

#define LIMIT 3

/* [count] */
static int read_count(const char *path)
{
    FILE *f = fopen(path, "r");
    int n = 0;
    if (f) {
        if (fscanf(f, "%d", &n) != 1)
            n = 0;
        fclose(f);
    }
    return n;
}

static void write_count(const char *path, int n)
{
    FILE *f = fopen(path, "w");
    if (!f)
        die(path);
    fprintf(f, "%d\n", n);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
}
/* [/count] */

int main(int argc, char **argv)
{
    const char *path = "starts";
    int healthy = argc > 1 && strcmp(argv[1], "healthy") == 0;

    /* [decide] */
    int n = read_count(path) + 1;
    write_count(path, n);                   /* count before doing anything */
    if (n > LIMIT) {
        printf("start %d: too many failures, running in safe mode\n", n);
        return 0;
    }
    printf("start %d: normal mode\n", n);
    if (healthy)
        write_count(path, 0);               /* after a period of good service */
    /* [/decide] */
    return 0;
}
