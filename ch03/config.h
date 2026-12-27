/* A small settings record with a length and a CRC, loaded with a fallback. */
#ifndef CONFIG_H
#define CONFIG_H
#include <stdint.h>

/* [format] */
struct settings {
    uint32_t magic;         /* identifies the file type */
    uint16_t version;       /* layout version of the fields below */
    uint16_t length;        /* size of the whole record */
    uint32_t sample_hz;
    uint32_t report_s;
    char     device_name[32];
    uint32_t crc;           /* CRC-32 of every byte before this field */
};
/* [/format] */
#define SETTINGS_MAGIC 0x31474643u      /* "CFG1" */
#endif
