/* Reads a register from an I2C device with one combined transfer. */
#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "../common/check.h"

/* [read_reg] */
static int read_reg(int fd, uint16_t addr, uint8_t reg,
                    uint8_t *out, uint16_t len)
{
    struct i2c_msg msg[2] = {
        { .addr = addr, .flags = 0,        .len = 1,   .buf = &reg },
        { .addr = addr, .flags = I2C_M_RD, .len = len, .buf = out  },
    };
    struct i2c_rdwr_ioctl_data io = { msg, 2 };
    return ioctl(fd, I2C_RDWR, &io) == 2 ? 0 : -1;
}
/* [/read_reg] */

/* [convert] */
/* A sensor such as the TMP102: 12 bits, 0.0625 degrees per step. */
static int32_t milli_c(const uint8_t raw[2])
{
    int16_t v = (int16_t)((raw[0] << 8) | raw[1]);
    return (v >> 4) * 625 / 10;
}
/* [/convert] */

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: i2c /dev/i2c-N ADDRESS\n");
        return 2;
    }
    char *end;
    errno = 0;
    long addr = strtol(argv[2], &end, 0);      /* 72 or 0x48 */
    if (end == argv[2] || *end != '\0' || errno ||
        addr < 0x08 || addr > 0x77) {
        fprintf(stderr, "i2c: the address is 0x08 to 0x77\n");
        return 2;
    }
    int fd = CHECK(open(argv[1], O_RDWR | O_CLOEXEC));
    uint8_t raw[2];
    if (read_reg(fd, (uint16_t)addr, 0x00, raw, 2) == -1)
        die("i2c transfer");
    printf("temperature %d mC\n", milli_c(raw));
    return 0;
}
