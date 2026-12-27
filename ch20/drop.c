/* Does the privileged step first, then gives up root for good. */
#define _GNU_SOURCE
#include <grp.h>
#include <netinet/in.h>
#include <pwd.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../common/check.h"

/* [drop] */
static void drop_privileges(const char *user)
{
    struct passwd *pw = getpwnam(user);
    if (!pw) {
        fprintf(stderr, "no user %s\n", user);
        exit(1);
    }
    CHECK(setgroups(0, NULL));                  /* supplementary groups */
    CHECK(setresgid(pw->pw_gid, pw->pw_gid, pw->pw_gid));
    CHECK(setresuid(pw->pw_uid, pw->pw_uid, pw->pw_uid));
    CHECK(prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0));
    if (setuid(0) != -1) {                      /* must not be possible */
        fprintf(stderr, "privileges not dropped\n");
        exit(1);
    }
}
/* [/drop] */

static void show(const char *when)
{
    printf("%-14s uid %u gid %u\n", when, getuid(), getgid());
}

int main(void)
{
    show("start");
    int s = CHECK(socket(AF_INET, SOCK_STREAM, 0));
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(502) };
    CHECK(bind(s, (struct sockaddr *)&a, sizeof a));    /* a low port */
    printf("bound port 502\n");
    drop_privileges("nobody");
    show("after drop");
    CHECK(listen(s, 4));
    printf("listening as nobody\n");
    return 0;
}
