/**
 * @file main.c
 * @brief Ứng dụng kiểm thử Secure Bootloader với pipeline AES-128-CCM + SHA-256
 * + ECDSA P-256.
 *
 * Pipeline kiểm thử (Encrypt-then-Hash):
 *   BƯỚC 1 : Parse & xác thực header (magic, version, trích xuất các trường)
 *   BƯỚC 2 : SHA-256 cuốn chiếu trên CIPHERTEXT (chunk 10 bytes để test
 * streaming) BƯỚC 3 : ECDSA P-256 verify(digest_of_ciphertext, signature,
 * public_key) → Không cần giải mã — NHANH BƯỚC 4 : AES-128-CCM
 * decrypt(ciphertext, nonce, mac_tag, aes_key) → plaintext → Gọi SAU KHI verify
 * PASS BƯỚC 5 : In plaintext để xác nhận nội dung gốc
 *
 * Test vector được tạo bởi:
 *   python sha256_ecdsa_p256_encryption.py --firmware test_payload.bin
 * --version 0x00000002 Plaintext gốc: "STM32F446 Secure Firmware Upgrade Test
 * Payload!" (47 bytes)
 */

#include "main.h"
#include "SHA256_ECDSA_P256_AES_128_CCM_Encryption.h"
#include "system_log.h"
#include "system_manager.h"
#include "system_utility.h"
#include "weact_stm32446.h"

/* Tự động include keys.h nếu được sinh tự động bởi tool Python */
#if __has_include("keys.h")
#include "keys.h"
#define USE_AUTO_GENERATED_KEYS
#endif

/* ═══════════════════════════════════════════════════════════════════════════
 * 1. ECDSA P-256 Public Key (64 bytes raw = x[32] || y[32])
 *    Tạo bởi: python sha256_ecdsa_p256_encryption.py --genkey
 *    File: keys/public_key_raw.bin
 * ═══════════════════════════════════════════════════════════════════════════
 */
#ifdef USE_AUTO_GENERATED_KEYS
static const uint8_t *g_ecdsa_public_key = ECDSA_PUBLIC_KEY;
#else
static const uint8_t g_ecdsa_public_key[64U] = 
{
    0x5CU, 0x46U, 0xF9U, 0x8DU, 0xCCU, 0x81U, 0x68U, 0xCBU, 0x35U, 0x2BU, 0xADU,
    0x7AU, 0x03U, 0x46U, 0xCEU, 0x9AU, 0x1AU, 0x96U, 0xB4U, 0xD2U, 0x6DU, 0x12U,
    0xCFU, 0x8DU, 0xE7U, 0x10U, 0x74U, 0xA7U, 0x12U, 0x22U, 0x4BU, 0xC7U, 0x5DU,
    0x9CU, 0x00U, 0x8DU, 0xF8U, 0x71U, 0xBFU, 0xA8U, 0x66U, 0x0DU, 0xFCU, 0xB2U,
    0x1FU, 0x84U, 0xE9U, 0x92U, 0x81U, 0x78U, 0x32U, 0xACU, 0xFBU, 0x80U, 0xC5U,
    0x1BU, 0x11U, 0xB1U, 0x39U, 0x16U, 0x6DU, 0x6AU, 0x65U, 0x6EU,
};
#endif

/* ═══════════════════════════════════════════════════════════════════════════
 * 2. AES-128 Symmetric Key (16 bytes)
 *    Tạo bởi: python sha256_ecdsa_p256_encryption.py --genkey
 *    File: keys/aes_key.bin
 *    CẢNH BÁO: Trong production, key này phải được bảo vệ (read-protect,
 * TrustZone, v.v.)
 * ═══════════════════════════════════════════════════════════════════════════
 */
#ifdef USE_AUTO_GENERATED_KEYS
static const uint8_t *g_aes_ccm_key = AES_CCM_KEY;
#else
static const uint8_t g_aes_ccm_key[16U] = 
{
    0x12U, 0x51U, 0x3CU, 0x16U, 0x37U, 0x49U, 0x30U, 0x07U,
    0x5EU, 0xA4U, 0xF7U, 0xE7U, 0x75U, 0xD8U, 0xC0U, 0x83U,
};
#endif

/* ═══════════════════════════════════════════════════════════════════════════
 * 3. Gói firmware giả lập (559 bytes = 512 bytes padded header + 47 bytes
 * ciphertext) Tạo bởi: python sha256_ecdsa_p256_encryption.py --firmware
 * test_payload.bin --version 0x00000002 Plaintext gốc: "STM32F446 Secure
 * Firmware Upgrade Test Payload!" (47 bytes)
 *
 *    Header layout (Tổng 512 bytes):
 *    ┌──────────────────┬────────────┬──────────────┬─────────────────────────────────────────────────┐
 *    │ Khoảng Byte      │ Kích thước │ Kiểu dữ liệu │ Mô tả                                           │
 *    ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
 *    │ 0   - 3          │ 4 bytes    │ char[4]      │ Magic bytes ("FWUP")                            │
 *    │ 4   - 7          │ 4 bytes    │ uint32_t     │ Kích thước PLAINTEXT firmware (little-endian)   │
 *    │ 8   - 11         │ 4 bytes    │ uint32_t     │ Phiên bản firmware (little-endian)              │
 *    │ 12  - 75         │ 64 bytes   │ uint8_t[64]  │ Chữ ký ECDSA P-256 [r (32B) || s (32B)]         │
 *    │ 76  - 87         │ 12 bytes   │ uint8_t[12]  │ AES-128-CCM Nonce                               │
 *    │ 88  - 103        │ 16 bytes   │ uint8_t[16]  │ AES-128-CCM Authentication Tag                  │
 *    │ 104 - 511        │ 408 bytes  │ uint8_t[408] │ Đệm dữ liệu 0xFF (để header tròn 512 bytes)     │
 *    ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
 *    │ 512 trở đi       │ N bytes    │ uint8_t[N]   │ Ciphertext (N = fw_size bytes)                  │
 *    └──────────────────┴────────────┴──────────────┴─────────────────────────────────────────────────┘
 * ═══════════════════════════════════════════════════════════════════════════
 */
static const uint8_t g_dummy_fw_enc_signed[559U] = 
{
    0x46U, 0x57U, 0x55U, 0x50U, 0x2FU, 0x00U, 0x00U, 0x00U, 0x02U, 0x00U, 0x00U,
    0x00U, 0xB3U, 0x9BU, 0x66U, 0x7DU, 0x28U, 0x5FU, 0x47U, 0x3FU, 0xB5U, 0x14U,
    0x4FU, 0x69U, 0x99U, 0x1DU, 0x9BU, 0x96U, 0xA7U, 0xCBU, 0x59U, 0x80U, 0xF0U,
    0x9DU, 0xC7U, 0x2BU, 0x2EU, 0x1CU, 0x04U, 0xB7U, 0x56U, 0x46U, 0x30U, 0xCBU,
    0xCAU, 0x8DU, 0x9EU, 0x21U, 0xCFU, 0xD6U, 0xE2U, 0x4EU, 0xCDU, 0xA6U, 0xF4U,
    0x88U, 0x7AU, 0xAFU, 0x0EU, 0x3BU, 0xE4U, 0x00U, 0xD0U, 0x39U, 0x33U, 0xDDU,
    0x45U, 0x43U, 0xE5U, 0xE0U, 0x02U, 0xBEU, 0x74U, 0xF9U, 0x3EU, 0xABU, 0xC7U,
    0x7EU, 0x5EU, 0x0DU, 0x3CU, 0x75U, 0x20U, 0xD9U, 0x14U, 0x10U, 0xEFU, 0x2AU,
    0x63U, 0xB0U, 0x50U, 0x31U, 0x2BU, 0x08U, 0x21U, 0xEBU, 0x7AU, 0xC1U, 0x14U,
    0xEFU, 0x67U, 0xDCU, 0x83U, 0xB7U, 0x99U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
    0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xD2U,
    0xE5U, 0x04U, 0x74U, 0xE3U, 0xA1U, 0xE3U, 0xBAU, 0x7CU, 0x7AU, 0xD1U, 0xBCU,
    0xB4U, 0xF7U, 0x69U, 0xF7U, 0x42U, 0x24U, 0x00U, 0x89U, 0x61U, 0x6BU, 0x8EU,
    0x3DU, 0x2FU, 0xE9U, 0x75U, 0x6FU, 0xB4U, 0x67U, 0x9DU, 0x27U, 0xB0U, 0x9EU,
    0x20U, 0x49U, 0x6CU, 0x2FU, 0x39U, 0x1FU, 0x01U, 0xF8U, 0x7CU, 0x57U, 0x99U,
    0xA6U, 0x2DU,
};

/* ═══════════════════════════════════════════════════════════════════════════
 * Buffer RAM để giải mã AES vào
 * Kích thước = fw_size (plaintext) + CRYPTO_AES_MAC_TAG_SIZE (scratch)
 * ═══════════════════════════════════════════════════════════════════════════
 */
#define TEST_FW_PLAINTEXT_SIZE (47U)
static uint8_t
    g_plaintext_buf[TEST_FW_PLAINTEXT_SIZE + CRYPTO_AES_MAC_TAG_SIZE];

/* ═══════════════════════════════════════════════════════════════════════════
 * Entry point
 * ═══════════════════════════════════════════════════════════════════════════
 */
int main(void) 
{
  System_Utility_Queue_Init();

  if (System_Manager_Init() != SYSTEM_INIT_SUCCESS_STATE) 
  {
    while (1) 
    {
      LOG_ERROR("System Manager Initialization Failed!");
      BSP_Delay(1000);
    }
  }

  LOG_INFOR("====================================================");
  LOG_INFOR("  BOOTLOADER CRYPTO VERIFICATION TEST (TINYCRYPT)");
  LOG_INFOR("  Pipeline: AES-128-CCM + SHA-256 + ECDSA P-256");
  LOG_INFOR("  Mode: Encrypt-then-Hash");
  LOG_INFOR("====================================================");
  BSP_Delay(100);

  Crypto_Result_t res;

  /* =========================================================================
   * BƯỚC 1: Parse & xác thực Header
   *   - Kiểm tra magic "FWUP"
   *   - Anti-rollback: version mới > current_version (= 1)
   *   - Trích xuất: fw_size, fw_version, signature(64B), aes_nonce(13B),
   * aes_tag(16B)
   * =========================================================================
   */
  LOG_INFOR("[BUOC 1] Parse & xac thuc Header...");

  uint32_t fw_size = 0U;
  uint32_t fw_version = 0U;
  uint8_t extracted_sig[CRYPTO_ECDSA_SIGNATURE_SIZE];
  uint8_t extracted_nonce[CRYPTO_AES_NONCE_SIZE];
  uint8_t extracted_tag[CRYPTO_AES_MAC_TAG_SIZE];
  uint32_t current_running_version = 1U;

  res = FW_Package_Header_Parse(g_dummy_fw_enc_signed, (const uint8_t *)"FWUP",
                                CRYPTO_FW_MAGIC_SIZE, current_running_version,
                                &fw_size, &fw_version, extracted_sig,
                                extracted_nonce, extracted_tag);

  if (res != CRYPTO_OK) 
  {
    LOG_ERROR("[FAIL] Parse Header that bai! Ma loi: %u", (unsigned)res);
    while (1) 
    {
      BSP_Delay(1000);
    }
  }

  LOG_INFOR("[PASS] Header hop le!");
  LOG_INFOR("  - Firmware Size (plaintext) : %u bytes", (unsigned)fw_size);
  LOG_INFOR("  - Firmware Version          : 0x%08X", (unsigned)fw_version);
  LOG_INFOR("  - Signature  [0..7]: %02X %02X %02X %02X %02X %02X %02X %02X",
            extracted_sig[0], extracted_sig[1], extracted_sig[2],
            extracted_sig[3], extracted_sig[4], extracted_sig[5],
            extracted_sig[6], extracted_sig[7]);
  LOG_INFOR("  - AES Nonce  [0..7]: %02X %02X %02X %02X %02X %02X %02X %02X",
            extracted_nonce[0], extracted_nonce[1], extracted_nonce[2],
            extracted_nonce[3], extracted_nonce[4], extracted_nonce[5],
            extracted_nonce[6], extracted_nonce[7]);
  LOG_INFOR("  - AES Tag    [0..7]: %02X %02X %02X %02X %02X %02X %02X %02X",
            extracted_tag[0], extracted_tag[1], extracted_tag[2],
            extracted_tag[3], extracted_tag[4], extracted_tag[5],
            extracted_tag[6], extracted_tag[7]);
  BSP_Delay(50);

  /* =========================================================================
   * BƯỚC 2: SHA-256 cuốn chiếu trên CIPHERTEXT
   *   Hash trực tiếp phần ciphertext (sau header, 47 bytes) bằng chunk 10 bytes
   *   để kiểm chứng cơ chế streaming với chunk lẻ (không bội số 64).
   *   Encrypt-then-Hash: không cần giải mã trước khi verify.
   * =========================================================================
   */
  LOG_INFOR("[BUOC 2] SHA-256 cuon chieu tren CIPHERTEXT (chunk 10 bytes)...");

  res = SHA256_Hash_Init();
  if (res != CRYPTO_OK) 
  {
    LOG_ERROR("[FAIL] Khoi tao SHA-256 that bai! Ma loi: %u", (unsigned)res);
    while (1) 
    {
      BSP_Delay(1000);
    }
  }

  const uint8_t *cipher_ptr = g_dummy_fw_enc_signed + CRYPTO_FW_HEADER_SIZE;
  uint32_t bytes_remaining = fw_size; /* ciphertext cùng kích thước plaintext */
  uint32_t offset = 0U;

  while (bytes_remaining > 0U) 
  {
    uint32_t chunk_size = (bytes_remaining > 10U) ? 10U : bytes_remaining;

    res = SHA256_Hash_Update(cipher_ptr + offset, chunk_size);
    if (res != CRYPTO_OK) 
    {
      LOG_ERROR("[FAIL] SHA256_Hash_Update tai offset %u that bai!",
                (unsigned)offset);
      while (1) 
      {
        BSP_Delay(1000);
      }
    }

    bytes_remaining -= chunk_size;
    offset += chunk_size;
  }

  Crypto_Digest_t digest;
  res = SHA256_Hash_Final(&digest);
  if (res != CRYPTO_OK) 
  {
    LOG_ERROR("[FAIL] SHA256_Hash_Final that bai! Ma loi: %u", (unsigned)res);
    while (1) 
    {
      BSP_Delay(1000);
    }
  }

  LOG_INFOR("[PASS] Tinh SHA-256(ciphertext) thanh cong!");
  LOG_INFOR("  - Digest: %02X%02X%02X%02X%02X%02X%02X%02X...", digest.digest[0],
            digest.digest[1], digest.digest[2], digest.digest[3],
            digest.digest[4], digest.digest[5], digest.digest[6],
            digest.digest[7]);
  BSP_Delay(50);

  /* =========================================================================
   * BƯỚC 3: ECDSA P-256 Verify trên digest của CIPHERTEXT
   *   Xác thực chữ ký TRÊN CIPHERTEXT — không cần giải mã.
   *   → Nhanh, không leak plaintext, reject firmware giả ngay lập tức.
   * =========================================================================
   */
  LOG_INFOR("[BUOC 3] ECDSA P-256 verify tren digest(ciphertext)...");

  res = ECDSA_P256_Verify(&digest, extracted_sig, g_ecdsa_public_key);
  if (res != CRYPTO_OK) 
  {
    LOG_ERROR("====================================================");
    LOG_ERROR("  [FAIL] CHU KY KHONG HOP LE! FIRMWARE BI GIA MAO!");
    LOG_ERROR("  Ma loi: %u — Tu choi firmware.", (unsigned)res);
    LOG_ERROR("====================================================");
    while (1) 
    {
      BSP_Delay(1000);
    }
  }

  LOG_INFOR("[PASS] ECDSA P-256 verify THANH CONG! Chu ky hop le.");
  BSP_Delay(50);

  /* =========================================================================
   * BƯỚC 4: AES-128-CCM Decrypt
   *   Chỉ thực hiện SAU KHI ECDSA verify PASS.
   *   Giải mã ciphertext → plaintext, đồng thời xác thực MAC tag.
   *   Buffer g_plaintext_buf phải có kích thước >= fw_size +
   * CRYPTO_AES_MAC_TAG_SIZE.
   * =========================================================================
   */
  LOG_INFOR("[BUOC 4] AES-128-CCM decrypt ciphertext → plaintext...");

  res = AES_CCM_Decrypt(
      cipher_ptr,      /* ciphertext bắt đầu sau header */
      fw_size,         /* kích thước ciphertext = kích thước plaintext */
      extracted_nonce, /* CCM nonce 13 bytes từ header */
      extracted_tag,   /* CCM mac tag 16 bytes từ header */
      g_aes_ccm_key,   /* AES-128 key 16 bytes */
      g_plaintext_buf  /* output buffer (>= fw_size + 16 bytes) */
  );

  if (res != CRYPTO_OK) 
  {
    LOG_ERROR("====================================================");
    LOG_ERROR("  [FAIL] AES-CCM DECRYPT THAT BAI!");
    LOG_ERROR("  MAC tag khong khop hoac loi giai ma. Ma loi: %u", (unsigned)res);
    LOG_ERROR("====================================================");
    while (1) 
    {
      BSP_Delay(1000);
    }
  }

  LOG_INFOR("[PASS] AES-128-CCM decrypt THANH CONG! MAC tag hop le.");

  /* Null-terminate để in chuỗi an toàn (plaintext không có '\0') */
  if (fw_size < sizeof(g_plaintext_buf)) 
  {
    g_plaintext_buf[fw_size] = '\0';
  }
  LOG_INFOR("  - Plaintext: \"%s\" (%u bytes)", (char *)g_plaintext_buf, (unsigned)fw_size);
  BSP_Delay(50);

  /* =========================================================================
   * KẾT QUẢ CUỐI CÙNG
   * =========================================================================
   */
  LOG_INFOR("====================================================");
  LOG_INFOR("  [PASS] KIEM THU HOAN THANH THANH CONG!");
  LOG_INFOR("  Tat ca buoc verify & decrypt deu PASS.");
  LOG_INFOR("  Pipeline: AES-CCM encrypt → SHA-256(cipher) → ECDSA sign");
  LOG_INFOR("  Bootloader: ECDSA verify → AES-CCM decrypt → Flash");
  LOG_INFOR("====================================================");

  /* Nhấp nháy LED báo hiệu kiểm thử hoàn tất thành công */
  while (1) 
  {
    BSP_LED1_TOGGLE();
    BSP_Delay(200);
  }
}
