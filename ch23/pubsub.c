/* Publish and subscribe inside one program. */
#include <stdio.h>

/* [bus] */
enum topic { TOPIC_TEMPERATURE, TOPIC_LINK, TOPIC_COUNT };
#define MAX_SUBSCRIBERS 4

typedef void (*handler_fn)(void *ctx, int value);

struct bus {
    struct { handler_fn fn; void *ctx; } sub[TOPIC_COUNT][MAX_SUBSCRIBERS];
    int used[TOPIC_COUNT];
};

static int subscribe(struct bus *b, enum topic t, handler_fn fn, void *ctx)
{
    if (b->used[t] == MAX_SUBSCRIBERS)
        return -1;
    b->sub[t][b->used[t]].fn = fn;
    b->sub[t][b->used[t]].ctx = ctx;
    b->used[t]++;
    return 0;
}

static void publish(const struct bus *b, enum topic t, int value)
{
    for (int i = 0; i < b->used[t]; i++)
        b->sub[t][i].fn(b->sub[t][i].ctx, value);
}
/* [/bus] */

/* [use] */
static void log_temperature(void *ctx, int mc)
{
    (void)ctx;
    printf("log: temperature %d\n", mc);
}

static void check_alarm(void *ctx, int mc)
{
    int limit = *(int *)ctx;

    if (mc > limit)
        printf("alarm: %d is above %d\n", mc, limit);
}

static void show_link(void *ctx, int up)
{
    (void)ctx;
    printf("led: link %s\n", up ? "up" : "down");
}

int main(void)
{
    static struct bus bus;
    static int limit = 80000;

    subscribe(&bus, TOPIC_TEMPERATURE, log_temperature, NULL);
    subscribe(&bus, TOPIC_TEMPERATURE, check_alarm, &limit);
    subscribe(&bus, TOPIC_LINK, show_link, NULL);

    publish(&bus, TOPIC_TEMPERATURE, 21000);
    publish(&bus, TOPIC_TEMPERATURE, 86000);
    publish(&bus, TOPIC_LINK, 0);
    return 0;
}
/* [/use] */
