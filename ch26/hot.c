/* A program with one slow function, for the profiler to find. */
#include <stdint.h>
#include "../common/check.h"

/* [work] */
__attribute__((noinline))
static uint32_t crc_slow(const uint8_t *p, size_t len)
{
    uint32_t crc = 0xffffffffu;
    while (len--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xedb88320u & -(crc & 1u));
    }
    return ~crc;
}

__attribute__((noinline))
static void fill(uint8_t *p, size_t len, unsigned seed)
{
    for (size_t i = 0; i < len; i++)
        p[i] = (uint8_t)(seed + i * 7);
}
/* [/work] */

int main(void)
{
    static uint8_t block[64 * 1024];
    uint32_t sum = 0;
    for (unsigned i = 0; i < 1500; i++) {
        fill(block, sizeof block, i);
        sum ^= crc_slow(block, sizeof block);
    }
    printf("checksum %08x\n", sum);
    return 0;
}
