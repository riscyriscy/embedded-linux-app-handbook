/* Runs a command and reads its output through a pipe, without a shell. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

extern char **environ;

/* [capture] */
static int capture(char *const argv[], char *out, size_t cap)
{
    int p[2];
    CHECK(pipe2(p, O_CLOEXEC));

    posix_spawn_file_actions_t fa;
    CHECK_PT(posix_spawn_file_actions_init(&fa));
    CHECK_PT(posix_spawn_file_actions_adddup2(&fa, p[1], STDOUT_FILENO));

    pid_t pid;
    CHECK_PT(posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ));
    posix_spawn_file_actions_destroy(&fa);
    close(p[1]);                /* or the read below never sees the end */

    size_t len = 0;
    ssize_t n;
    while (len + 1 < cap && (n = read(p[0], out + len, cap - 1 - len)) != 0) {
        if (n == -1 && errno != EINTR)
            die("read");
        if (n > 0)
            len += (size_t)n;
    }
    out[len] = '\0';
    close(p[0]);

    int status;
    CHECK(waitpid(pid, &status, 0));
    return status;
}
/* [/capture] */

int main(void)
{
    char out[256];
    char *cmd[] = { "uname", "-s", "-r", NULL };
    int st = capture(cmd, out, sizeof out);
    printf("status %d, output: %s", WEXITSTATUS(st), out);
    return 0;
}
