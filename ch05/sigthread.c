/* One thread receives the signals; every other thread has them blocked. */
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include "../common/check.h"

static atomic_bool stop;

/* [worker] */
static void *worker(void *arg)
{
    int id = *(int *)arg;
    struct timespec period = { .tv_nsec = 50 * 1000 * 1000 };
    while (!atomic_load(&stop))
        nanosleep(&period, NULL);
    printf("worker %d finished\n", id);
    return NULL;
}
/* [/worker] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* [mask] */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    CHECK_PT(pthread_sigmask(SIG_BLOCK, &set, NULL));

    pthread_t t[2];                     /* new threads inherit the mask */
    int id[2] = { 1, 2 };
    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_create(&t[i], NULL, worker, &id[i]));

    int sig;
    CHECK_PT(sigwait(&set, &sig));      /* main waits for the signal */
    printf("main received %s\n", strsignal(sig));
    atomic_store(&stop, true);

    for (int i = 0; i < 2; i++)
        CHECK_PT(pthread_join(t[i], NULL));
    /* [/mask] */
    return 0;
}
