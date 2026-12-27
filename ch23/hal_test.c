/* Tests the acquisition logic on the host with a fake sensor. */
#include <assert.h>
#include <stdio.h>
#include "../gateway/hal.h"

/* [alarm] */
struct alarm {
    int32_t limit;
    int count, needed;              /* readings in a row above the limit */
};

/* Returns 1 once, when the alarm starts; -1 if the sensor failed. */
static int check_alarm(struct alarm *a, const struct sensor *s)
{
    int32_t v;
    if (s->read_milli_c(s->ctx, &v) == -1)
        return -1;
    if (v <= a->limit) {
        a->count = 0;
        return 0;
    }
    return ++a->count == a->needed;
}
/* [/alarm] */

/* [fake] */
struct fake { const int32_t *values; int n, i; };

static int fake_read(void *ctx, int32_t *out)
{
    struct fake *f = ctx;
    if (f->i >= f->n)
        return -1;                  /* out of script: a failed sensor */
    *out = f->values[f->i++];
    return 0;
}

int main(void)
{
    static const int32_t v[] = { 80000, 91000, 89000, 91000, 92000, 93000 };
    struct fake f = { v, 6, 0 };
    struct sensor s = { &f, fake_read };
    struct alarm a = { .limit = 90000, .needed = 2 };

    assert(check_alarm(&a, &s) == 0);       /* below */
    assert(check_alarm(&a, &s) == 0);       /* one above */
    assert(check_alarm(&a, &s) == 0);       /* below again, count resets */
    assert(check_alarm(&a, &s) == 0);
    assert(check_alarm(&a, &s) == 1);       /* second in a row */
    assert(check_alarm(&a, &s) == 0);       /* already reported */
    assert(check_alarm(&a, &s) == -1);      /* sensor failed */
    puts("all alarm tests passed");
    return 0;
}
/* [/fake] */
