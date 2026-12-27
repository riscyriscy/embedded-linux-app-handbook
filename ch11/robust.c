/* A robust mutex tells the next owner that the last one died holding it. */
#include <pthread.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"

struct shared {
    pthread_mutex_t lock;
    int a, b;                   /* invariant: a == b */
};

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (s == MAP_FAILED)
        die("mmap");

    /* [init] */
    pthread_mutexattr_t at;
    CHECK_PT(pthread_mutexattr_init(&at));
    CHECK_PT(pthread_mutexattr_setpshared(&at, PTHREAD_PROCESS_SHARED));
    CHECK_PT(pthread_mutexattr_setrobust(&at, PTHREAD_MUTEX_ROBUST));
    CHECK_PT(pthread_mutex_init(&s->lock, &at));
    /* [/init] */

    if (CHECK(fork()) == 0) {
        pthread_mutex_lock(&s->lock);
        s->a = 7;               /* dies between the two updates */
        _exit(1);
    }
    wait(NULL);

    /* [recover] */
    int e = pthread_mutex_lock(&s->lock);
    if (e == EOWNERDEAD) {
        printf("owner died, a=%d b=%d\n", s->a, s->b);
        s->b = s->a;            /* repair the data */
        CHECK_PT(pthread_mutex_consistent(&s->lock));
    } else if (e != 0) {
        errno = e;
        die("lock");
    }
    printf("repaired, a=%d b=%d\n", s->a, s->b);
    pthread_mutex_unlock(&s->lock);
    /* [/recover] */
    return 0;
}
