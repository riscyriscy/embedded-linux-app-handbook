/* Sends and receives multicast datagrams on the loopback interface. */
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "../common/check.h"

#define GROUP "239.255.10.1"
#define PORT  5511

int main(void)
{
    /* [join] */
    int rx = CHECK(socket(AF_INET, SOCK_DGRAM, 0));
    int on = 1;
    CHECK(setsockopt(rx, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on));
    struct sockaddr_in any = { .sin_family = AF_INET, .sin_port = htons(PORT),
                               .sin_addr.s_addr = htonl(INADDR_ANY) };
    CHECK(bind(rx, (struct sockaddr *)&any, sizeof any));
    struct ip_mreq m;
    CHECK(inet_pton(AF_INET, GROUP, &m.imr_multiaddr));
    m.imr_interface.s_addr = htonl(INADDR_LOOPBACK);
    CHECK(setsockopt(rx, IPPROTO_IP, IP_ADD_MEMBERSHIP, &m, sizeof m));
    /* [/join] */
    struct timeval limit = { .tv_sec = 1 };
    CHECK(setsockopt(rx, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit));

    /* [send] */
    int tx = CHECK(socket(AF_INET, SOCK_DGRAM, 0));
    struct in_addr lo = { htonl(INADDR_LOOPBACK) };
    CHECK(setsockopt(tx, IPPROTO_IP, IP_MULTICAST_IF, &lo, sizeof lo));
    struct sockaddr_in to = { .sin_family = AF_INET, .sin_port = htons(PORT) };
    CHECK(inet_pton(AF_INET, GROUP, &to.sin_addr));
    const char *msg = "gateway 10.0.0.12 alive";
    CHECK(sendto(tx, msg, strlen(msg), 0, (struct sockaddr *)&to, sizeof to));
    /* [/send] */

    char buf[1500];
    struct sockaddr_in from;
    socklen_t len = sizeof from;
    ssize_t n = CHECK(recvfrom(rx, buf, sizeof buf, 0,
                               (struct sockaddr *)&from, &len));
    char who[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &from.sin_addr, who, sizeof who);
    printf("from %s: %.*s\n", who, (int)n, buf);
    return 0;
}
