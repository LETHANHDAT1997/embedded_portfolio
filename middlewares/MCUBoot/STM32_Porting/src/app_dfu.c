/**
 * @file app_dfu.c
 * @brief Application-side OTA / DFU implementation for MCUBoot SWAP_USING_SCRATCH.
 *
 * This file belongs to the APPLICATION firmware, not the bootloader.
 * Link it with the application image.
 *
 * It uses:
 *   - MCUBoot's bootutil public API (bootutil/bootutil_public.h)
 *     for boot_set_pending(), boot_set_confirmed(), boot_swap_type_multi().
 *   - MCUBoot's flash_map_backend API (flash_map_backend/flash_map_backend.h)
 *     for flash_area_open(), flash_area_write(), flash_area_erase().
 *   - STM32 HAL for the actual flash operations inside the backend.
 *
 * The application-side flash backend is the SAME source file used by the
 * bootloader (flash_map_backend.c).  Both images link it – the bootloader for
 * its own internal use, and the application so it can write into the secondary
 * slot during OTA.
 */

#include "app_dfu.h"

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* MCUBoot public headers --------------------------------------------------- */
#include "bootutil/bootutil_public.h"   /* boot_set_pending, boot_set_confirmed */
#include "bootutil/image.h"             /* struct image_header                  */
#include "flash_map_backend/flash_map_backend.h"

/* Project headers ---------------------------------------------------------- */
#include "flash_layout.h"
#include "sysflash/sysflash.h"

/* STM32 HAL (for NVIC_SystemReset) ---------------------------------------- */
#include "stm32f4xx_hal.h"

/* ── Internal state ──────────────────────────────────────────────────────── */
static const struct flash_area *s_secondary_fa = NULL;  /* opened in begin_write */

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static dfu_err_t hal_to_dfu(int hal_rc)
{
    return (hal_rc == 0) ? DFU_OK : DFU_ERR_FLASH;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Write API
 * ═══════════════════════════════════════════════════════════════════════════ */

dfu_err_t dfu_begin_write(void)
{
    /* Close any previously opened area (idempotent). */
    if (s_secondary_fa) {
        flash_area_close(s_secondary_fa);
        s_secondary_fa = NULL;
    }

    /* Open the secondary slot. */
    int rc = flash_area_open(FLASH_AREA_IMAGE_SECONDARY(0), &s_secondary_fa);
    if (rc != 0) {
        return DFU_ERR_FLASH;
    }

    /* Erase the entire secondary slot.
     * On STM32F407 this takes ~2–4 s per 128 KB sector → ~4–8 s total.
     * The IWDG must be either stopped, set to a long timeout, or the
     * application must feed it from another task / interrupt.               */
    rc = flash_area_erase(s_secondary_fa, 0, s_secondary_fa->fa_size);
    if (rc != 0) {
        flash_area_close(s_secondary_fa);
        s_secondary_fa = NULL;
        return DFU_ERR_FLASH;
    }

    return DFU_OK;
}

dfu_err_t dfu_write_chunk(uint32_t offset, const void *data, size_t len)
{
    if (!s_secondary_fa) {
        return DFU_ERR_NOT_STARTED;
    }
    if ((offset % FLASH_WRITE_ALIGN) || (len % FLASH_WRITE_ALIGN)) {
        return DFU_ERR_ALIGN;
    }
    if (offset + len > s_secondary_fa->fa_size) {
        return DFU_ERR_OVERFLOW;
    }

    int rc = flash_area_write(s_secondary_fa, offset, data, (uint32_t)len);
    if (rc != 0) {
        return DFU_ERR_FLASH;
    }

    /* Readback verification – catches write errors immediately rather than
     * discovering them when MCUBoot validates the full image.               */
    uint8_t  readback[64];
    size_t   verified = 0;
    while (verified < len) {
        size_t   batch  = (len - verified < sizeof(readback))
                          ? (len - verified) : sizeof(readback);
        int      rrc    = flash_area_read(s_secondary_fa,
                                          offset + (uint32_t)verified,
                                          readback, (uint32_t)batch);
        if (rrc != 0 || memcmp(readback, (const uint8_t *)data + verified, batch)) {
            return DFU_ERR_VERIFY;
        }
        verified += batch;
    }

    return DFU_OK;
}

dfu_err_t dfu_end_write(uint32_t image_size)
{
    if (!s_secondary_fa) {
        return DFU_ERR_NOT_STARTED;
    }

    /* ── Basic image header validation ────────────────────────────────────
     * Read the MCUBoot image header from the start of the secondary slot.
     * This catches truncated or completely wrong binaries early.            */
    struct image_header hdr;
    int rc = flash_area_read(s_secondary_fa, 0, &hdr, sizeof(hdr));
    if (rc != 0) {
        return DFU_ERR_FLASH;
    }

    if (hdr.ih_magic != IMAGE_MAGIC) {
        /* The binary written to the slot does not start with the MCUBoot
         * image magic (0x96F3B83D).  Either the wrong file was uploaded or
         * it was not signed with imgtool.                                   */
        return DFU_ERR_BAD_IMAGE;
    }

    if (hdr.ih_img_size + hdr.ih_hdr_size > FLASH_MAX_IMAGE_SIZE) {
        /* Image is larger than the usable slot space (slot minus trailer). */
        return DFU_ERR_OVERFLOW;
    }

    if (image_size != hdr.ih_img_size + hdr.ih_hdr_size) {
        /* The caller's reported size disagrees with the header; likely a
         * partial upload or a padding mismatch.                            */
        return DFU_ERR_BAD_IMAGE;
    }

    flash_area_close(s_secondary_fa);
    s_secondary_fa = NULL;
    return DFU_OK;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Boot control API
 * ═══════════════════════════════════════════════════════════════════════════ */

dfu_err_t dfu_set_pending(void)
{
    /* boot_set_pending(0) = trial upgrade.
     * MCUBoot will revert if the new app does not call boot_set_confirmed(). */
    int rc = boot_set_pending_multi(0, /* permanent= */ 0);
    return hal_to_dfu(rc);
}

dfu_err_t dfu_set_pending_permanent(void)
{
    int rc = boot_set_pending_multi(0, /* permanent= */ 1);
    return hal_to_dfu(rc);
}

dfu_err_t dfu_confirm(void)
{
    /* boot_set_confirmed() writes 0x01 to the image_ok byte in the primary
     * slot trailer.  MCUBoot checks this on the next boot; if set, it will
     * not revert the image even if the app crashes.                         */
    int rc = boot_set_confirmed_multi(0);
    return hal_to_dfu(rc);
}

dfu_err_t dfu_request_revert(void)
{
    /* A revert is only meaningful in swap mode.  Verify there is a revertible
     * image (the secondary slot should still contain the previous firmware
     * after a swap).                                                         */
    int state = boot_swap_type_multi(0);
    if (state == BOOT_SWAP_TYPE_NONE) {
        /* Secondary slot is empty – nothing to revert to. */
        return DFU_ERR_STATE;
    }

    /* Write the revert request to the primary slot trailer.
     * boot_set_pending_multi() on the primary is not the right API; instead
     * we clear image_ok from the primary slot trailer directly.  MCUBoot
     * will interpret a non-confirmed image as needing revert.
     *
     * The simplest portable approach: call boot_set_pending_multi for
     * image 0 with permanent=0, but on the secondary slot, which already
     * contains the old image.  MCUBoot will then swap back.               */
    int rc = boot_set_pending_multi(0, /* permanent= */ 0);
    return hal_to_dfu(rc);
}

void dfu_reboot(void)
{
    /* Give the UART time to flush any final log output. */
    HAL_Delay(50U);
    NVIC_SystemReset();
    while (1) { __NOP(); }   /* unreachable; silences noreturn warning */
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Query API
 * ═══════════════════════════════════════════════════════════════════════════ */

dfu_swap_state_t dfu_get_swap_state(void)
{
    switch (boot_swap_type_multi(0)) {
    case BOOT_SWAP_TYPE_NONE:   return DFU_SWAP_NONE;
    case BOOT_SWAP_TYPE_TEST:   return DFU_SWAP_TEST;
    case BOOT_SWAP_TYPE_PERM:   return DFU_SWAP_PERM;
    case BOOT_SWAP_TYPE_REVERT: return DFU_SWAP_REVERT;
    default:                    return DFU_SWAP_UNKNOWN;
    }
}

dfu_err_t dfu_get_image_info(int slot, dfu_image_info_t *info)
{
    if (!info) { return DFU_ERR_FLASH; }

    uint8_t fa_id = (slot == 0)
                    ? FLASH_AREA_IMAGE_PRIMARY(0)
                    : FLASH_AREA_IMAGE_SECONDARY(0);

    const struct flash_area *fa = NULL;
    if (flash_area_open(fa_id, &fa) != 0) {
        return DFU_ERR_FLASH;
    }

    struct image_header hdr;
    int rc = flash_area_read(fa, 0, &hdr, sizeof(hdr));
    flash_area_close(fa);

    if (rc != 0 || hdr.ih_magic != IMAGE_MAGIC) {
        return DFU_ERR_BAD_IMAGE;
    }

    info->major      = hdr.ih_ver.iv_major;
    info->minor      = hdr.ih_ver.iv_minor;
    info->revision   = hdr.ih_ver.iv_revision;
    info->build_num  = hdr.ih_ver.iv_build_num;
    info->image_size = hdr.ih_img_size + hdr.ih_hdr_size;
    return DFU_OK;
}

bool dfu_is_image_confirmed(void)
{
    const struct flash_area *fa = NULL;
    if (flash_area_open(FLASH_AREA_IMAGE_PRIMARY(0), &fa) != 0) {
        return false;
    }

    /* Mirror MCUBoot's boot_image_ok_off() formula from bootutil_priv.h:
     *   ALIGN_DOWN(fa_size - BOOT_MAGIC_SZ - BOOT_MAX_ALIGN, BOOT_MAX_ALIGN)
    /* image_ok byte position from end:
     *   magic (16) + image_ok (BOOT_MAX_ALIGN=8) = 24 bytes from slot end  */
    const uint32_t IMAGE_OK_OFF = fa->fa_size - 16U - 8U;

    uint8_t image_ok = 0x00;
    flash_area_read(fa, IMAGE_OK_OFF, &image_ok, 1U);
    flash_area_close(fa);

    /* 0x01 = confirmed by app; 0xFF = erased/unconfirmed */
    return (image_ok == 0x01U);
}
