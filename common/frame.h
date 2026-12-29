/* A message on a byte stream: a fixed header, then the payload. */
#ifndef FRAME_H
#define FRAME_H
#include <arpa/inet.h>
#include <string.h>
#include "io.h"

/* [header] */
struct frame_hdr {
    uint8_t  magic;          /* FRAME_MAGIC */
    uint8_t  version;        /* protocol version */
    uint16_t type;           /* payload kind, big endian on the wire */
    uint32_t length;         /* payload bytes, big endian on the wire */
};
#define FRAME_MAGIC 0xA5
#define FRAME_MAX   4096u
/* [/header] */

/* [send] */
static inline int frame_send(int fd, uint16_t type, const void *p,
                             uint32_t len)
{
    struct frame_hdr h = { FRAME_MAGIC, 1, htons(type), htonl(len) };
    if (len > FRAME_MAX) {
        errno = EMSGSIZE;
        return -1;
    }
    if (write_full(fd, &h, sizeof h) == -1)
        return -1;
    return write_full(fd, p, len);
}
/* [/send] */

/* [recv] */
/* Returns 1 for a frame, 0 at a clean end, -1 on error or bad data. */
static inline int frame_recv(int fd, struct frame_hdr *h, void *buf,
                             size_t cap)
{
    int r = read_full(fd, h, sizeof *h);
    if (r != 1)
        return r;
    h->type = ntohs(h->type);       /* back to the host's order */
    h->length = ntohl(h->length);
    if (h->magic != FRAME_MAGIC || h->version != 1 || h->length > cap) {
        errno = EBADMSG;        /* the stream cannot be trusted now */
        return -1;
    }
    r = read_full(fd, buf, h->length);
    if (r == 0) {
        errno = EPIPE;          /* ended inside a frame */
        return -1;
    }
    return r;
}
/* [/recv] */
#endif
