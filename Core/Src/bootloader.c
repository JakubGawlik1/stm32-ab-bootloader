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

const struct BootStateRecord *find_latest_boot_state_record(void)
{
    _Static_assert(STATE_SECTOR1_SIZE % sizeof(struct BootStateRecord) == 0,
                   "Records must not cross the state sector boundary");

    const struct BootStateRecord *latest = NULL;
    for (uintptr_t address = STATE_SECTOR1_BASE;
         address <= STATE_END - sizeof(struct BootStateRecord);
         address += sizeof(struct BootStateRecord)) {
        const struct BootStateRecord *record = (const struct BootStateRecord *)address;

        if (record->commit != VALID_COMMIT ||
            record->state < A_CONFIRMED || record->state > B_CONFIRMED_A_TRIAL) {
            continue;
        }

        if (record->crc != boot_state_record_crc(record->state, record->sequence)) {
            continue;
        }

        if (latest == NULL || record->sequence > latest->sequence) {
            latest = record;
        }
    }

    return latest;
}

bool boot_image_vectors_valid(uintptr_t vector_base)
{
    if (vector_base != SLOT_A_BASE && vector_base != SLOT_B_BASE) {
        return false;
    }

    const volatile uint32_t *const vectors = (const volatile uint32_t *)vector_base;
    const uint32_t app_ram_start = BOOT_INFO_ADDRESS + 8u;
    const uint32_t initial_msp = vectors[0];
    if (initial_msp <= app_ram_start || initial_msp > SRAM_END || (initial_msp & 7u) != 0u) {
        return false;
    }

    const uint32_t reset_vector = vectors[1];
    const uintptr_t reset_address = reset_vector & ~1u;
    return (reset_vector & 1u) != 0u &&
           reset_address >= vector_base + 2u * sizeof(vectors[0]) &&
           reset_address < vector_base + SLOT_SIZE;
}
