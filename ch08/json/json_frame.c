/* JSON commands that arrive in frames, checked and answered with cJSON. */
#include <cjson/cJSON.h>
#include <ctype.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../../common/check.h"
#include "../../common/frame.h"

#define PERIOD_MIN_MS 10
#define PERIOD_MAX_MS 10000
#define MSG_COMMAND   1

/* Counts what the library takes from the heap. */
static unsigned allocations;
static size_t allocated;

static void *counting_malloc(size_t size)
{
    allocations++;
    allocated += size;
    return malloc(size);
}

/* [parse] */
/* text holds len bytes and need not end with a zero. */
static const char *apply_command(const char *text, size_t len, int *period_ms)
{
    const char *end = NULL;
    cJSON *root = cJSON_ParseWithLengthOpts(text, len, &end, 0);
    if (root == NULL)
        return "not a complete JSON text";
    /* The parser stops after the first value: look at what follows it. */
    while (end < text + len && isspace((unsigned char)*end))
        end++;

    const cJSON *cmd = cJSON_GetObjectItemCaseSensitive(root, "cmd");
    const cJSON *period = cJSON_GetObjectItemCaseSensitive(root, "period_ms");
    const char *result = "accepted";

    if (end != text + len)
        result = "text after the JSON value";
    else if (!cJSON_IsString(cmd) || strcmp(cmd->valuestring, "set_period"))
        result = "unknown command";
    else if (!cJSON_IsNumber(period))
        result = "period_ms is not a number";
    else if (!(period->valuedouble >= PERIOD_MIN_MS &&
               period->valuedouble <= PERIOD_MAX_MS) ||
             period->valuedouble != (int)period->valuedouble)
        result = "period_ms is not a whole number from 10 to 10000";
    else
        *period_ms = (int)period->valuedouble;

    cJSON_Delete(root);
    return result;
}
/* [/parse] */

/* [build] */
static bool build_status(char *out, int size, const char *device,
                         int period_ms)
{
    cJSON *root = cJSON_CreateObject();
    bool ok = root != NULL &&
              cJSON_AddStringToObject(root, "device", device) != NULL &&
              cJSON_AddNumberToObject(root, "period_ms", period_ms) != NULL &&
              cJSON_PrintPreallocated(root, out, size, 0);
    cJSON_Delete(root);             /* accepts NULL */
    return ok;
}
/* [/build] */

static void sender(int fd)
{
    static const char *const input[] = {
        "{\"cmd\":\"set_period\",\"period_ms\":250}",
        "{\"cmd\":\"set_period\",\"period_ms\":2",
        "{\"cmd\":\"set_period\",\"period_ms\":\"fast\"}",
        "{\"cmd\":\"set_period\",\"period_ms\":99999999999}",
        "{\"cmd\":\"reboot\"}",
        "{\"cmd\":\"set_period\",\"period_ms\":500}{",
    };
    for (size_t i = 0; i < sizeof input / sizeof input[0]; i++)
        CHECK(frame_send(fd, MSG_COMMAND, input[i], strlen(input[i])));
    _exit(0);
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    cJSON_Hooks hooks = { counting_malloc, free };
    cJSON_InitHooks(&hooks);

    int p[2];
    CHECK(pipe(p));
    if (CHECK(fork()) == 0) {
        close(p[0]);
        sender(p[1]);
    }
    close(p[1]);

    char payload[FRAME_MAX];
    struct frame_hdr h;
    int period_ms = 1000;
    bool first = true;
    int r;
    while ((r = frame_recv(p[0], &h, payload, sizeof payload)) == 1) {
        printf("rx: %.*s\n", (int)h.length, payload);
        allocations = 0;
        allocated = 0;
        printf("  result: %s\n",
               apply_command(payload, h.length, &period_ms));
        if (first)
            printf("  heap: %u allocations, %zu bytes\n",
                   allocations, allocated);
        first = false;
    }
    if (r == -1)
        die("frame_recv");
    wait(NULL);

    char reply[64];
    if (build_status(reply, sizeof reply, "node7", period_ms))
        printf("tx: %s\n", reply);

    char small[24];
    if (!build_status(small, sizeof small, "node7", period_ms))
        printf("24 byte buffer: the reply does not fit\n");

    if (build_status(reply, sizeof reply, "pump \"A\"", period_ms))
        printf("device name with quotes: %s\n", reply);
    return 0;
}
