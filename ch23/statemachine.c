/* A connection state machine written as a table. */
#include "../common/check.h"

/* [types] */
enum state { DOWN, CONNECTING, ONLINE, BACKOFF, NSTATES };
enum event { LINK_UP, CONNECTED, FAILED, TIMER, LINK_DOWN, NEVENTS };

struct link {
    enum state state;
    int delay_ms;
};

typedef enum state (*action)(struct link *l);
/* [/types] */

static enum state dial(struct link *l)    { (void)l; return CONNECTING; }
static enum state online(struct link *l)  { l->delay_ms = 0; return ONLINE; }
static enum state drop(struct link *l)    { l->delay_ms = 0; return DOWN; }

/* [retry] */
static enum state retry_later(struct link *l)
{
    l->delay_ms = l->delay_ms ? l->delay_ms * 2 : 500;
    if (l->delay_ms > 30000)
        l->delay_ms = 30000;
    printf("    start a timer for %d ms\n", l->delay_ms);
    return BACKOFF;
}
/* [/retry] */

/* [table] */
static const action table[NSTATES][NEVENTS] = {
    [DOWN]       = { [LINK_UP] = dial },
    [CONNECTING] = { [CONNECTED] = online, [FAILED] = retry_later,
                     [LINK_DOWN] = drop },
    [ONLINE]     = { [FAILED] = retry_later, [LINK_DOWN] = drop },
    [BACKOFF]    = { [TIMER] = dial, [LINK_DOWN] = drop },
};

static const char *const sname[] = { "down", "connecting", "online", "backoff" };
static const char *const ename[] = { "link up", "connected", "failed",
                                     "timer", "link down" };

static void handle(struct link *l, enum event e)
{
    action a = table[l->state][e];
    if (!a) {
        printf("%-10s ignores %s\n", sname[l->state], ename[e]);
        return;
    }
    enum state from = l->state;
    l->state = a(l);
    printf("%-10s + %-9s -> %s\n", sname[from], ename[e], sname[l->state]);
}
/* [/table] */

int main(void)
{
    struct link l = { DOWN, 0 };
    static const enum event script[] = {
        LINK_UP, FAILED, TIMER, FAILED, TIMER, CONNECTED,
        TIMER, FAILED, LINK_DOWN,
    };
    for (size_t i = 0; i < sizeof script / sizeof script[0]; i++)
        handle(&l, script[i]);
    return 0;
}
