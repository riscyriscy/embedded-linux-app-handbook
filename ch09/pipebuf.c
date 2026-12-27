/* Writes from several processes stay whole only up to PIPE_BUF bytes. */
#include <limits.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

/* [torn] */
static int torn_records(size_t size)
{
    int p[2], writers = 4, count = 200;
    CHECK(pipe(p));
    for (int w = 0; w < writers; w++) {
        if (CHECK(fork()) == 0) {
            close(p[0]);
            char *rec = malloc(size);
            memset(rec, 'A' + w, size);         /* one letter per writer */
            for (int i = 0; i < count; i++)
                CHECK(write(p[1], rec, size));
            _exit(0);
        }
    }
    close(p[1]);
    int torn = 0;
    char *rec = malloc(size);
    for (;;) {
        size_t got = 0;
        ssize_t n;
        while (got < size && (n = read(p[0], rec + got, size - got)) > 0)
            got += (size_t)n;
        if (got < size)
            break;
        for (size_t i = 1; i < size; i++)
            if (rec[i] != rec[0]) { torn++; break; }
        usleep(100);                            /* a slow reader */
    }
    close(p[0]);
    while (wait(NULL) > 0)
        ;
    free(rec);
    return torn;
}
/* [/torn] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("PIPE_BUF is %d\n", PIPE_BUF);
    printf("records of %6d bytes: %d torn\n", PIPE_BUF, torn_records(PIPE_BUF));
    printf("records of %6d bytes: %d torn\n", 20000, torn_records(20000));
    return 0;
}
