/* The same work with a table driven CRC. */
#include <stdint.h>
#include "../common/check.h"

/* [table] */
static uint32_t table[256];

static void init_table(void)
{
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++)
            c = (c >> 1) ^ (0xedb88320u & -(c & 1u));
        table[i] = c;
    }
}

static uint32_t crc_fast(const uint8_t *p, size_t len)
{
    uint32_t crc = 0xffffffffu;
    while (len--)
        crc = (crc >> 8) ^ table[(crc ^ *p++) & 0xff];
    return ~crc;
}
/* [/table] */

int main(void)
{
    static uint8_t block[64 * 1024];
    uint32_t sum = 0;
    init_table();
    for (unsigned i = 0; i < 1500; i++) {
        for (size_t j = 0; j < sizeof block; j++)
            block[j] = (uint8_t)(i + j * 7);
        sum ^= crc_fast(block, sizeof block);
    }
    printf("checksum %08x\n", sum);
    return 0;
}
