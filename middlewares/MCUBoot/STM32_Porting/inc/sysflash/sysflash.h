/**
 * @file sysflash.h
 * @brief Flash area ID mapping required by MCUBoot's swap engine.
 *
 * MCUBoot's swap code (loader.c, swap_misc.c, swap_scratch.c) calls these
 * macros directly to translate an (image_index, slot) pair into a flash area
 * ID that can be passed to flash_area_open().
 *
 * This file is MANDATORY for all swap strategies (SWAP_USING_SCRATCH,
 * SWAP_USING_MOVE).  It is NOT required for OVERWRITE_ONLY.
 *
 * MCUBoot expects this header to be reachable as:
 *   #include "sysflash/sysflash.h"
 * so the directory containing the "sysflash/" folder must be on the include
 * path (i.e. this file lives at   include/sysflash/sysflash.h   and you
 * pass   -Iinclude   to the compiler).
 *
 * Slot indices:
 *   0 = primary   (the slot the CPU executes from)
 *   1 = secondary (the OTA staging slot)
 *
 * For MCUBOOT_IMAGE_NUMBER == 1 (single updatable image), image_index is
 * always 0.  For MCUBOOT_IMAGE_NUMBER == 2 (dual-core / dual-image), extend
 * the macros below to handle image_index == 1 → a second pair of slots.
 */
#pragma once

#include "flash_layout.h"   /* FLASH_AREA_ID_* constants */

/* ── Single-image mapping (MCUBOOT_IMAGE_NUMBER == 1) ───────────────────── */

/**
 * @brief Resolve (image_index=0, slot=0) → primary flash area ID.
 *        Resolves (image_index=0, slot=1) → secondary flash area ID.
 *
 * Any other image_index returns FLASH_INVALID_AREA, which MCUBoot treats as
 * "area does not exist".  flash_area_open() will then return -ENOENT.
 */
#define FLASH_INVALID_AREA   255U

#define FLASH_AREA_IMAGE_PRIMARY(img_index) \
    (((img_index) == 0) ? FLASH_AREA_ID_IMAGE_0 : FLASH_INVALID_AREA)

#define FLASH_AREA_IMAGE_SECONDARY(img_index) \
    (((img_index) == 0) ? FLASH_AREA_ID_IMAGE_1 : FLASH_INVALID_AREA)

/**
 * @brief Scratch area ID – shared across all images (only one scratch needed).
 *
 * The scratch area must be at least as large as the largest physical sector
 * in any image slot (see flash_layout.h for the derivation).
 */
#define FLASH_AREA_IMAGE_SCRATCH   FLASH_AREA_ID_IMAGE_SCRATCH

/* ── Dual-image extension example (MCUBOOT_IMAGE_NUMBER == 2) ───────────── */
/*                                                                             */
/* If you have a second independently-updatable image (e.g. a network-core    */
/* firmware on an nRF5340 / STM32WB55), extend the macros like this:          */
/*                                                                             */
/*   #define FLASH_AREA_IMAGE_PRIMARY(img_index) \                             */
/*       ((img_index) == 0 ? FLASH_AREA_ID_IMAGE_0   :                        */
/*        (img_index) == 1 ? FLASH_AREA_ID_IMAGE_2   : FLASH_INVALID_AREA)    */
/*                                                                             */
/*   #define FLASH_AREA_IMAGE_SECONDARY(img_index) \                           */
/*       ((img_index) == 0 ? FLASH_AREA_ID_IMAGE_1   :                        */
/*        (img_index) == 1 ? FLASH_AREA_ID_IMAGE_3   : FLASH_INVALID_AREA)    */
/*                                                                             */
/* Add the corresponding fa_id, offset, and size constants to flash_layout.h  */
/* and the extra entries to the s_flash_areas[] table in flash_map_backend.c. */
