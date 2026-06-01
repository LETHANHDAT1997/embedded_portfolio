/**
 * @file crypto_backend.c
 * @brief MCUBoot crypto back-end – ECDSA-P256 signature verification via mbedTLS.
 *
 * MCUBoot's bootutil library calls the functions declared in
 *   <bootutil/sign_key.h>  and  <bootutil/crypto/ecdsa_p256.h>
 * (or the RSA / ED25519 equivalents) depending on the algorithm selected in
 * mcuboot_config.h.
 *
 * This file implements the ECDSA-P256 path.  To switch to RSA-2048 replace
 * the mbedTLS calls with mbedtls_pk_verify() using an RSA context, and set
 * MCUBOOT_SIGN_RSA in mcuboot_config.h.
 *
 * Required mbedTLS configuration (mbedtls_config.h):
 *   #define MBEDTLS_ECP_C
 *   #define MBEDTLS_ECDSA_C
 *   #define MBEDTLS_ECP_DP_SECP256R1_ENABLED
 *   #define MBEDTLS_SHA256_C
 *   #define MBEDTLS_ASN1_PARSE_C
 *   #define MBEDTLS_BIGNUM_C
 *   #define MBEDTLS_PLATFORM_C
 *   #define MBEDTLS_NO_PLATFORM_ENTROPY  (if no true RNG available)
 *   #define MBEDTLS_ENTROPY_HARDWARE_ALT (if STM32 RNG is available)
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* MCUBoot headers ---------------------------------------------------------- */
#include "bootutil/sign_key.h"
#include "bootutil/bootutil_log.h"
#include "mcuboot_config/mcuboot_config.h"



/* ── Public key storage ───────────────────────────────────────────────────── *
 *                                                                             *
 * The signing key embedded here at build time is the *public* verification   *
 * key only.  The private key never leaves the signing workstation.           *
 *                                                                             *
 * Generate a key pair (offline):                                              *
 *   openssl ecparam -name prime256v1 -genkey -noout -out priv.pem            *
 *   openssl ec -in priv.pem -pubout -out pub.pem                             *
 *   # Convert to C array:                                                     *
 *   python3 -c "                                                              *
 *     import sys, subprocess                                                  *
 *     d = subprocess.check_output(['openssl','ec','-in','pub.pem',           *
 *         '-pubin','-outform','DER'])                                         *
 *     print(','.join(f'0x{b:02x}' for b in d))"                              *
 *                                                                             *
 * Paste the resulting bytes into BOOT_PUBLIC_KEY_DER below.                  *
 * ─────────────────────────────────────────────────────────────────────────── */

/**
 * @brief DER-encoded SubjectPublicKeyInfo for the ECDSA-P256 verification key.
 *
 * Replace this placeholder with the actual bytes from your generated key.
 * The array starts with the ASN.1 SEQUENCE tag (0x30).
 */
const unsigned char BOOT_PUBLIC_KEY_DER[] = 
{
    0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86,
    0x48, 0xce, 0x3d, 0x02, 0x01, 0x06, 0x08, 0x2a,
    0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07, 0x03,
    0x42, 0x00, 0x04, 0x5d, 0xe6, 0x06, 0x94, 0x34,
    0x51, 0x9e, 0x9e, 0x44, 0x29, 0xdd, 0xa8, 0x4e,
    0x37, 0xba, 0x38, 0xf0, 0xd8, 0x35, 0xd3, 0x61,
    0x85, 0x00, 0x53, 0xcc, 0xb7, 0xf4, 0x3e, 0xdc,
    0x22, 0x0d, 0x30, 0x49, 0x8a, 0x16, 0x9d, 0xde,
    0xfe, 0xce, 0xf9, 0x31, 0xca, 0x18, 0x90, 0xab,
    0xaa, 0x55, 0x26, 0x88, 0x20, 0x95, 0x78, 0xd3,
    0xfd, 0xa5, 0xcf, 0xb8, 0x7f, 0xee, 0x9e, 0x6d,
    0x89, 0x15, 0xf0,
};
const unsigned int BOOT_PUBLIC_KEY_DER_LEN = sizeof(BOOT_PUBLIC_KEY_DER);

/* ══════════════════════════════════════════════════════════════════════════ *
 * Public Key array (Required by MCUBoot V2.x)
 *
 * bootutil uses this array to verify the signature of the image payload.
 * ══════════════════════════════════════════════════════════════════════════ */
const struct bootutil_key bootutil_keys[] = 
{
    {
        .key = BOOT_PUBLIC_KEY_DER,
        .len = &BOOT_PUBLIC_KEY_DER_LEN,
    },
};

const int bootutil_key_cnt = 1;


/* ══════════════════════════════════════════════════════════════════════════ *
 * Private Key for Image Decryption
 * ══════════════════════════════════════════════════════════════════════════ */
#ifdef MCUBOOT_ENC_IMAGES

#if defined(MCUBOOT_ENCRYPT_EC256)
/*
 * This key is used to unwrap the AES session key that comes with the image.
 * Generate an EC256 decryption keypair:
 *   openssl ecparam -name prime256v1 -genkey -noout -out enc-priv.pem
 * Convert the private key to DER format and paste it below.
 */

/* !! REPLACE WITH YOUR REAL DECRYPTION PRIVATE KEY !! */
/* Generated with: openssl ec -in enc-priv.pem -outform DER | xxd -i */
static const uint8_t BOOT_PRIVATE_KEY_DER[] = 
{
    0x30, 0x77, 0x02, 0x01, 0x01, 0x04, 0x20, 
    /* Thay 32 byte này bằng Private Key (X) của bạn: */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0xa0, 0x0a, 0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 
    0x3d, 0x03, 0x01, 0x07, 0xa1, 0x44, 0x03, 0x42, 
    0x00, 0x04, 
    /* Thay 64 byte này bằng Public Key (X, Y) tương ứng: */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01
};

static const unsigned int BOOT_PRIVATE_KEY_DER_LEN = sizeof(BOOT_PRIVATE_KEY_DER);

/* MCUBoot's bootutil/src/encrypted.c automatically looks for this variable */
const struct bootutil_key bootutil_enc_key = 
{
    .key = BOOT_PRIVATE_KEY_DER,
    .len = &BOOT_PRIVATE_KEY_DER_LEN,
};

#elif defined(MCUBOOT_ENCRYPT_RSA) || defined(MCUBOOT_ENCRYPT_KW) || defined(MCUBOOT_ENCRYPT_X25519)
    #error "Encryption is enabled, but the private key block for your chosen algorithm is missing in crypto_backend.c!"
#else
    #error "MCUBOOT_ENC_IMAGES is defined, but no encryption algorithm (EC256, RSA, etc.) is selected!"
#endif

#endif /* MCUBOOT_ENC_IMAGES */
