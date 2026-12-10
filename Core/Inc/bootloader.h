#ifndef BOOTLOADER_H
#define BOOTLOADER_H

#include <stdbool.h>
#include <stdint.h>

#define SLOT_A_BASE 0x08020000u
#define SLOT_B_BASE 0x08040000u
#define SLOT_SIZE (128u * 1024u)

#define STATE_SECTOR1_BASE 0x08004000u
#define STATE_SECTOR2_BASE 0x08008000u
#define STATE_END 0x0800C000u /* First address after sector 2. */
#define STATE_SECTOR1_SIZE (STATE_SECTOR2_BASE - STATE_SECTOR1_BASE)
#define STATE_SECTOR2_SIZE (STATE_END - STATE_SECTOR2_BASE)
#define VALID_COMMIT 0u

/* First word holds the latest state record address, or zero. */
#define BOOT_INFO_ADDRESS 0x20000000u
#define SRAM_END 0x20020000u

/* The updater records READY once the image is written to flash. The image
 * still needs to be validated before it can boot.
 */
enum BootState {
    NO_VALID_STATE = 0,
    A_CONFIRMED = 1,
    A_CONFIRMED_B_READY = 2,
    A_CONFIRMED_B_TRIAL = 3,
    B_CONFIRMED = 4,
    B_CONFIRMED_A_READY = 5,
    B_CONFIRMED_A_TRIAL = 6,
};

struct BootStateRecord {
    uint32_t state;
    uint32_t sequence; /* Record number shared across both sectors. */
    uint32_t crc;      /* Covers state and sequence. */
    uint32_t commit;
};

/* CRC-32 of state and sequence, encoded as two little-endian words. */
uint32_t boot_state_record_crc(uint32_t state, uint32_t sequence);

/* The flash writer must program the commit word last. */
struct BootStateRecord build_boot_state_record(enum BootState state, uint32_t sequence);

/* Returns the valid record with the highest sequence, or NULL. */
__attribute__((warn_unused_result))
const struct BootStateRecord *find_latest_boot_state_record(void);

/* Checks the initial stack pointer and reset vector of slot A or B. */
bool boot_image_vectors_valid(uintptr_t vector_base);

#endif
