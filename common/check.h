/* Error handling used by the examples: print what failed and why, then exit. */
#ifndef CHECK_H
#define CHECK_H
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* [check] */
static inline void die(const char *what)
{
    fprintf(stderr, "%s: %s\n", what, strerror(errno));
    exit(EXIT_FAILURE);
}

/* For calls that return -1 and set errno. */
#define CHECK(call)                      \
    ({                                   \
        __typeof__(call) r_ = (call);    \
        if (r_ == -1)                    \
            die(#call);                  \
        r_;                              \
    })

/* For pthread calls, which return the error number instead. */
#define CHECK_PT(call)                   \
    do {                                 \
        int e_ = (call);                 \
        if (e_ != 0) {                   \
            errno = e_;                  \
            die(#call);                  \
        }                                \
    } while (0)
/* [/check] */
#endif
