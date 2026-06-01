/**
 * @file flash_layout.h
 * @brief Physical flash layout for MCUBoot SWAP_USING_SCRATCH on STM32F446.
 *
 * ── Hard constraints introduced by SWAP_USING_SCRATCH ────────────────────
 *
 *  1. SCRATCH SIZE ≥ LARGEST SECTOR IN ANY SLOT
 *     MCUBoot swaps one physical sector at a time.  During each step it copies
 *     an entire sector from primary → scratch, then secondary → primary, then
 *     scratch → secondary.  The scratch area must therefore be able to hold at
 *     least one full sector.  On STM32F446 slots use 128 KB sectors, so scratch
 *     must be ≥ 128 KB.  Using exactly one sector is the tightest valid choice.
 *
 *  2. BOTH SLOTS MUST BE THE SAME SIZE
 *     MCUBoot's swap engine mirrors primary[n] ↔ secondary[n].  Asymmetric
 *     slots produce undefined behaviour.
 *
 *  3. SLOT SIZE MUST BE A WHOLE MULTIPLE OF THE LARGEST SECTOR
 *     Each slot must be composed entirely of physical sectors; partial sectors
 *     are not addressable by flash_area_get_sectors().
 *
 *  4. TRAILER OVERHEAD INSIDE EACH SLOT
 *     MCUBoot places a swap trailer at the very end of each slot.  The image
 *     binary must not overwrite it.  The imgtool --pad flag handles this by
 *     pre-initialising the trailer when producing the signed binary.
 *
 *     Trailer size formula (bootutil_priv.h):
 *       trailer_sz  = boot_trailer_sz(MCUBOOT_BOOT_MAX_ALIGN)
 *                   = magic(16)
 *                     + image_ok  (BOOT_MAX_ALIGN)   = 4
 *                     + copy_done (BOOT_MAX_ALIGN)   = 4
 *                     + swap_info (BOOT_MAX_ALIGN)   = 4
 *                     + swap_size (BOOT_MAX_ALIGN)   = 4
 *                     + status_sz
 *       status_sz   = CEIL(num_sectors_in_slot × 3 / BOOT_MAX_ALIGN)
 *                     × BOOT_MAX_ALIGN
 *                   = CEIL(2 × 3 / 4) × 4  = 8 bytes
 *       trailer_sz  = 16 + 4 + 4 + 4 + 4 + 8 = 40 bytes
 *
 *     The trailer is tiny relative to 128 KB sectors.  imgtool --pad pads
 *     the binary to exactly slot_size, placing a zero-initialised trailer
 *     at [slot_end - trailer_sz .. slot_end).
 *
 *     Maximum usable image size = slot_size - trailer_sz
 *                               = 262144 - 40 = 262104 bytes ≈ 255.96 KB
 *
 * ── STM32F446 flash map ───────────────────────────────────────────────────
 *
 *   0x08000000  Sector 0   16 KB  ┐
 *   0x08004000  Sector 1   16 KB  │
 *   0x08008000  Sector 2   16 KB  │ Bootloader (128 KB)
 *   0x0800C000  Sector 3   16 KB  │
 *   0x08010000  Sector 4   64 KB  ┘
 *   0x08020000  Sector 5  128 KB  — Primary slot   (128 KB)
 *   0x08040000  Sector 6  128 KB  — Secondary slot (128 KB)
 *   0x08060000  Sector 7  128 KB  — Scratch area   (128 KB)
 */
#pragma once

/* Platform BSP – the only dependency for flash operations and geometry */
#include "weact_stm32446.h"
#include <stdint.h>

/* ── Device-level constants ──────────────────────────────────────────────── */
#define MCUBOOT_FLASH_DEVICE_BASE           FLASH_BANK1_SECTOR_0_BASE
#define MCUBOOT_FLASH_DEVICE_SIZE           FLASH_DEVICE_BANK1_SIZE

/* ── Bootloader (sectors 0-4, 4×16 KB + 1×64 KB = 128 KB) ──────────────── */
#define MCUBOOT_FLASH_AREA_BOOTLOADER_OFFSET      (0x00000000UL) /* Offset always 0 from base */
#define MCUBOOT_FLASH_AREA_BOOTLOADER_SIZE        (FLASH_BANK1_SECTOR_5_BASE - FLASH_BANK1_SECTOR_0_BASE) /* 128 KB */

/* ── Primary slot (sector 5, 1 × 128 KB) ─────────────────────────────── */
#define MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_OFFSET   (FLASH_BANK1_SECTOR_5_BASE - MCUBOOT_FLASH_DEVICE_BASE)
#define MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE     (FLASH_SECTOR_128KB_SIZE) /* 128 KB */

/* ── Secondary slot (sector 6, 1 × 128 KB) ───────────────────────────── */
#define MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_OFFSET (FLASH_BANK1_SECTOR_6_BASE - MCUBOOT_FLASH_DEVICE_BASE)
#define MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_SIZE   (FLASH_SECTOR_128KB_SIZE) /* 128 KB */

/* ── Scratch area (sector 7, 1 × 128 KB) ────────────────────────────────── */
/* Must be ≥ largest physical sector in either slot (128 KB). Exactly 1 sector
 * is the minimum.  Using more wastes flash without benefit.                  */
#define MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_OFFSET   (FLASH_BANK1_SECTOR_7_BASE - MCUBOOT_FLASH_DEVICE_BASE)
#define MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_SIZE     (FLASH_SECTOR_128KB_SIZE) /* 128 KB */

/* ── Consistency assertions ──────────────────────────────────────────────── */
/* Evaluated at compile time; a violation causes a division-by-zero error.    */
#define FLASH_ASSERT(cond) \
    typedef char flash_assert_##__LINE__[(cond) ? 1 : -1]

/* Both slots must be equal size */
FLASH_ASSERT(MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE == MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_SIZE);

/* Scratch must be ≥ one 128 KB sector */
FLASH_ASSERT(MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_SIZE >= (128U * 1024U));

/* ── Flash area IDs ──────────────────────────────────────────────────────── */
#define FLASH_AREA_ID_BOOTLOADER        0
#define FLASH_AREA_ID_IMAGE_0           1   /* primary   */
#define FLASH_AREA_ID_IMAGE_1           2   /* secondary */
#define FLASH_AREA_ID_IMAGE_SCRATCH     3   /* scratch   */

/* ── Flash hardware properties ──────────────────────────────────────────── */
#define FLASH_ERASED_VAL                0xFF
#define FLASH_WRITE_ALIGN               4U   /* PSIZE_WORD: 32-bit writes */

/* ── Trailer size reference (informational, not used in C directly) ─────── */
/*   num_sectors_per_slot = 2                                                  */
/*   status_sz  = CEIL(2 * 3 / 4) * 4 = 8 bytes                              */
/*   trailer_sz = 16 + 4 + 4 + 4 + 4 + 8 = 40 bytes                          */
/*   max_image_sz = 256*1024 - 40 = 262104 bytes                              */
#define FLASH_TRAILER_SIZE_BYTES        40U
#define FLASH_MAX_IMAGE_SIZE \
    (MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE - FLASH_TRAILER_SIZE_BYTES)
