/* Carries its own version, so that a binary on a device can be identified. */
#include <stdio.h>
#include <string.h>

/* [version] */
#ifndef APP_VERSION
#define APP_VERSION "unknown"
#endif

static const char version_line[] = "gateway " APP_VERSION;

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--version") == 0) {
        puts(version_line);
        return 0;
    }
    puts("run with --version");
    return 0;
}
/* [/version] */
