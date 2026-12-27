/* Shows that fork copies pages only when one side writes to them. */
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

#define SIZE (64u << 20)

/* [rollup] */
static void show(const char *when)
{
    FILE *f = fopen("/proc/self/smaps_rollup", "r");
    if (!f)
        die("smaps_rollup");
    char line[128];
    long rss = 0, shared = 0, private_dirty = 0, v;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "Rss: %ld", &v) == 1) rss = v;
        if (sscanf(line, "Shared_Dirty: %ld", &v) == 1) shared = v;
        if (sscanf(line, "Private_Dirty: %ld", &v) == 1) private_dirty = v;
    }
    fclose(f);
    printf("%-28s rss %6ld kB  shared %6ld  private %6ld\n",
           when, rss, shared, private_dirty);
}
/* [/rollup] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    char *buf = malloc(SIZE);
    if (!buf)
        die("malloc");
    show("parent, buffer not touched");
    memset(buf, 1, SIZE);
    show("parent, buffer written");

    pid_t pid = CHECK(fork());
    if (pid == 0) {
        show("child, after fork");
        memset(buf, 2, SIZE / 2);
        /* Without this the compiler removes a store that nothing reads. */
        __asm__ volatile("" : : "r"(buf) : "memory");
        show("child, wrote half");
        _exit(0);
    }
    CHECK(waitpid(pid, NULL, 0));
    show("parent, child has exited");
    free(buf);
    return 0;
}
