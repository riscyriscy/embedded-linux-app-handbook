/* A small D-Bus service with one method and one signal, using sd-bus. */
#include <systemd/sd-bus.h>
#include "../common/check.h"

#define OK(call)                                                    \
    do {                                                            \
        int r_ = (call);                                            \
        if (r_ < 0) { errno = -r_; die(#call); }                    \
    } while (0)

static int rate = 100;

/* [method] */
static int set_rate(sd_bus_message *m, void *userdata, sd_bus_error *err)
{
    (void)userdata;
    int hz;
    int r = sd_bus_message_read(m, "i", &hz);
    if (r < 0)
        return r;
    if (hz < 1 || hz > 1000)
        return sd_bus_error_set(err, SD_BUS_ERROR_INVALID_ARGS,
                                "rate must be 1 to 1000");
    rate = hz;
    sd_bus_emit_signal(sd_bus_message_get_bus(m), "/org/example/Gateway",
                       "org.example.Gateway", "RateChanged", "i", rate);
    return sd_bus_reply_method_return(m, "i", rate);
}
/* [/method] */

/* [vtable] */
static const sd_bus_vtable vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetRate", "i", "i", set_rate, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_SIGNAL("RateChanged", "i", 0),
    SD_BUS_VTABLE_END
};

int main(void)
{
    sd_bus *bus = NULL;
    OK(sd_bus_open_user(&bus));             /* sd_bus_open_system on target */
    OK(sd_bus_add_object_vtable(bus, NULL, "/org/example/Gateway",
                                "org.example.Gateway", vtable, NULL));
    OK(sd_bus_request_name(bus, "org.example.Gateway", 0));
    for (;;) {
        int r = sd_bus_process(bus, NULL);
        OK(r);
        if (r == 0)
            OK(sd_bus_wait(bus, UINT64_MAX));
    }
}
/* [/vtable] */
