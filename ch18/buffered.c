/* What happens to printf output when a service is stopped. */
#include <stdio.h>
#include <unistd.h>

/* [main] */
int main(int argc, char **argv)
{
    (void)argv;
    if (argc > 1)                               /* any argument: the fix */
        setvbuf(stdout, NULL, _IOLBF, 0);
    printf("stdout: configuration loaded\n");
    fprintf(stderr, "stderr: cannot open /dev/i2c-1\n");
    pause();                                    /* until SIGTERM */
    return 0;
}
/* [/main] */
