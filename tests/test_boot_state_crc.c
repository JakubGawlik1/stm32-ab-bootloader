#include "bootloader.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

int main(void)
{
    /* Expected values from zlib.crc32(struct.pack("<II", state, sequence)). */
    const struct {
        uint32_t state;
        uint32_t sequence;
        uint32_t expected_crc;
    } cases[] = {
        {0u, 0u,          0x6522DF69u},
        {1u, 0x12345678u, 0x27A18739u},
        {2u, 0x12345678u, 0xA92E80DAu},
        {2u, 0x12345679u, 0x1192E7BFu},
        {6u, UINT32_MAX,  0x7DF6F60Du},
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint32_t actual_crc = boot_state_record_crc(cases[i].state, cases[i].sequence);
        if (actual_crc != cases[i].expected_crc) {
            fprintf(stderr, "state=%" PRIu32 ", sequence=0x%08" PRIx32
                    ": expected CRC 0x%08" PRIx32 ", got 0x%08" PRIx32 "\n",
                    cases[i].state, cases[i].sequence, cases[i].expected_crc, actual_crc);
            return 1;
        }
    }

    puts("CRC-32: all test vectors passed");
    return 0;
}
