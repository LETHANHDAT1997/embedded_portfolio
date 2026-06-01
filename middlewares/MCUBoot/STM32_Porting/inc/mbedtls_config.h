/**
 * @file mbedtls_config.h
 * @brief mbedTLS compile-time configuration for MCUBoot on bare-metal STM32.
 *
 * This is a minimal configuration that enables exactly what MCUBoot needs for
 * ECDSA-P256 signature verification and optional AES-128-CTR image encryption.
 * Unused mbedTLS modules are explicitly disabled to keep code and RAM size
 * small (target: < 60 KB flash, < 4 KB RAM overhead above the heap).
 *
 * Usage:
 *   Add to your compiler flags: -DMBEDTLS_CONFIG_FILE="mbedtls_config.h"
 *   Ensure the directory containing this file is on the include path.
 */

#pragma once

/* ────────────────────────────────────────────────────────────────────────── *
 * Platform hooks
 * ────────────────────────────────────────────────────────────────────────── */

/** Enable the platform abstraction layer so we can override malloc/free.     */
/* #define MBEDTLS_PLATFORM_C */
/* #define MBEDTLS_PLATFORM_MEMORY */

#if defined(MBEDTLS_PLATFORM_C) && defined(MBEDTLS_PLATFORM_MEMORY)
/* Use compile-time macro overrides instead of runtime function pointers.
 * boot_calloc / boot_free are provided in os_abstraction.c.               */
#include <stddef.h>
extern void *boot_calloc(size_t nmemb, size_t size);
extern void  boot_free(void *ptr);
#define MBEDTLS_PLATFORM_CALLOC_MACRO   boot_calloc
#define MBEDTLS_PLATFORM_FREE_MACRO     boot_free

/** No file-system access in the bootloader.                                  */
/* #define MBEDTLS_FS_IO */

/** No POSIX net sockets.                                                     */
/* #define MBEDTLS_NET_C */

/* ────────────────────────────────────────────────────────────────────────── *
 * Entropy / RNG
 *
 * The bootloader only VERIFIES signatures; it never generates key material.
 * Therefore we do not need a working entropy source.  If you add image
 * encryption and need key generation, enable one of the options below.
 * ────────────────────────────────────────────────────────────────────────── */

/** Disable the entropy module (not needed for verify-only). */
/* #define MBEDTLS_ENTROPY_C */

/** Disable CTR-DRBG (not needed for verify-only). */
/* #define MBEDTLS_CTR_DRBG_C */

/**
 * If you DO need RNG (e.g. for key generation or ECDHE), enable one of:
 *
 *   Option A – software entropy (weak, debug only):
 *     #define MBEDTLS_NO_PLATFORM_ENTROPY
 *     #define MBEDTLS_TEST_NULL_ENTROPY     // !! INSECURE – debug only !!
 *
 *   Option B – STM32 hardware RNG:
 *     #define MBEDTLS_ENTROPY_HARDWARE_ALT  // implement mbedtls_hardware_poll()
 *     #define MBEDTLS_ENTROPY_C
 *     #define MBEDTLS_CTR_DRBG_C
 */

/* ────────────────────────────────────────────────────────────────────────── *
 * Hash algorithms
 * ────────────────────────────────────────────────────────────────────────── */

/** SHA-256 is required for image integrity hashing.                          */
#define MBEDTLS_SHA256_C

/** SHA-512 is NOT needed – save flash. */
/* #define MBEDTLS_SHA512_C */

/** SHA-1 is NOT needed. */
/* #define MBEDTLS_SHA1_C */

/** MD wrapper (enables mbedtls_md_* API used by some mbedTLS internals).    */
#define MBEDTLS_MD_C

/* ────────────────────────────────────────────────────────────────────────── *
 * Asymmetric crypto – ECDSA-P256
 * ────────────────────────────────────────────────────────────────────────── */

/** Big-number arithmetic – required by ECP/ECDSA.                           */
#define MBEDTLS_BIGNUM_C

/** Elliptic-curve library.                                                   */
#define MBEDTLS_ECP_C

/** Enable the secp256r1 (NIST P-256) curve only.                            */
#define MBEDTLS_ECP_DP_SECP256R1_ENABLED

/** Disable curves we do not use to save flash/RAM.                          */
/* #define MBEDTLS_ECP_DP_SECP192R1_ENABLED  */
/* #define MBEDTLS_ECP_DP_SECP224R1_ENABLED  */
/* #define MBEDTLS_ECP_DP_SECP384R1_ENABLED  */
/* #define MBEDTLS_ECP_DP_SECP521R1_ENABLED  */
/* #define MBEDTLS_ECP_DP_BP256R1_ENABLED    */
/* #define MBEDTLS_ECP_DP_CURVE25519_ENABLED */

/** ECDSA sign + verify.                                                      */
#define MBEDTLS_ECDSA_C

/**
 * ECP optimisations for Cortex-M.
 * Enables assembly-optimised field arithmetic for P-256 (significant speedup
 * on Cortex-M4/M7 with hardware multiplier).
 */
#define MBEDTLS_ECP_NIST_OPTIM

/**
 * Use the alternative ECP implementation (optional).
 * Define this and provide mbedtls_internal_ecp_* if you have a hardware PKA
 * accelerator (STM32L5, STM32H5, STM32WB55, etc.).
 */
/* #define MBEDTLS_ECP_ALT */

/* ────────────────────────────────────────────────────────────────────────── *
 * Public-key abstraction layer
 * ────────────────────────────────────────────────────────────────────────── */

/** PK layer – wraps RSA / ECDSA behind a common API.                        */
#define MBEDTLS_PK_C

/** PK parsing (reads DER/PEM SubjectPublicKeyInfo structures).               */
#define MBEDTLS_PK_PARSE_C

/** ASN.1 parser (required by PK_PARSE_C and ECDSA DER signatures).         */
#define MBEDTLS_ASN1_PARSE_C

/** ASN.1 writer (required even for parse-only in some mbedTLS versions).    */
#define MBEDTLS_ASN1_WRITE_C

/** OID mapping (translates ASN.1 OIDs to algorithm identifiers).            */
#define MBEDTLS_OID_C

/* ────────────────────────────────────────────────────────────────────────── *
 * Symmetric crypto – AES (required only when MCUBOOT_ENC_IMAGES is set)
 * ────────────────────────────────────────────────────────────────────────── */

#ifdef MCUBOOT_ENC_IMAGES
  /** AES block cipher core.                                                  */
  #define MBEDTLS_AES_C

  /** AES-CTR streaming mode for image decryption.                           */
  #define MBEDTLS_CIPHER_MODE_CTR

  /** Cipher abstraction layer (wraps AES modes).                            */
  #define MBEDTLS_CIPHER_C

  /**
   * Use the STM32 CRYP hardware accelerator (optional).
   * Enable when available (F4/F7/H7 with CRYP IP) and implement
   * mbedtls_aes_crypt_ecb() as a thin wrapper around HAL_CRYP_*.
   */
  /* #define MBEDTLS_AES_ALT */
#endif /* MCUBOOT_ENC_IMAGES */

/* ────────────────────────────────────────────────────────────────────────── *
 * Features NOT needed – explicitly disabled to reduce code size
 * ────────────────────────────────────────────────────────────────────────── */

/* TLS record layer */
/* #define MBEDTLS_SSL_TLS_C     */
/* #define MBEDTLS_SSL_CLI_C     */
/* #define MBEDTLS_SSL_SRV_C     */

/* X.509 certificate processing */
/* #define MBEDTLS_X509_USE_C    */
/* #define MBEDTLS_X509_CRT_PARSE_C */

/* RSA (enable if MCUBOOT_SIGN_RSA) */
/* #define MBEDTLS_RSA_C         */
/* #define MBEDTLS_PKCS1_V15     */
/* #define MBEDTLS_PKCS1_V21     */

/* PKCS#5 / PKCS#12 */
/* #define MBEDTLS_PKCS5_C       */
/* #define MBEDTLS_PKCS12_C      */

/* DES / 3DES (legacy, not needed) */
/* #define MBEDTLS_DES_C         */

/* Diffie-Hellman (not needed for bootloader) */
/* #define MBEDTLS_DHM_C         */

/* Key exchange (ECDH) */
/* #define MBEDTLS_ECDH_C        */

/* ────────────────────────────────────────────────────────────────────────── *
 * Size / performance tuning
 * ────────────────────────────────────────────────────────────────────────── */

/**
 * Reduce window size for modular exponentiation.
 * 1 = smallest code/RAM (slower); 6 = fastest (more RAM).
 * For bootloader verify-only, 2 is a good tradeoff.
 */
#define MBEDTLS_MPI_WINDOW_SIZE   2

/**
 * Maximum size of MPIs (bytes).  256 bytes = 2048-bit RSA.
 * For ECDSA-P256 alone, 64 bytes is sufficient; keep 256 for RSA compatibility.
 */
#define MBEDTLS_MPI_MAX_SIZE      256

/**
 * Maximum fragment length for TLS records (not used in bootloader, but
 * mbedTLS may reference this constant in some builds).
 */
#define MBEDTLS_SSL_MAX_CONTENT_LEN  4096

/**
 * Reduce ECP window size to save RAM at the cost of ~20% slower ECDSA verify.
 * 2 = minimal RAM; 6 = maximum speed.
 */
#define MBEDTLS_ECP_WINDOW_SIZE   3
#define MBEDTLS_ECP_FIXED_POINT_OPTIM  1   /* cache base point multiples     */

/* ────────────────────────────────────────────────────────────────────────── *
 * Error reporting
 * ────────────────────────────────────────────────────────────────────────── */

/** Enable mbedtls_strerror() for human-readable error messages in logs.     */
#define MBEDTLS_ERROR_C

/* ────────────────────────────────────────────────────────────────────────── *
 * Consistency check (do not remove)
 * ────────────────────────────────────────────────────────────────────────── */
/* Note: mbedtls/check_config.h is included via mbedtls/build_info.h.
 * Do NOT include it here to avoid double-inclusion issues.               */
#endif