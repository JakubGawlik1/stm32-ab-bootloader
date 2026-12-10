#include "bootloader.h"

#include <stddef.h>

uint32_t boot_state_record_crc(uint32_t state, uint32_t sequence)
{
    const uint32_t polynomial = 0xEDB88320u;
    const uint32_t words[] = {state, sequence};
    uint32_t crc = UINT32_MAX;

    for (size_t word = 0; word < sizeof(words) / sizeof(words[0]); ++word) {
        /* Process the least significant bits of each word first. */
        crc ^= words[word];
        for (unsigned bit = 0; bit < 32u; ++bit) {
            const uint32_t low_bit = crc & 1u;
            crc >>= 1;
            if (low_bit != 0u) {
                crc ^= polynomial;
            }
        }
    }

    return crc ^ UINT32_MAX;
}

struct BootStateRecord build_boot_state_record(enum BootState state, uint32_t sequence)
{
    return (struct BootStateRecord){
        .state = state,
        .sequence = sequence,
        .crc = boot_state_record_crc(state, sequence),
        .commit = VALID_COMMIT,
    };
}
