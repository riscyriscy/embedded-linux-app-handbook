/* A first program, used to follow the build, deploy and debug path. */
#include <sys/utsname.h>
#include "../common/check.h"

static int parse_rate(const char *s)
{
    char *end;
    long v = strtol(s, &end, 10);
    return (*end == '\0' && v > 0 && v <= 10000) ? (int)v : -1;
}

int main(int argc, char **argv)
{
    struct utsname u;
    CHECK(uname(&u));
    int rate = argc > 1 ? parse_rate(argv[1]) : 100;
    if (rate < 0) {
        fprintf(stderr, "usage: hello [rate 1..10000]\n");
        return 2;
    }
    printf("hello from %s, rate %d Hz\n", u.machine, rate);
    return 0;
}
