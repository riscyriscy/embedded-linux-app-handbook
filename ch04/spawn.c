/* Starts other programs and reports how each one ended. */
#define _GNU_SOURCE
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

extern char **environ;

/* [status] */
static void report(const char *what, int status)
{
    if (WIFEXITED(status))
        printf("%-12s exited with code %d\n", what, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        printf("%-12s killed by signal %d (%s)\n", what, WTERMSIG(status),
               strsignal(WTERMSIG(status)));
}
/* [/status] */

/* [fork] */
static int run_fork(char *const argv[])
{
    pid_t pid = CHECK(fork());
    if (pid == 0) {                     /* child */
        execvp(argv[0], argv);
        _exit(127);                     /* only reached if exec failed */
    }
    int status;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR)
            die("waitpid");
    }
    return status;
}
/* [/fork] */

/* [spawn] */
static int run_spawn(char *const argv[])
{
    pid_t pid;
    CHECK_PT(posix_spawnp(&pid, argv[0], NULL, NULL, argv, environ));
    int status;
    CHECK(waitpid(pid, &status, 0));
    return status;
}
/* [/spawn] */

int main(void)
{
    char *ok[]      = { "true", NULL };
    char *fails[]   = { "sh", "-c", "exit 3", NULL };
    char *crash[]   = { "sh", "-c", "kill -SEGV $$", NULL };
    char *missing[] = { "no-such-program", NULL };

    report("true", run_fork(ok));
    report("exit 3", run_fork(fails));
    report("crash", run_fork(crash));
    report("missing", run_fork(missing));
    report("spawn", run_spawn(fails));
    return 0;
}
