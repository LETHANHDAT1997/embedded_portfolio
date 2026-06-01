/**
 * @file flash_map_backend.c
 * @brief MCUBoot flash map backend for STM32 – SWAP_USING_SCRATCH edition.
 *
 * This implementation delegates ALL low-level flash operations (erase, program)
 * and ALL flash geometry queries to the platform BSP layer:
 *
 *   - weact_stm32446.h     → BSP_Flash_* API declarations & type definitions
 *   - weact_stm32f446_Flash.c → BSP_Flash_EraseSectors(), BSP_Flash_ProgramBuffer(),
 *                               BSP_Flash_GetDeviceInfo(), sector descriptor tables
 *
 * NO flash sector tables are duplicated here.  The BSP_Flash_DeviceInfo
 * descriptor (initialised by BSP_Flash_Init() at startup) is the single
 * source of truth for sector addresses, sizes, and HAL sector IDs.
 *
 * Compared to the OVERWRITE_ONLY version the critical change is in
 * flash_area_get_sectors():
 *
 *   OVERWRITE_ONLY: MCUBoot calls get_sectors() once to size the scratch area.
 *                   Errors are non-fatal; the function can be a stub.
 *
 *   SWAP_USING_SCRATCH: MCUBoot calls get_sectors() for EVERY slot and the
 *                       scratch area before performing any swap step.  The
 *                       returned flash_sector array is the authoritative map
 *                       MCUBoot uses to decide:
 *                         - How many swap steps are needed.
 *                         - The erase/write address of each step.
 *                         - Whether the scratch area is large enough.
 *                       An incorrect return from this function causes silent
 *                       data corruption or an infinite reboot loop.
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>

#include "flash_map_backend/flash_map_backend.h"
#include "bootutil/bootutil_log.h"
#include "flash_layout.h"

/* Watchdog feed – implemented in os_abstraction.c */
extern void mcuboot_watchdog_feed(void);

/* ═══════════════════════════════════════════════════════════════════════════
 * Static flash area descriptors
 *
 * MCUBoot owns the struct flash_area type; we populate it with our layout.
 * All offsets are device-relative (from MCUBOOT_FLASH_DEVICE_BASE = 0x08000000).
 * ═══════════════════════════════════════════════════════════════════════════ */
static const struct flash_area s_flash_areas[] = {
    {
        .fa_id        = FLASH_AREA_ID_BOOTLOADER,
        .fa_device_id = 0,
        .fa_off       = MCUBOOT_FLASH_AREA_BOOTLOADER_OFFSET,
        .fa_size      = MCUBOOT_FLASH_AREA_BOOTLOADER_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_ID_IMAGE_0,
        .fa_device_id = 0,
        .fa_off       = MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_OFFSET,
        .fa_size      = MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_ID_IMAGE_1,
        .fa_device_id = 0,
        .fa_off       = MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_OFFSET,
        .fa_size      = MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_ID_IMAGE_SCRATCH,
        .fa_device_id = 0,
        .fa_off       = MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_OFFSET,
        .fa_size      = MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_SIZE,
    },
};

#define FLASH_AREA_COUNT  (sizeof(s_flash_areas) / sizeof(s_flash_areas[0]))

/* ── Helpers ──────────────────────────────────────────────────────────────── */

/**
 * @brief  Convert a flash-area-relative offset to an absolute flash address.
 */
static inline uint32_t area_abs_addr(const struct flash_area *fa, uint32_t rel)
{
    return MCUBOOT_FLASH_DEVICE_BASE + fa->fa_off + rel;
}

/* ── STM32 flash erase (internal) ──────────────────────────────────────────
 * Erases every BSP sector that overlaps the absolute address range
 * [abs_start, abs_start + size).
 *
 * Sector geometry is obtained at runtime from BSP_Flash_GetDeviceInfo().
 * Erase is performed via BSP_Flash_EraseSectors().                           */
static int stm32_erase_range(uint32_t abs_start, uint32_t size)
{
    const BSP_Flash_DeviceInfo *dev = BSP_Flash_GetDeviceInfo();
    if (dev == NULL) {
        BOOT_LOG_ERR("erase: BSP Flash not initialised");
        return -EIO;
    }

    const uint32_t abs_end = abs_start + size;

    for (uint8_t b = 0; b < dev->numBanks; b++) {
        const BSP_Flash_BankInfo *bank = &dev->banks[b];

        for (uint8_t s = 0; s < bank->numSectors; s++) {
            const BSP_Flash_SectorInfo *sec = &bank->sectors[s];
            const uint32_t sec_end = sec->baseAddress + sec->sizeBytes;

            /* Skip sectors fully outside the range. */
            if (sec->baseAddress >= abs_end || sec_end <= abs_start) {
                continue;
            }

            BOOT_LOG_DBG("erase bank=%u hal_id=%u addr=0x%08X size=0x%X",
                         (unsigned)b,
                         (unsigned)sec->halSectorId,
                         (unsigned)sec->baseAddress,
                         (unsigned)sec->sizeBytes);

            uint32_t bad = 0xFFFFFFFFU;
            BSP_Flash_Status st = BSP_Flash_EraseSectors(b,
                                                         sec->halSectorId,
                                                         1, &bad);
            if (st != BSP_FLASH_OK) {
                BOOT_LOG_ERR("erase FAILED hal_id=%u bad=0x%X",
                             (unsigned)sec->halSectorId, (unsigned)bad);
                return -EIO;
            }

#ifdef MCUBOOT_WATCHDOG_FEED
            MCUBOOT_WATCHDOG_FEED();
#endif
        }
    }
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * MCUBoot flash_map_backend API
 * ═══════════════════════════════════════════════════════════════════════════ */

int flash_area_open(uint8_t id, const struct flash_area **fap)
{
    for (size_t i = 0; i < FLASH_AREA_COUNT; i++) {
        if (s_flash_areas[i].fa_id == id) {
            *fap = &s_flash_areas[i];
            BOOT_LOG_DBG("open id=%u off=0x%X size=0x%X",
                         id,
                         (unsigned)s_flash_areas[i].fa_off,
                         (unsigned)s_flash_areas[i].fa_size);
            return 0;
        }
    }
    BOOT_LOG_ERR("open: unknown id=%u", id);
    return -ENOENT;
}

void flash_area_close(const struct flash_area *fa)
{
    (void)fa;
}

int flash_area_read(const struct flash_area *fa,
                    uint32_t off, void *dst, uint32_t len)
{
    if (off + len > fa->fa_size) {
        BOOT_LOG_ERR("read OOB off=0x%X len=%u fa_size=0x%X",
                     (unsigned)off, (unsigned)len, (unsigned)fa->fa_size);
        return -ERANGE;
    }
    memcpy(dst, (const void *)area_abs_addr(fa, off), len);
    return 0;
}

int flash_area_write(const struct flash_area *fa,
                     uint32_t off, const void *src, uint32_t len)
{
    if (off + len > fa->fa_size) {
        BOOT_LOG_ERR("write OOB");
        return -ERANGE;
    }
    if ((off % FLASH_WRITE_ALIGN) || (len % FLASH_WRITE_ALIGN)) {
        BOOT_LOG_ERR("write align error off=%u len=%u",
                     (unsigned)off, (unsigned)len);
        return -EINVAL;
    }

    BSP_Flash_Status st = BSP_Flash_ProgramBuffer(area_abs_addr(fa, off),
                                                  (const uint8_t *)src,
                                                  len);
    return (st == BSP_FLASH_OK) ? 0 : -EIO;
}

int flash_area_erase(const struct flash_area *fa, uint32_t off, uint32_t len)
{
    if (off + len > fa->fa_size) {
        BOOT_LOG_ERR("erase OOB");
        return -ERANGE;
    }

    return stm32_erase_range(area_abs_addr(fa, off), len);
}

uint8_t flash_area_align(const struct flash_area *fa)
{
    (void)fa;
    return (uint8_t)FLASH_WRITE_ALIGN;
}

uint8_t flash_area_erased_val(const struct flash_area *fa)
{
    (void)fa;
    return FLASH_ERASED_VAL;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * flash_area_get_sectors()   ← the critical swap function
 *
 * Returns the list of physical sectors that make up the flash area identified
 * by fa_id.  MCUBoot's swap engine calls this for:
 *   - The primary slot   → to know how many swap steps to perform.
 *   - The secondary slot → to mirror with the primary sector-by-sector.
 *   - The scratch area   → to verify it can hold the largest sector.
 *
 * Sector geometry is queried from the BSP device descriptor
 * (BSP_Flash_GetDeviceInfo()) rather than a hardcoded table.
 *
 * Correctness requirements:
 *   1. sectors[i].fs_off  is relative to the START of the flash area (not the
 *      device base), so sector 0 always has fs_off = 0.
 *   2. sectors[i].fs_size is the erasable unit size in bytes.
 *   3. Sectors must be listed in ascending address order.
 *   4. Their offsets + sizes must exactly tile the area: no gaps, no overlaps.
 *   5. *cnt must be set to the number of sectors found (not the input capacity).
 *
 * On entry, *cnt is the capacity of the sectors[] array (the caller allocates
 * it with MCUBOOT_MAX_IMG_SECTORS elements).  Return -ENOSPC if the area has
 * more sectors than that capacity.
 * ═══════════════════════════════════════════════════════════════════════════ */
int flash_area_get_sectors(int fa_id, uint32_t *cnt,
                            struct flash_sector *sectors)
{
    /* Locate the flash area descriptor. */
    const struct flash_area *fa = NULL;
    for (size_t i = 0; i < FLASH_AREA_COUNT; i++) {
        if ((int)s_flash_areas[i].fa_id == fa_id) {
            fa = &s_flash_areas[i];
            break;
        }
    }
    if (!fa) {
        BOOT_LOG_ERR("get_sectors: unknown fa_id=%d", fa_id);
        return -ENOENT;
    }

    /* Query the BSP for the active flash device descriptor. */
    const BSP_Flash_DeviceInfo *dev = BSP_Flash_GetDeviceInfo();
    if (dev == NULL) {
        BOOT_LOG_ERR("get_sectors: BSP Flash not initialised");
        return -EIO;
    }

    /* Convert the area's device-relative offsets to absolute addresses
     * so they can be compared directly against BSP sector base addresses. */
    const uint32_t area_abs_start = MCUBOOT_FLASH_DEVICE_BASE + fa->fa_off;
    const uint32_t area_abs_end   = area_abs_start + fa->fa_size;
    uint32_t       found          = 0;

    /* Walk every sector in every bank of the BSP device descriptor.
     * Collect every sector whose address range falls inside this flash area. */
    for (uint8_t b = 0; b < dev->numBanks; b++) {
        const BSP_Flash_BankInfo *bank = &dev->banks[b];

        for (uint8_t s = 0; s < bank->numSectors; s++) {
            const BSP_Flash_SectorInfo *sec = &bank->sectors[s];
            const uint32_t sec_end = sec->baseAddress + sec->sizeBytes;

            /* Skip sectors fully outside this area. */
            if (sec->baseAddress >= area_abs_end || sec_end <= area_abs_start) {
                continue;
            }

            /* Detect a partially-overlapping sector – this means the flash
             * layout in flash_layout.h does not align with physical sector
             * boundaries, which will break the swap engine.                  */
            if (sec->baseAddress < area_abs_start || sec_end > area_abs_end) {
                BOOT_LOG_ERR("get_sectors: area id=%d [0x%X..0x%X) "
                             "partially overlaps sector [0x%X..0x%X). "
                             "Fix flash_layout.h to align with sector boundaries.",
                             fa_id,
                             (unsigned)area_abs_start, (unsigned)area_abs_end,
                             (unsigned)sec->baseAddress, (unsigned)sec_end);
                return -EINVAL;
            }

            if (found >= *cnt) {
                BOOT_LOG_ERR("get_sectors: area id=%d has >%u sectors; "
                             "increase MCUBOOT_MAX_IMG_SECTORS",
                             fa_id, (unsigned)*cnt);
                return -ENOSPC;
            }

            /* fs_off is area-relative (sector 0 always at offset 0). */
            sectors[found].fs_off  = sec->baseAddress - area_abs_start;
            sectors[found].fs_size = sec->sizeBytes;
            found++;
        }
    }

    if (found == 0) {
        BOOT_LOG_ERR("get_sectors: no sectors found for fa_id=%d", fa_id);
        return -ENOENT;
    }

    BOOT_LOG_DBG("get_sectors: fa_id=%d found=%u "
                 "(first off=0x%X size=0x%X, last off=0x%X size=0x%X)",
                 fa_id, (unsigned)found,
                 (unsigned)sectors[0].fs_off,
                 (unsigned)sectors[0].fs_size,
                 (unsigned)sectors[found-1].fs_off,
                 (unsigned)sectors[found-1].fs_size);

    *cnt = found;
    return 0;
}

int flash_area_get_sector(const struct flash_area *fa, uint32_t off, struct flash_sector *sector)
{
    if (!fa || !sector) return -EINVAL;
    
    const BSP_Flash_DeviceInfo *dev = BSP_Flash_GetDeviceInfo();
    if (dev == NULL) return -EIO;

    uint32_t area_abs_addr = MCUBOOT_FLASH_DEVICE_BASE + fa->fa_off;
    uint32_t target_abs_addr = area_abs_addr + off;

    for (uint8_t b = 0; b < dev->numBanks; b++) {
        const BSP_Flash_BankInfo *bank = &dev->banks[b];
        for (uint8_t s = 0; s < bank->numSectors; s++) {
            const BSP_Flash_SectorInfo *sec = &bank->sectors[s];
            uint32_t sec_end = sec->baseAddress + sec->sizeBytes;
            if (target_abs_addr >= sec->baseAddress && target_abs_addr < sec_end) {
                sector->fs_off = sec->baseAddress - area_abs_addr;
                sector->fs_size = sec->sizeBytes;
                return 0;
            }
        }
    }
    return -ENOENT;
}

/* ── Flash area ID helpers ─────────────────────────────────────────────────
 * Called by MCUBoot's multi-image boot and swap_misc logic.                  */

int flash_area_id_from_image_slot(int slot)
{
    switch (slot) {
    case 0:  return FLASH_AREA_ID_IMAGE_0;
    case 1:  return FLASH_AREA_ID_IMAGE_1;
    default:
        BOOT_LOG_ERR("id_from_slot: invalid slot=%d", slot);
        return -EINVAL;
    }
}

int flash_area_id_from_multi_image_slot(int image_index, int slot)
{
    if (image_index != 0) { return -EINVAL; }
    return flash_area_id_from_image_slot(slot);
}

int flash_area_id_for_image_scratch(void)
{
    return FLASH_AREA_ID_IMAGE_SCRATCH;
}

/* ── Scratch-area size validation ──────────────────────────────────────────
 * MCUBoot calls this (via boot_scratch_area_size()) to verify the scratch
 * area is large enough to hold the biggest sector in the image slots.
 *
 * The sector sizes are queried from the BSP device descriptor rather than
 * a hardcoded table.                                                        */
bool flash_area_scratch_is_large_enough(void)
{
    const BSP_Flash_DeviceInfo *dev = BSP_Flash_GetDeviceInfo();
    if (dev == NULL) {
        BOOT_LOG_ERR("scratch check: BSP Flash not initialised");
        return false;
    }

    /* Find the largest sector that falls inside the primary or secondary
     * image slots by comparing BSP sector addresses against the slot
     * absolute address ranges. */
    uint32_t max_sector_size = 0;
    const uint32_t pri_abs_start = MCUBOOT_FLASH_DEVICE_BASE + MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_OFFSET;
    const uint32_t pri_abs_end   = pri_abs_start + MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE;
    const uint32_t sec_abs_start = MCUBOOT_FLASH_DEVICE_BASE + MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_OFFSET;
    const uint32_t sec_abs_end   = sec_abs_start + MCUBOOT_FLASH_AREA_IMAGE_SECONDARY_SIZE;

    for (uint8_t b = 0; b < dev->numBanks; b++) {
        const BSP_Flash_BankInfo *bank = &dev->banks[b];

        for (uint8_t s = 0; s < bank->numSectors; s++) {
            const BSP_Flash_SectorInfo *sec = &bank->sectors[s];
            const uint32_t sec_end = sec->baseAddress + sec->sizeBytes;

            bool in_primary   = (sec->baseAddress >= pri_abs_start &&
                                 sec_end <= pri_abs_end);
            bool in_secondary = (sec->baseAddress >= sec_abs_start &&
                                 sec_end <= sec_abs_end);

            if ((in_primary || in_secondary) &&
                sec->sizeBytes > max_sector_size) {
                max_sector_size = sec->sizeBytes;
            }
        }
    }

    bool ok = (MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_SIZE >= max_sector_size);
    if (!ok) {
        BOOT_LOG_ERR("Scratch area (%u bytes) < largest slot sector (%u bytes)!",
                     (unsigned)MCUBOOT_FLASH_AREA_IMAGE_SCRATCH_SIZE,
                     (unsigned)max_sector_size);
    }
    return ok;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * flash_device_base()
 *
 * Returns the absolute base address of a flash device.  MCUBoot uses this
 * when verifying signatures (image_validate.c) to construct a pointer to
 * the image in flash.
 * ═══════════════════════════════════════════════════════════════════════════ */
int flash_device_base(uint8_t id, uintptr_t *base)
{
    (void)id;   /* only one flash device on STM32 */
    *base = (uintptr_t)MCUBOOT_FLASH_DEVICE_BASE;
    return 0;
}
