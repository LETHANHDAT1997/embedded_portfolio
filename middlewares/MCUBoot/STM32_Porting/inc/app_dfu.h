/**
 * @file app_dfu.h
 * @brief Application-side OTA / DFU interface for MCUBoot SWAP_USING_SCRATCH.
 *
 * This header is part of the *application* codebase, not the bootloader.
 * It wraps MCUBoot's bootutil public API into a clean, application-friendly
 * interface for:
 *
 *   1. Writing a new firmware image into the secondary slot.
 *   2. Marking the new image as "pending" so MCUBoot will swap on next boot.
 *   3. Confirming the current image is good (prevents automatic rollback).
 *   4. Querying swap state.
 *   5. Triggering an explicit revert (downgrade) if needed.
 *
 * ── Call sequence for a successful OTA update ────────────────────────────
 *
 *   [App v1.0 running]
 *       │
 *       ├─ dfu_begin_write()           erase secondary slot
 *       ├─ dfu_write_chunk() × N       write image chunks
 *       ├─ dfu_end_write()             verify trailing hash
 *       ├─ dfu_set_pending()           write swap request to slot trailer
 *       └─ dfu_reboot()                NVIC_SystemReset()
 *
 *   [MCUBoot runs: verifies, decrypts, swaps primary ↔ secondary]
 *
 *   [App v2.0 running]
 *       ├─ (self-tests pass)
 *       └─ dfu_confirm()               write image_ok to slot trailer
 *                                      → prevents MCUBoot reverting on crash
 *
 * ── Rollback ─────────────────────────────────────────────────────────────
 *
 *   If App v2.0 crashes before calling dfu_confirm(), MCUBoot will detect
 *   that image_ok was never set and will swap the slots back to restore
 *   App v1.0 on the next boot.
 */

#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ── Return codes ────────────────────────────────────────────────────────── */
typedef enum {
    DFU_OK              =  0,
    DFU_ERR_FLASH       = -1,   /* HAL flash error                           */
    DFU_ERR_ALIGN       = -2,   /* write offset / length not aligned         */
    DFU_ERR_OVERFLOW    = -3,   /* chunk would exceed slot                   */
    DFU_ERR_VERIFY      = -4,   /* readback mismatch after write             */
    DFU_ERR_NOT_STARTED = -5,   /* dfu_begin_write() not called first        */
    DFU_ERR_BAD_IMAGE   = -6,   /* MCUBoot image validation failed           */
    DFU_ERR_STATE       = -7,   /* unexpected swap state                     */
} dfu_err_t;

/* ── Image information returned by dfu_get_image_info() ─────────────────── */
typedef struct {
    uint8_t  major;
    uint8_t  minor;
    uint16_t revision;
    uint32_t build_num;
    uint32_t image_size;    /* bytes, including MCUBoot header               */
} dfu_image_info_t;

/* ── Swap state returned by dfu_get_swap_state() ────────────────────────── */
typedef enum {
    DFU_SWAP_NONE    = 0,   /* no upgrade pending                            */
    DFU_SWAP_TEST    = 1,   /* trial upgrade pending (will revert if no confirm) */
    DFU_SWAP_PERM    = 2,   /* permanent upgrade pending                     */
    DFU_SWAP_REVERT  = 3,   /* MCUBoot is about to restore the previous image*/
    DFU_SWAP_UNKNOWN = 4,
} dfu_swap_state_t;

/* ═══════════════════════════════════════════════════════════════════════════
 * Write API
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Open the secondary slot and erase it ready for a new image.
 *
 * Must be called once before any dfu_write_chunk() calls.  Erases the entire
 * secondary slot.  This takes 2–4 seconds on STM32F407.
 *
 * @return DFU_OK on success.
 */
dfu_err_t dfu_begin_write(void);

/**
 * @brief Write a chunk of the new image into the secondary slot.
 *
 * Chunks must be written in order from offset 0 without gaps.  Both offset
 * and len must be multiples of FLASH_WRITE_ALIGN (4 bytes for STM32F4).
 *
 * The caller is responsible for chunking a received binary into aligned
 * pieces.  A typical chunk size is 256 or 512 bytes.
 *
 * @param offset  Byte offset from the start of the secondary slot.
 * @param data    Source buffer.
 * @param len     Number of bytes to write.
 * @return DFU_OK, DFU_ERR_FLASH, DFU_ERR_ALIGN, or DFU_ERR_OVERFLOW.
 */
dfu_err_t dfu_write_chunk(uint32_t offset, const void *data, size_t len);

/**
 * @brief Finalise the write and optionally verify the image.
 *
 * Validates that the image written to the secondary slot has a valid MCUBoot
 * header (magic + version fields) and that a readback SHA-256 matches the
 * hash TLV embedded in the image.
 *
 * @param image_size  Total number of bytes written (must match the binary).
 * @return DFU_OK, DFU_ERR_BAD_IMAGE, or DFU_ERR_FLASH.
 */
dfu_err_t dfu_end_write(uint32_t image_size);

/* ═══════════════════════════════════════════════════════════════════════════
 * Boot control API
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Mark the secondary slot as "pending" (trial upgrade).
 *
 * Writes the swap-request magic to the secondary slot's trailer.  MCUBoot
 * will perform the swap on the next boot.  If the new application does not
 * call dfu_confirm() within its startup, MCUBoot will automatically revert
 * to the previous image on the subsequent boot.
 *
 * Call this after dfu_end_write() returns DFU_OK, then call dfu_reboot().
 *
 * @return DFU_OK on success.
 */
dfu_err_t dfu_set_pending(void);

/**
 * @brief Mark the secondary slot as "pending" for a permanent upgrade.
 *
 * Unlike dfu_set_pending(), MCUBoot will NOT revert to the previous image
 * if the new application fails to confirm.  Use only when the previous image
 * cannot be restored (e.g. factory image provisioning).
 *
 * @return DFU_OK on success.
 */
dfu_err_t dfu_set_pending_permanent(void);

/**
 * @brief Confirm the running image (called from the new application).
 *
 * Sets image_ok in the primary slot trailer.  MCUBoot uses this to know
 * the image booted successfully and should not be rolled back.
 *
 * Must be called after a successful self-test.  If not called and the
 * application crashes, MCUBoot reverts on the next boot.
 *
 * @return DFU_OK on success.
 */
dfu_err_t dfu_confirm(void);

/**
 * @brief Request an explicit rollback to the image currently in the secondary
 *        slot (i.e. the image that was just swapped out).
 *
 * This only works in SWAP mode.  After calling dfu_reboot(), MCUBoot will
 * detect the revert request and swap the slots back.
 *
 * @return DFU_OK on success, DFU_ERR_STATE if no revertible image exists.
 */
dfu_err_t dfu_request_revert(void);

/**
 * @brief Reset the MCU to trigger the pending swap.
 *
 * This is just a wrapper around NVIC_SystemReset().  The application should
 * perform any necessary shutdown (flush logs, close comms) before calling it.
 *
 * This function does not return.
 */
void dfu_reboot(void) __attribute__((noreturn));

/* ═══════════════════════════════════════════════════════════════════════════
 * Query API
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Return the current swap state (pending, none, revert, …).
 */
dfu_swap_state_t dfu_get_swap_state(void);

/**
 * @brief Read the image header from a slot and populate @p info.
 *
 * @param slot  0 = primary, 1 = secondary.
 * @param info  Output structure.
 * @return DFU_OK, or DFU_ERR_BAD_IMAGE if the slot has no valid MCUBoot header.
 */
dfu_err_t dfu_get_image_info(int slot, dfu_image_info_t *info);

/**
 * @brief Return true if the primary slot's image is confirmed (image_ok set).
 */
bool dfu_is_image_confirmed(void);
