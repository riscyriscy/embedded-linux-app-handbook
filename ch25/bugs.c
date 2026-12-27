/* Three deliberate memory errors, selected by argument. */
#include "../common/check.h"

/* [bugs] */
static void overflow(void)
{
    char *name = malloc(8);
    strcpy(name, "gateway-7");          /* needs 10 bytes */
    printf("%s\n", name);
    free(name);
}

static void use_after_free(void)
{
    int *v = malloc(sizeof *v);
    *v = 42;
    free(v);
    printf("%d\n", *v);
}

static void leak(void)
{
    for (int i = 0; i < 100; i++) {
        char *frame = malloc(128);
        if (frame)
            frame[0] = (char)i;         /* and never freed */
    }
}
/* [/bugs] */

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "overflow"))
        overflow();
    else if (argc == 2 && !strcmp(argv[1], "uaf"))
        use_after_free();
    else if (argc == 2 && !strcmp(argv[1], "leak"))
        leak();
    else {
        fprintf(stderr, "usage: bugs overflow|uaf|leak\n");
        return 2;
    }
    return 0;
}
