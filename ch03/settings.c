/* Saves and loads a settings record that survives damage to the file. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <libgen.h>
#include <stddef.h>
#include <unistd.h>
#include "../common/check.h"
#include "config.h"

/* [crc] */
static uint32_t crc32_ieee(const void *data, size_t len)
{
    const uint8_t *p = data;
    uint32_t crc = 0xffffffffu;
    while (len--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xedb88320u & -(crc & 1u));
    }
    return ~crc;
}
/* [/crc] */

static const struct settings defaults = {
    .magic = SETTINGS_MAGIC, .version = 1, .length = sizeof(struct settings),
    .sample_hz = 100, .report_s = 10, .device_name = "gateway",
};

/* [load] */
static int load_one(const char *path, struct settings *s)
{
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd == -1)
        return -1;
    ssize_t n = read(fd, s, sizeof *s);
    close(fd);
    if (n != (ssize_t)sizeof *s)
        return -1;                              /* short or unreadable */
    if (s->magic != SETTINGS_MAGIC || s->length != sizeof *s)
        return -1;                              /* not our file */
    if (s->crc != crc32_ieee(s, offsetof(struct settings, crc)))
        return -1;                              /* damaged */
    return 0;
}

static const char *load(const char *path, const char *backup,
                        struct settings *s)
{
    if (load_one(path, s) == 0)
        return "primary";
    if (load_one(backup, s) == 0)
        return "backup";
    *s = defaults;
    return "built-in defaults";
}
/* [/load] */

/* [save] */
static int save(const char *path, const char *backup, struct settings s)
{
    char tmp[256];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    s.crc = crc32_ieee(&s, offsetof(struct settings, crc));

    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd == -1)
        return -1;
    if (write(fd, &s, sizeof s) != (ssize_t)sizeof s || fsync(fd) == -1) {
        close(fd);
        return -1;
    }
    close(fd);
    /* Keep the current file as the backup only if it passes the checks. */
    struct settings old;
    if (load_one(path, &old) == 0 && rename(path, backup) == -1)
        return -1;
    if (rename(tmp, path) == -1)
        return -1;
    char copy[256];
    snprintf(copy, sizeof copy, "%s", path);
    int dir = open(dirname(copy), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir == -1)
        return -1;
    int rc = fsync(dir);
    close(dir);
    return rc;
}
/* [/save] */

int main(int argc, char **argv)
{
    const char *path = "settings.bin", *backup = "settings.bak";
    struct settings s;

    if (argc == 3 && strcmp(argv[1], "set-rate") == 0) {
        char *end;
        errno = 0;
        long hz = strtol(argv[2], &end, 10);
        if (end == argv[2] || *end != '\0' || errno || hz < 1 || hz > 1000) {
            fprintf(stderr, "usage: settings set-rate 1..1000\n");
            return 2;
        }
        load(path, backup, &s);
        s.sample_hz = (uint32_t)hz;
        CHECK(save(path, backup, s));
        return 0;
    }
    const char *from = load(path, backup, &s);
    printf("loaded from %s: %s, %u Hz, report every %u s\n",
           from, s.device_name, s.sample_hz, s.report_s);
    return 0;
}
