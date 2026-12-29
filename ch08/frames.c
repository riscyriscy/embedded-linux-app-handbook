/* Sends framed messages through a pipe that delivers them in small pieces. */
#include <sys/wait.h>
#include <unistd.h>
#include "../common/check.h"
#include "../common/frame.h"

/* [dribble] */
/* A peer that writes one frame three bytes at a time, then dies early. */
static void sender(int fd)
{
    CHECK(frame_send(fd, 1, "temperature=21.5", 16));

    struct frame_hdr h = { FRAME_MAGIC, 1, htons(2), htonl(9) };
    const char *bytes = (const char *)&h;
    for (size_t i = 0; i < sizeof h; i += 3) {
        CHECK(write(fd, bytes + i, i + 3 <= sizeof h ? 3 : sizeof h - i));
        usleep(10000);
    }
    CHECK(write(fd, "humidity", 4));     /* 4 of the 9 bytes, then exit */
    _exit(0);
}
/* [/dribble] */

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    int p[2];
    CHECK(pipe(p));
    if (CHECK(fork()) == 0) {
        close(p[0]);
        sender(p[1]);
    }
    close(p[1]);

    char buf[FRAME_MAX];
    struct frame_hdr h;
    int r;
    while ((r = frame_recv(p[0], &h, buf, sizeof buf)) == 1)
        printf("type %u, %u bytes: %.*s\n", h.type, h.length,
               (int)h.length, buf);
    printf("receive ended: %s\n", r == 0 ? "clean" : strerror(errno));
    wait(NULL);
    return 0;
}
