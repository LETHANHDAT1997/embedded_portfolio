#ifndef SHA256_ECDSA_P256_AES_128_CCM_ENCRYPTION_H
#define SHA256_ECDSA_P256_AES_128_CCM_ENCRYPTION_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ============================================================
 *  Kích thước hằng số — ECDSA P-256
 * ============================================================ */
#define CRYPTO_SHA256_DIGEST_SIZE   (32U) /* SHA-256 output: 32 bytes */
#define CRYPTO_ECC_PUBLIC_KEY_SIZE  (64U) /* ECDSA P-256 public key: x(32) + y(32) */
#define CRYPTO_ECDSA_SIGNATURE_SIZE (64U) /* ECDSA P-256 signature: r(32) + s(32) */
#define CRYPTO_FW_MAGIC_SIZE        (4U)  /* FW magic size: 4 bytes ("FWUP") */

/* ============================================================
 *  Kích thước hằng số — AES-128-CCM (TinyCrypt)
 *
 *  TinyCrypt chỉ hỗ trợ AES-128 (16-byte key).
 *  CCM (Counter with CBC-MAC) là AEAD mode:
 *    - Confidentiality: AES-CTR encrypt
 *    - Integrity/Auth : CBC-MAC tag
 *  CCM không yêu cầu giải mã để verify MAC (tag check nhanh).
 * ============================================================ */
#define CRYPTO_AES_KEY_SIZE     (16U) /* AES-128: 16 bytes */
#define CRYPTO_AES_NONCE_SIZE   (12U) /* CCM nonce: 12 bytes (để hỗ trợ encrypt firmware >64KB) */
#define CRYPTO_AES_MAC_TAG_SIZE (16U) /* CCM authentication tag: 16 bytes (tối đa) */

/* NOTE: PRIVATE_KEY không được định nghĩa ở đây.
 *       Service này chỉ chạy trên device (bootloader) — chỉ verify và decrypt.
 *       Private key (ECDSA) và AES key chỉ tồn tại trên build server. */

/* ============================================================
 *  Hardcoded keys — Paste từ output của tool Python --genkey
 *  (Bảo mật: các key này KHÔNG được commit lên git production)
 * ============================================================ */

/* ECDSA P-256 Public Key (64 bytes = x[32] || y[32])
 * Tạo bằng: python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey
 * Paste C array "ECDSA_PUBLIC_KEY" vào đây: */
/* static const uint8_t ECDSA_PUBLIC_KEY[CRYPTO_ECC_PUBLIC_KEY_SIZE] = { ... }; */

/* AES-128 Symmetric Key (16 bytes)
 * Tạo bằng: python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey
 * Paste C array "AES_CCM_KEY" vào đây: */
/* static const uint8_t AES_CCM_KEY[CRYPTO_AES_KEY_SIZE] = { ... }; */

/* ============================================================
 *  Kiểu trả về
 * ============================================================ */
typedef enum 
{
  CRYPTO_OK                   = 0,  /* Thành công */
  CRYPTO_ERR_NULL_PARAM       = 1,  /* Tham số NULL không hợp lệ */
  CRYPTO_ERR_SHA256_INIT      = 2,  /* tc_sha256_init() thất bại */
  CRYPTO_ERR_SHA256_UPDATE    = 3,  /* tc_sha256_update() thất bại */
  CRYPTO_ERR_SHA256_FINAL     = 4,  /* tc_sha256_final() thất bại */
  CRYPTO_ERR_SIGN_FAILED      = 5,  /* (reserved — sign không thực hiện trên device) */
  CRYPTO_ERR_VERIFY_FAILED    = 6,  /* uECC_verify() thất bại — signature không hợp lệ */
  CRYPTO_ERR_BAD_MAGIC        = 7,  /* Magic bytes không khớp */
  CRYPTO_ERR_BAD_VERSION      = 8,  /* Version firmware quá cũ (rollback protection) */
  CRYPTO_ERR_READ_FAILED      = 9,  /* Đọc dữ liệu từ flash thất bại */
  CRYPTO_ERR_AES_DECRYPT_FAIL = 10, /* tc_ccm_decryption_verification() thất bại */
  CRYPTO_ERR_INVALID_SIZE     = 11, /* Kích thước firmware không hợp lệ */
} Crypto_Result_t;

/* ============================================================
 *  Context giữ digest sau khi hash — dùng để truyền sang verify
 * ============================================================ */
typedef struct 
{
  uint8_t digest[CRYPTO_SHA256_DIGEST_SIZE];  /* SHA-256 digest của ciphertext đã hash */
  bool valid;                                 /* true nếu digest đã được tính xong */
} Crypto_Digest_t;

/* ============================================================
 *  Cấu trúc firmware package header
 *
 *  Pipeline: AES-128-CCM encrypt → SHA-256(ciphertext) → ECDSA sign → pack
 *  Bootloader: verify ECDSA(ciphertext) TRƯỚC (không cần giải mã) → AES decrypt
 * → flash
 *
 *  KHÔNG dùng struct để tránh alignment/padding của compiler.
 *  Header được parse thủ công bằng memcpy + offset.
 *
 *  Layout (bytes liên tục, không compiler padding):
 *  ┌──────────────────┬────────────┬──────────────┬─────────────────────────────────────────────────┐
 *  │ Khoảng Byte      │ Kích thước │ Kiểu dữ liệu │ Mô tả                                           │
 *  ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
 *  │ 0   - 3          │ 4 bytes    │ char[4]      │ Magic bytes ("FWUP")                            │
 *  │ 4   - 7          │ 4 bytes    │ uint32_t     │ Kích thước PLAINTEXT firmware (little-endian)   │
 *  │ 8   - 11         │ 4 bytes    │ uint32_t     │ Phiên bản firmware (little-endian)              │
 *  │ 12  - 75         │ 64 bytes   │ uint8_t[64]  │ Chữ ký ECDSA P-256 [r (32B) || s (32B)]         │
 *  │ 76  - 87         │ 12 bytes   │ uint8_t[12]  │ AES-128-CCM Nonce                               │
 *  │ 88  - 103        │ 16 bytes   │ uint8_t[16]  │ AES-128-CCM Authentication Tag                  │
 *  │ 104 - 511        │ 408 bytes  │ uint8_t[408] │ Đệm dữ liệu 0xFF (để header tròn 512 bytes)     │
 *  ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
 *  │ 512 trở đi       │ N bytes    │ uint8_t[N]   │ Ciphertext (N = fw_size bytes)                  │
 *  └──────────────────┴────────────┴──────────────┴─────────────────────────────────────────────────┘
 *
 *  NOTE: fw_size = kích thước PLAINTEXT — bootloader cần biết để cấp buffer
 * giải mã. digest KHÔNG lưu trong header — bootloader tự tính
 * SHA-256(ciphertext).
 * ============================================================ */
#define CRYPTO_FW_SIZE_FIELD_SIZE (4U)    /* fw_size : uint32 little-endian */
#define CRYPTO_FW_VERSION_FIELD_SIZE (4U) /* version : uint32 little-endian */

/* Offsets tính từ byte đầu tiên của header */
#define CRYPTO_FW_HEADER_OFFSET_MAGIC     (0U)
#define CRYPTO_FW_HEADER_OFFSET_FW_SIZE   (CRYPTO_FW_HEADER_OFFSET_MAGIC + CRYPTO_FW_MAGIC_SIZE)
#define CRYPTO_FW_HEADER_OFFSET_VERSION   (CRYPTO_FW_HEADER_OFFSET_FW_SIZE + CRYPTO_FW_SIZE_FIELD_SIZE)
#define CRYPTO_FW_HEADER_OFFSET_SIGNATURE (CRYPTO_FW_HEADER_OFFSET_VERSION + CRYPTO_FW_VERSION_FIELD_SIZE)
#define CRYPTO_FW_HEADER_OFFSET_AES_NONCE (CRYPTO_FW_HEADER_OFFSET_SIGNATURE + CRYPTO_ECDSA_SIGNATURE_SIZE)
#define CRYPTO_FW_HEADER_OFFSET_AES_TAG   (CRYPTO_FW_HEADER_OFFSET_AES_NONCE + CRYPTO_AES_NONCE_SIZE)

/* Tổng kích thước phần có dữ liệu (raw, chưa padding) */
#define CRYPTO_FW_HEADER_SIZE_RAW         (CRYPTO_FW_MAGIC_SIZE + CRYPTO_FW_SIZE_FIELD_SIZE + CRYPTO_FW_VERSION_FIELD_SIZE + CRYPTO_ECDSA_SIGNATURE_SIZE + CRYPTO_AES_NONCE_SIZE + CRYPTO_AES_MAC_TAG_SIZE)
/* = 4 + 4 + 4 + 64 + 12 + 16 = 104 bytes */

/* Header thực tế = 512 bytes (căn lề VTOR 0x200) */
#define CRYPTO_FW_HEADER_SIZE             (512U)

/* ============================================================
 *  API: SHA-256 Cuốn chiếu (Streaming / Chunk-by-chunk)
 *
 *  Dùng để hash CIPHERTEXT (sau header) theo từng chunk,
 *  tránh load toàn bộ firmware vào RAM.
 * ============================================================ */

/**
 * @brief  Khởi tạo bộ băm SHA-256 nội bộ.
 */
Crypto_Result_t SHA256_Hash_Init(void);

/**
 * @brief  Cập nhật thêm dữ liệu mới vào bộ băm nội bộ.
 * @param  data     Con trỏ tới dữ liệu cần hash (ciphertext chunk).
 * @param  data_len Độ dài dữ liệu tính bằng bytes.
 */
Crypto_Result_t SHA256_Hash_Update(const uint8_t *data, size_t data_len);

/**
 * @brief  Hoàn tất quá trình băm nội bộ và xuất ra digest 32 bytes cuối cùng.
 * @param  out_digest  Output: digest 32 bytes + flag valid.
 */
Crypto_Result_t SHA256_Hash_Final(Crypto_Digest_t *out_digest);

/* ============================================================
 *  API: ECDSA P-256 — Verify
 *  (Verify trực tiếp trên ciphertext digest — không cần giải mã trước)
 * ============================================================ */

/**
 * @brief  Xác minh chữ ký ECDSA P-256.
 *
 *         Bootloader gọi hàm này sau khi tự tính SHA-256(ciphertext).
 *         Verify TRÊN CIPHERTEXT → nhanh, không leak plaintext.
 *
 * @param  digest      SHA-256 digest vừa tính được từ CIPHERTEXT.
 * @param  signature   Chữ ký ECDSA 64 bytes [r(32)||s(32)].
 * @param  public_key  Public key P-256 64 bytes — hardcoded ECDSA_PUBLIC_KEY.
 *
 * @return CRYPTO_OK              nếu signature hợp lệ.
 *         CRYPTO_ERR_NULL_PARAM  nếu tham số NULL.
 *         CRYPTO_ERR_VERIFY_FAILED nếu signature sai (firmware bị giả mạo).
 */
Crypto_Result_t ECDSA_P256_Verify(const Crypto_Digest_t *digest,
                                  const uint8_t *signature,
                                  const uint8_t *public_key);

/* ============================================================
 *  API: AES-128-CCM Decrypt
 *  (Gọi SAU KHI ECDSA verify pass)
 * ============================================================ */

/**
 * @brief  Giải mã firmware bằng AES-128-CCM và xác thực MAC tag.
 *
 *         Chỉ gọi hàm này sau khi ECDSA_P256_Verify() trả về CRYPTO_OK.
 *
 *         TinyCrypt CCM:
 *           tc_ccm_config(&ccm_ctx, &aes_sched, nonce, CRYPTO_AES_NONCE_SIZE,
 * CRYPTO_AES_MAC_TAG_SIZE) tc_ccm_decryption_verification(plain_out, ...,
 * cipher_in, cipher_len, &ccm_ctx)
 *
 *         CCM tự xác thực MAC tag trong quá trình decrypt — nếu tag sai
 *         (ciphertext bị tamper), hàm trả về CRYPTO_ERR_AES_DECRYPT_FAIL.
 *
 * @param  cipher_in    Con trỏ tới ciphertext (phần data sau header).
 * @param  cipher_len   Kích thước ciphertext (= fw_size bytes).
 * @param  nonce        CCM nonce 12 bytes (trích từ header offset AES_NONCE).
 * @param  mac_tag      CCM auth tag 16 bytes (trích từ header offset AES_TAG).
 * @param  aes_key      AES-128 key 16 bytes — hardcoded AES_CCM_KEY.
 * @param  plain_out    Buffer nhận plaintext (ít nhất cipher_len bytes).
 *
 * @return CRYPTO_OK                 nếu giải mã thành công và MAC tag hợp lệ.
 *         CRYPTO_ERR_NULL_PARAM     nếu tham số NULL.
 *         CRYPTO_ERR_AES_DECRYPT_FAIL nếu MAC tag sai (ciphertext bị tamper).
 */
Crypto_Result_t AES_CCM_Decrypt(const uint8_t *cipher_in, size_t cipher_len,
                                const uint8_t *nonce, const uint8_t *mac_tag,
                                const uint8_t *aes_key, uint8_t *plain_out);

/* ============================================================
 *  API: Phân tích & Xác thực Header Firmware
 * ============================================================ */

/**
 * @brief  Phân tích và xác thực header của firmware package.
 *
 *         Kiểm tra magic, chống rollback, và trích xuất tất cả thông tin
 *         cần thiết cho pipeline verify + decrypt:
 *           - fw_size     : kích thước plaintext (để cấp buffer giải mã)
 *           - fw_version  : phiên bản firmware
 *           - signature   : ECDSA signature 64 bytes
 *           - aes_nonce   : CCM nonce 12 bytes
 *           - aes_tag     : CCM mac tag 16 bytes
 *
 * @param  header_buf      Bộ đệm chứa header (≥ CRYPTO_FW_HEADER_SIZE bytes).
 * @param  expected_magic  Magic mong đợi (ví dụ: "FWUP").
 * @param  magic_size      Kích thước magic (thường là CRYPTO_FW_MAGIC_SIZE).
 * @param  current_version Phiên bản hiện tại để chống rollback.
 * @param  out_fw_size     Output: kích thước plaintext firmware.
 * @param  out_fw_version  Output: phiên bản firmware mới.
 * @param  out_signature   Output: buffer 64 bytes nhận ECDSA signature.
 * @param  out_aes_nonce   Output: buffer 12 bytes nhận CCM nonce.
 * @param  out_aes_tag     Output: buffer 16 bytes nhận CCM mac tag.
 *
 * @return CRYPTO_OK nếu header hợp lệ.
 */
Crypto_Result_t FW_Package_Header_Parse(
    const uint8_t *header_buf, const uint8_t *expected_magic, size_t magic_size,
    uint32_t current_version, uint32_t *out_fw_size, uint32_t *out_fw_version,
    uint8_t *out_signature, uint8_t *out_aes_nonce, uint8_t *out_aes_tag);

#ifdef __cplusplus
}
#endif

#endif /* SHA256_ECDSA_P256_AES_128_CCM_ENCRYPTION_H */
