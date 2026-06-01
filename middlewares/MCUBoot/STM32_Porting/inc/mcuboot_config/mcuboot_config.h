/**
 * @file mcuboot_config.h
 * @brief MCUBoot compile-time configuration for STM32 HAL + mbedTLS port.
 *
 * This file is based on the Macro_Reference.md and tailored for:
 *   - Strategy: SWAP_USING_SCRATCH
 *   - Signature: ECDSA-P256
 *   - Backend: mbedTLS
 */
#pragma once

/* ── Upgrade strategy ────────────────────────────────────────────────────── */
/* Choose exactly one. */
/* #define MCUBOOT_OVERWRITE_ONLY */
/* #define MCUBOOT_OVERWRITE_ONLY_FAST */
// #define MCUBOOT_SWAP_USING_SCRATCH 1
/* #define MCUBOOT_SWAP_USING_MOVE */
/* #define MCUBOOT_DIRECT_XIP */
/* #define MCUBOOT_DIRECT_XIP_REVERT */
/* #define MCUBOOT_RAM_LOAD */
/* #define MCUBOOT_SINGLE_APPLICATION_SLOT */

/* ── Signature algorithm ─────────────────────────────────────────────────── */
/* Choose exactly one. */
/* #define MCUBOOT_SIGN_RSA */
/* #define MCUBOOT_SIGN_RSA_LEN 2048 */
// #define MCUBOOT_SIGN_EC256
/* #define MCUBOOT_SIGN_EC384 */
/* #define MCUBOOT_SIGN_ED25519 */
/* #define MCUBOOT_SIGN_ED25519_NO_PSA */

/* ── Hash algorithm ──────────────────────────────────────────────────────── */
/* #define MCUBOOT_SHA256 */
/* #define MCUBOOT_SHA512 */

/* ── Image encryption (optional) ─────────────────────────────────────────── */
/* #define MCUBOOT_ENC_IMAGES */
/* #define MCUBOOT_ENCRYPT_RSA */
/* #define MCUBOOT_ENCRYPT_EC256 */
/* #define MCUBOOT_ENCRYPT_X25519 */
/* #define MCUBOOT_AES_128 */
/* #define MCUBOOT_AES_256 */
/* #define MCUBOOT_SWAP_SAVE_ENCTLV */

/* ── Crypto back-end ─────────────────────────────────────────────────────── */
/* Choose exactly one. */
// #define MCUBOOT_USE_MBED_TLS
/* #define MCUBOOT_USE_TINYCRYPT */
/* #define MCUBOOT_USE_PSA_CRYPTO */
/* #define MCUBOOT_USE_NRF_EXTERNAL_CRYPTO */
/* #define MCUBOOT_BUILTIN_KEY */
/* #define MCUBOOT_HW_KEY */

/* ── Image validation behaviour ──────────────────────────────────────────── */
/* #define MCUBOOT_VALIDATE_PRIMARY_SLOT */
/* #define MCUBOOT_VALIDATE_PRIMARY_SLOT_ONCE */
/* #define MCUBOOT_DOWNGRADE_PREVENTION */
/* #define MCUBOOT_DOWNGRADE_PREVENTION_SECURITY_COUNTER */
/* #define MCUBOOT_HW_ROLLBACK_PROT */
/* #define MCUBOOT_USE_TLV_ALLOW_LIST */

/* ── Slot / image count / multi-image ────────────────────────────────────── */
#define MCUBOOT_IMAGE_NUMBER         1     /* 1 = single image; 2 = dual image */
#define MCUBOOT_BOOT_MAX_ALIGN       8     /* Must be >= 8 for SWAP modes (MCUBoot static_assert) */
#define MCUBOOT_MAX_IMG_SECTORS      128   /* Maximum number of flash sectors per area */

/* ── Boot record / shared data (measured boot) ───────────────────────────── */
/* #define MCUBOOT_MEASURED_BOOT */
/* #define MCUBOOT_DATA_SHARING */

/* ── Serial recovery (in-bootloader DFU) ─────────────────────────────────── */
/* #define MCUBOOT_SERIAL */
/* #define MCUBOOT_SERIAL_DIRECT_IMAGE_UPLOAD */
/* #define MCUBOOT_SERIAL_IMG_GRP_HASH */
/* #define MCUBOOT_SERIAL_IMG_GRP_IMAGE_STATE */

/* ── Fault injection hardening (FIH) ─────────────────────────────────────── */
/* Choose exactly one FIH profile */
#define MCUBOOT_FIH_PROFILE_OFF
/* #define MCUBOOT_FIH_PROFILE_LOW */
/* #define MCUBOOT_FIH_PROFILE_MEDIUM */
/* #define MCUBOOT_FIH_PROFILE_HIGH */

/* ── Logging ─────────────────────────────────────────────────────────────── */
#define MCUBOOT_HAVE_LOGGING         1
#define MCUBOOT_LOG_LEVEL            MCUBOOT_LOG_LEVEL_INFO
#define MCUBOOT_HAVE_ASSERT_H
/* #define MCUBOOT_USE_SNPRINTF         1 */

void boot_assert_fail(const char *file, int line, const char *expr);
#define BOOT_ASSERT(req) do { if (!(req)) boot_assert_fail(__FILE__, __LINE__, #req); } while (0)


/* ── Platform behaviour ──────────────────────────────────────────────────── */
/* #define MCUBOOT_SWAP_USING_OFFSET */
/* #define MCUBOOT_BOOTSTRAP */
/* #define MCUBOOT_ENCRYPT_KW */

extern void mcuboot_watchdog_feed(void);
#define MCUBOOT_WATCHDOG_FEED()      mcuboot_watchdog_feed()
#define MCUBOOT_USE_FLASH_AREA_GET_SECTORS  /* Required for swap strategies */

