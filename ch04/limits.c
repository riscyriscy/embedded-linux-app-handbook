/* A resource limit turns a runaway allocation into an error it can report. */
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>
#include "../common/check.h"

int main(void)
{
    /* [as] */
    struct rlimit as = { .rlim_cur = 256u << 20, .rlim_max = 256u << 20 };
    CHECK(setrlimit(RLIMIT_AS, &as));
    for (int i = 1; ; i++) {
        void *p = malloc(32u << 20);
        if (!p) {
            printf("malloc failed at block %d: %s\n", i, strerror(errno));
            break;
        }
    }
    /* [/as] */

    /* [nofile] */
    struct rlimit nf;
    CHECK(getrlimit(RLIMIT_NOFILE, &nf));
    nf.rlim_cur = 16;
    CHECK(setrlimit(RLIMIT_NOFILE, &nf));
    int n = 0;
    while (open("/dev/null", O_RDONLY) != -1)
        n++;
    printf("opened %d more descriptors, then: %s\n", n, strerror(errno));
    /* [/nofile] */
    return 0;
}
