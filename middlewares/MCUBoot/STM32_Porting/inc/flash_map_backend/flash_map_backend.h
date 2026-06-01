/**
 * @file flash_map_backend.h
 * @brief MCUBoot flash map backend interface – STM32 bare-metal port.
 *
 * MCUBoot's internal code includes this header as:
 *   #include <flash_map_backend/flash_map_backend.h>
 *
 * This file declares the types and function prototypes that the bootloader
 * core (bootutil) needs from the platform.  The implementation lives in
 * flash_map_backend.c.
 */

#ifndef __FLASH_MAP_BACKEND_H__
#define __FLASH_MAP_BACKEND_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════════════════════════════
 * Types
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Descriptor for a contiguous area of flash.
 *
 * MCUBoot uses this to represent each "flash area" – bootloader, primary slot,
 * secondary slot, and scratch.  The offsets are device-relative (from
 * MCUBOOT_FLASH_DEVICE_BASE).
 */
struct flash_area {
    uint8_t  fa_id;         /**< Flash area ID (FLASH_AREA_ID_*) */
    uint8_t  fa_device_id;  /**< Device ID (0 for internal flash) */
    uint16_t pad16;         /**< Padding for alignment */
    uint32_t fa_off;        /**< Offset from MCUBOOT_FLASH_DEVICE_BASE */
    uint32_t fa_size;       /**< Size in bytes */
};

/**
 * @brief  Descriptor for one physical flash sector within a flash area.
 *
 * Returned by flash_area_get_sectors().
 */
struct flash_sector {
    uint32_t fs_off;        /**< Offset relative to start of the flash area */
    uint32_t fs_size;       /**< Sector size in bytes */
};

/* ═══════════════════════════════════════════════════════════════════════════
 * Flash area lifecycle
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Open a flash area by ID.
 * @param  id   Flash area ID (FLASH_AREA_ID_*)
 * @param  fap  [out] Pointer to the flash area descriptor.
 * @return 0 on success, negative errno on failure.
 */
int flash_area_open(uint8_t id, const struct flash_area **fap);

/**
 * @brief  Close a previously opened flash area.
 */
void flash_area_close(const struct flash_area *fa);

/* ═══════════════════════════════════════════════════════════════════════════
 * Flash I/O
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Read data from a flash area.
 * @param  fa   Flash area descriptor.
 * @param  off  Offset from start of the area.
 * @param  dst  Destination buffer.
 * @param  len  Number of bytes to read.
 * @return 0 on success, negative errno on failure.
 */
int flash_area_read(const struct flash_area *fa,
                    uint32_t off, void *dst, uint32_t len);

/**
 * @brief  Write data to a flash area.
 * @param  fa   Flash area descriptor.
 * @param  off  Offset from start of the area (must be FLASH_WRITE_ALIGN aligned).
 * @param  src  Source buffer.
 * @param  len  Number of bytes to write (must be FLASH_WRITE_ALIGN aligned).
 * @return 0 on success, negative errno on failure.
 */
int flash_area_write(const struct flash_area *fa,
                     uint32_t off, const void *src, uint32_t len);

/**
 * @brief  Erase a range within a flash area.
 * @param  fa   Flash area descriptor.
 * @param  off  Offset from start of the area.
 * @param  len  Number of bytes to erase.
 * @return 0 on success, negative errno on failure.
 */
int flash_area_erase(const struct flash_area *fa,
                     uint32_t off, uint32_t len);

/**
 * @brief  Return the write alignment for a flash area (in bytes).
 */
uint8_t flash_area_align(const struct flash_area *fa);

/**
 * @brief  Return the erased value for a flash area (typically 0xFF).
 */
uint8_t flash_area_erased_val(const struct flash_area *fa);

/* ═══════════════════════════════════════════════════════════════════════════
 * Sector query
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Get the sector layout of a flash area.
 *
 * @param  fa_id    Flash area ID.
 * @param  cnt      [in/out] On input: capacity of sectors[]; on output: actual count.
 * @param  sectors  [out] Array to fill with sector descriptors.
 * @return 0 on success, negative errno on failure.
 */
int flash_area_get_sectors(int fa_id, uint32_t *cnt,
                            struct flash_sector *sectors);

/**
 * @brief  Get the sector descriptor for a given offset within a flash area.
 * @param  fa      Flash area descriptor.
 * @param  off     Offset from start of the flash area.
 * @param  sector  [out] Sector descriptor to fill.
 * @return 0 on success, negative errno on failure.
 */
int flash_area_get_sector(const struct flash_area *fa, uint32_t off, struct flash_sector *sector);

/* ═══════════════════════════════════════════════════════════════════════════
 * ID helpers
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Convert a slot index to a flash area ID.
 * @param  slot  0 = primary, 1 = secondary.
 * @return Flash area ID, or negative errno on invalid slot.
 */
int flash_area_id_from_image_slot(int slot);

/**
 * @brief  Multi-image version of flash_area_id_from_image_slot().
 */
int flash_area_id_from_multi_image_slot(int image_index, int slot);

/**
 * @brief  Return the flash area ID for the scratch area.
 */
int flash_area_id_for_image_scratch(void);

/* ═══════════════════════════════════════════════════════════════════════════
 * Inline accessor functions
 *
 * MCUBoot's core uses these to abstract field access on flash_area /
 * flash_sector.  They must be visible in every translation unit that includes
 * this header.
 * ═══════════════════════════════════════════════════════════════════════════ */

static inline uint8_t flash_area_get_id(const struct flash_area *fa)
{
    return fa->fa_id;
}

static inline uint8_t flash_area_get_device_id(const struct flash_area *fa)
{
    return fa->fa_device_id;
}

static inline uint32_t flash_area_get_off(const struct flash_area *fa)
{
    return fa->fa_off;
}

static inline uint32_t flash_area_get_size(const struct flash_area *fa)
{
    return fa->fa_size;
}

static inline uint32_t flash_sector_get_off(const struct flash_sector *fs)
{
    return fs->fs_off;
}

static inline uint32_t flash_sector_get_size(const struct flash_sector *fs)
{
    return fs->fs_size;
}

/**
 * @brief  Return the absolute base address of a flash device.
 * @param  id    Flash device ID (0 = internal flash).
 * @param  base  [out] Base address.
 * @return 0 on success.
 */
int flash_device_base(uint8_t id, uintptr_t *base);

#ifdef __cplusplus
}
#endif

#endif /* __FLASH_MAP_BACKEND_H__ */
