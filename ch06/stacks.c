/* Prints the stack of the main thread and of a thread with a chosen size. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sys/resource.h>
#include <unistd.h>
#include "../common/check.h"

/* [show] */
static void *show_stack(void *label)
{
    pthread_attr_t a;
    void *addr;
    size_t size, guard;
    CHECK_PT(pthread_getattr_np(pthread_self(), &a));
    CHECK_PT(pthread_attr_getstack(&a, &addr, &size));
    CHECK_PT(pthread_attr_getguardsize(&a, &guard));
    printf("%-14s stack %6zu KiB, guard %zu KiB\n",
           (const char *)label, size >> 10, guard >> 10);
    pthread_attr_destroy(&a);
    return NULL;
}
/* [/show] */

int main(void)
{
    struct rlimit rl;
    CHECK(getrlimit(RLIMIT_STACK, &rl));
    printf("ulimit -s      %lu KiB\n", (unsigned long)(rl.rlim_cur >> 10));
    show_stack("main thread");

    pthread_t t;
    CHECK_PT(pthread_create(&t, NULL, show_stack, "default"));
    CHECK_PT(pthread_join(t, NULL));

    /* [small] */
    pthread_attr_t a;
    CHECK_PT(pthread_attr_init(&a));
    CHECK_PT(pthread_attr_setstacksize(&a, 128 * 1024));
    CHECK_PT(pthread_create(&t, &a, show_stack, "128 KiB asked"));
    CHECK_PT(pthread_join(t, NULL));
    pthread_attr_destroy(&a);
    /* [/small] */
    return 0;
}
