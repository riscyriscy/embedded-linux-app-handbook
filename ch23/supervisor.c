/* A supervisor process that restarts a worker, with a limit. */
#include <signal.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static int worker(int generation)
{
    usleep(100000);
    if (generation < 3) {
        printf("worker %d: crashing\n", generation);
        abort();
    }
    printf("worker %d: finished its job\n", generation);
    return 0;
}

/* [supervise] */
int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    int delay_ms = 100;
    for (int generation = 1; generation <= 5; generation++) {
        pid_t pid = CHECK(fork());
        if (pid == 0)
            _exit(worker(generation));

        int status;
        CHECK(waitpid(pid, &status, 0));
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            printf("supervisor: worker completed\n");
            return 0;
        }
        printf("supervisor: restart in %d ms\n", delay_ms);
        usleep((useconds_t)delay_ms * 1000);
        delay_ms *= 2;
    }
    printf("supervisor: giving up\n");
    return 1;
}
/* [/supervise] */
