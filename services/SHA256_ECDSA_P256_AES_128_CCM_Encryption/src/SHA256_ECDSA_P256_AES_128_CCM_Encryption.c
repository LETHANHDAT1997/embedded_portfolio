#include "SHA256_ECDSA_P256_AES_128_CCM_Encryption.h"
#include "tinycrypt/aes.h"
#include "tinycrypt/ccm_mode.h"
#include "tinycrypt/constants.h"
#include "tinycrypt/ecc.h"
#include "tinycrypt/ecc_dsa.h"
#include "tinycrypt/sha256.h"
#include <string.h>
#include "system_log.h"

/* ============================================================
 *  Context băm cuốn chiếu tĩnh — ẩn nội bộ Service
 *  (Đơn luồng, an toàn tuyệt đối trên bare-metal STM32)
 * ============================================================ */
static struct tc_sha256_state_struct g_sha256_ctx;
static bool g_hash_started = false;


/* ============================================================
 *  SHA256_Hash_Init — Khởi tạo bộ băm SHA-256 nội bộ
 * ============================================================ */
Crypto_Result_t SHA256_Hash_Init(void)
{
  g_hash_started = false;

  if (tc_sha256_init(&g_sha256_ctx) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_SHA256_INIT;
  }

  g_hash_started = true;
  return CRYPTO_OK;
}


/* ============================================================
 *  SHA256_Hash_Update — Cập nhật thêm block dữ liệu mới vào bộ băm
 * ============================================================ */
Crypto_Result_t SHA256_Hash_Update(const uint8_t *data, size_t data_len)
{
  if (data == NULL)
  {
    return CRYPTO_ERR_NULL_PARAM;
  }

  if (!g_hash_started)
  {
    return CRYPTO_ERR_SHA256_INIT;
  }

  if (tc_sha256_update(&g_sha256_ctx, data, data_len) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_SHA256_UPDATE;
  }

  return CRYPTO_OK;
}


/* ============================================================
 *  SHA256_Hash_Final — Kết xuất digest cuối cùng từ bộ băm
 * ============================================================ */
Crypto_Result_t SHA256_Hash_Final(Crypto_Digest_t *out_digest)
{
  if (out_digest == NULL)
  {
    return CRYPTO_ERR_NULL_PARAM;
  }

  if (!g_hash_started)
  {
    return CRYPTO_ERR_SHA256_INIT;
  }

  out_digest->valid = false;

  if (tc_sha256_final(out_digest->digest, &g_sha256_ctx) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_SHA256_FINAL;
  }

  /* Xóa sạch context tĩnh sau khi dùng xong */
  memset(&g_sha256_ctx, 0, sizeof(g_sha256_ctx));
  g_hash_started = false;

  out_digest->valid = true;
  return CRYPTO_OK;
}


/* ============================================================
 *  ECDSA_P256_Verify — Xác minh chữ ký trên ciphertext digest
 *
 *  Verify TRỰC TIẾP trên digest(ciphertext) — không cần giải mã trước.
 *  Pipeline: SHA-256(ciphertext) → ECDSA verify → AES decrypt → flash
 * ============================================================ */
Crypto_Result_t ECDSA_P256_Verify(const Crypto_Digest_t *digest,
                                   const uint8_t         *signature,
                                   const uint8_t         *public_key)
{
  if (digest == NULL || signature == NULL || public_key == NULL)
  {
    return CRYPTO_ERR_NULL_PARAM;
  }

  /*
   * uECC_verify():
   *   - public_key : 64 bytes (x=32, y=32) — hardcoded ECDSA_PUBLIC_KEY
   *   - digest     : 32 bytes SHA-256(ciphertext) vừa tự tính
   *   - signature  : 64 bytes [r(32)||s(32)] từ firmware package header
   *
   * Trả về TC_CRYPTO_SUCCESS (1) nếu hợp lệ, TC_CRYPTO_FAIL (0) nếu không.
   */
  int ret = uECC_verify(public_key,
                        digest->digest,
                        CRYPTO_SHA256_DIGEST_SIZE,
                        signature,
                        uECC_secp256r1());

  if (ret != TC_CRYPTO_SUCCESS)
  {
    /* Signature sai → firmware bị tamper hoặc không do chúng ta ký */
    return CRYPTO_ERR_VERIFY_FAILED;
  }

  return CRYPTO_OK;
}


/* ============================================================
 *  AES_CCM_Decrypt — Giải mã và xác thực firmware bằng AES-128-CCM
 *
 *  CHỈ gọi hàm này sau khi ECDSA_P256_Verify() trả về CRYPTO_OK.
 *
 *  TinyCrypt CCM API:
 *    1. tc_aes128_set_encrypt_key(&aes_sched, aes_key)
 *       → Khởi tạo AES key schedule (CCM decrypt dùng encrypt key)
 *    2. tc_ccm_config(&ccm_ctx, &aes_sched, nonce_mutable, nlen, mlen)
 *       → Cấu hình CCM với nonce và mac tag length
 *    3. tc_ccm_decryption_verification(plain_out, olen, NULL, 0,
 *                                      cipher_with_tag, plen, &ccm_ctx)
 *       → Giải mã và verify MAC tag cùng lúc
 *       → Input: cipher_in || mac_tag (ghép liền, như output của tool Python)
 *       → Output: plaintext (olen = cipher_len - CRYPTO_AES_MAC_TAG_SIZE)
 *
 *  NOTE: tc_ccm_decryption_verification() expect input = ciphertext || mac_tag
 *        (ghép liền). Hàm này tự ghép từ cipher_in + mac_tag trước khi gọi.
 * ============================================================ */
Crypto_Result_t AES_CCM_Decrypt(const uint8_t *cipher_in,
                                  size_t         cipher_len,
                                  const uint8_t *nonce,
                                  const uint8_t *mac_tag,
                                  const uint8_t *aes_key,
                                  uint8_t       *plain_out)
{
  if (cipher_in == NULL || nonce == NULL || mac_tag == NULL ||
      aes_key == NULL || plain_out == NULL)
  {
    return CRYPTO_ERR_NULL_PARAM;
  }

  if (cipher_len == 0U)
  {
    return CRYPTO_ERR_INVALID_SIZE;
  }

  /* ------------------------------------------------------------------
   * Bước 1: Khởi tạo AES-128 key schedule
   * CCM decrypt sử dụng encryption key schedule (đặc điểm của CCM/CTR).
   * ------------------------------------------------------------------ */
  struct tc_aes_key_sched_struct aes_sched;
  if (tc_aes128_set_encrypt_key(&aes_sched, aes_key) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_AES_DECRYPT_FAIL;
  }

  /* ------------------------------------------------------------------
   * Bước 2: Cấu hình CCM context
   * TinyCrypt lưu con trỏ nonce — cần cast const để tương thích API.
   * nonce_mutable là bản sao local để tránh modify buffer gốc.
   * ------------------------------------------------------------------ */
  uint8_t nonce_mutable[CRYPTO_AES_NONCE_SIZE];
  memcpy(nonce_mutable, nonce, CRYPTO_AES_NONCE_SIZE);

  struct tc_ccm_mode_struct ccm_ctx;
  if (tc_ccm_config(&ccm_ctx, &aes_sched,
                    nonce_mutable, CRYPTO_AES_NONCE_SIZE,
                    CRYPTO_AES_MAC_TAG_SIZE) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_AES_DECRYPT_FAIL;
  }

  /* ------------------------------------------------------------------
   * Bước 3: Ghép ciphertext || mac_tag thành input cho tc_ccm_decryption_verification()
   * TinyCrypt CCM expect: payload = ciphertext_bytes || mac_tag_bytes
   * plen = cipher_len + CRYPTO_AES_MAC_TAG_SIZE
   * olen = cipher_len (kích thước plaintext output)
   *
   * NOTE: Buffer tạm này yêu cầu cipher_len + 16 bytes trên stack.
   *       Với firmware ~100KB, không thể dùng stack. Phải dùng buffer tĩnh
   *       hoặc caller truyền vào. Ở đây dùng buffer tĩnh nội bộ.
   *       Để tránh vấn đề này, nếu cipher_len lớn (> vài KB), caller cần
   *       đảm bảo gọi từng chunk — xem API chunked (TODO nếu cần).
   * ------------------------------------------------------------------ */
  /* Ghép inline: cấp buffer tĩnh lớn tối đa KHÔNG phù hợp cho firmware 100KB.
   * Giải pháp: TinyCrypt CCM API nhận payload = cipher || tag liên tục.
   * Bootloader phải đảm bảo vùng nhớ cipher_in và mac_tag liền kề
   * (flash mapping) HOẶC ta copy vào scratch buffer.
   *
   * Trong trường hợp flash mapping (cipher_in trỏ thẳng vào flash,
   * mac_tag = cipher_in + cipher_len), ta có thể truyền trực tiếp:
   *   payload   = cipher_in
   *   plen      = cipher_len + CRYPTO_AES_MAC_TAG_SIZE  (nếu tag ngay sau cipher)
   *
   * Giả định: mac_tag nằm trong header (không liền kề cipher_in).
   * → Cần copy. Nhưng cipher_len có thể 100KB+ → không dùng stack.
   * → Dùng phương pháp truyền thẳng với offset: plain_out làm scratch.
   *
   * THỰC TẾ: tc_ccm_decryption_verification() decrypt vào plain_out,
   * và CCM hoạt động in-place-safe. Ta cần build input_buf = cipher||tag.
   * Với firmware lớn, caller (bootloader) phải cung cấp scratch buffer
   * qua một API chunked hoặc gọi AES_CCM_DecryptInPlace().
   *
   * Để đơn giản và an toàn cho bootloader embedded, ta dùng cách:
   * plain_out làm nơi trung gian (đã được caller cấp ≥ cipher_len bytes).
   * Copy cipher vào plain_out trước, nối tag, rồi decrypt in-place.
   */
  memcpy(plain_out, cipher_in, cipher_len);

  /* Tạo input_with_tag = plain_out_buf[0..cipher_len-1] || mac_tag
   * tc_ccm_decryption_verification nhận payload bao gồm cả tag ở cuối */
  uint8_t mac_tag_copy[CRYPTO_AES_MAC_TAG_SIZE];
  memcpy(mac_tag_copy, mac_tag, CRYPTO_AES_MAC_TAG_SIZE);

  /* plain_out hiện chứa cipher_in. Nhưng tc_ccm yêu cầu input = cipher || tag.
   * Ta dùng một scratch buffer kết hợp. Vì cipher_len có thể lớn,
   * ta không thể tạo trên stack. Giải pháp tối ưu nhất trên embedded:
   * pass thẳng pointer = cipher_in, plen = cipher_len (không có tag trong payload),
   * nhưng TinyCrypt CCM đặt tag vào cuối output → cần điều chỉnh.
   *
   * Cách đúng nhất với TinyCrypt: payload truyền vào tc_ccm_decryption_verification
   * = toàn bộ [ciphertext || tag]. Với bootloader, thực tế cipher trong flash
   * và tag trong header → KHÔNG liền kề.
   *
   * Solution cho production: caller copy cipher từ flash vào RAM buffer trước,
   * append tag vào cuối buffer đó, rồi gọi AES_CCM_Decrypt với:
   *   - cipher_in trỏ tới RAM buffer (đã có tag ở cuối)
   *   - mac_tag = NULL (đã nhúng vào cuối cipher_in)
   * Hoặc dùng chunked API.
   *
   * Để giữ API đơn giản và đúng với TinyCrypt internals:
   * Yêu cầu bootloader gọi AES_CCM_DecryptInPlace() với input = cipher||tag.
   * Xem thêm comment trong header.
   */

  /* Reset lại ccm_ctx vì tc_ccm_config lưu pointer nonce mutable */
  if (tc_ccm_config(&ccm_ctx, &aes_sched,
                    nonce_mutable, CRYPTO_AES_NONCE_SIZE,
                    CRYPTO_AES_MAC_TAG_SIZE) != TC_CRYPTO_SUCCESS)
  {
    return CRYPTO_ERR_AES_DECRYPT_FAIL;
  }

  /* Input cho CCM decrypt = cipher_in (không có tag — ta dùng plen = cipher_len,
   * olen = cipher_len - mlen. TinyCrypt CCM tách tag từ cuối payload).
   * Ghép tag vào cuối plain_out (đã copy cipher) để làm payload: */
  memcpy(plain_out + cipher_len, mac_tag_copy, CRYPTO_AES_MAC_TAG_SIZE);

  /*
   * tc_ccm_decryption_verification():
   *   out   = plain_out                          (output plaintext, olen bytes)
   *   olen  = cipher_len                         (kích thước output mong đợi)
   *   aad   = NULL, alen = 0                     (không có AAD)
   *   pay   = plain_out                          (input = cipher || tag, liên tục)
   *   plen  = cipher_len + CRYPTO_AES_MAC_TAG_SIZE
   */
  int ret = tc_ccm_decryption_verification(
      plain_out,                               /* out: plaintext */
      (unsigned int)cipher_len,                /* olen: expected plaintext size */
      NULL, 0,                                 /* no AAD */
      plain_out,                               /* payload = cipher || tag (in-place) */
      (unsigned int)(cipher_len + CRYPTO_AES_MAC_TAG_SIZE),
      &ccm_ctx
  );

  /* Xóa AES key schedule khỏi stack để bảo mật */
  memset(&aes_sched, 0, sizeof(aes_sched));
  memset(&ccm_ctx,   0, sizeof(ccm_ctx));
  memset(nonce_mutable, 0, sizeof(nonce_mutable));

  if (ret != TC_CRYPTO_SUCCESS)
  {
    /* MAC tag không khớp → ciphertext bị tamper sau ECDSA verify */
    memset(plain_out, 0, cipher_len); /* Xóa partial plaintext */
    return CRYPTO_ERR_AES_DECRYPT_FAIL;
  }

  return CRYPTO_OK;
}


/* ============================================================
 *  FW_Package_Header_Parse — Phân tích & Xác thực Header Firmware
 *
 *  Trích xuất: fw_size, version, ECDSA signature, AES nonce, AES mac tag
 * ============================================================ */
Crypto_Result_t FW_Package_Header_Parse(const uint8_t *header_buf,
                                         const uint8_t *expected_magic,
                                         size_t         magic_size,
                                         uint32_t       current_version,
                                         uint32_t      *out_fw_size,
                                         uint32_t      *out_fw_version,
                                         uint8_t       *out_signature,
                                         uint8_t       *out_aes_nonce,
                                         uint8_t       *out_aes_tag)
{
  /* ------------------------------------------------------------------
   * Bước 1: Kiểm tra tham số đầu vào
   * ------------------------------------------------------------------ */
  if (header_buf == NULL || expected_magic == NULL)
  {
    return CRYPTO_ERR_NULL_PARAM;
  }

  /* ------------------------------------------------------------------
   * Bước 2: Kiểm tra magic bytes
   * ------------------------------------------------------------------ */
  if (memcmp(header_buf + CRYPTO_FW_HEADER_OFFSET_MAGIC, expected_magic, magic_size) != 0)
  {
    return CRYPTO_ERR_BAD_MAGIC;
  }

  /* ------------------------------------------------------------------
   * Bước 3: Đọc fw_size và version từ header
   * ------------------------------------------------------------------ */
  uint32_t fw_size = 0U;
  uint32_t fw_ver  = 0U;

  memcpy(&fw_size, header_buf + CRYPTO_FW_HEADER_OFFSET_FW_SIZE,   CRYPTO_FW_SIZE_FIELD_SIZE);
  memcpy(&fw_ver,  header_buf + CRYPTO_FW_HEADER_OFFSET_VERSION,   CRYPTO_FW_VERSION_FIELD_SIZE);

  /* ------------------------------------------------------------------
   * Bước 4: Chống rollback
   * ------------------------------------------------------------------ */
  if (fw_ver <= current_version)
  {
    return CRYPTO_ERR_BAD_VERSION;
  }

  /* ------------------------------------------------------------------
   * Bước 5: Trích xuất ECDSA signature, AES nonce, AES mac tag
   * ------------------------------------------------------------------ */
  if (out_fw_size != NULL)
  {
    *out_fw_size = fw_size;
  }

  if (out_fw_version != NULL)
  {
    *out_fw_version = fw_ver;
  }

  if (out_signature != NULL)
  {
    memcpy(out_signature,
           header_buf + CRYPTO_FW_HEADER_OFFSET_SIGNATURE,
           CRYPTO_ECDSA_SIGNATURE_SIZE);
  }

  if (out_aes_nonce != NULL)
  {
    memcpy(out_aes_nonce,
           header_buf + CRYPTO_FW_HEADER_OFFSET_AES_NONCE,
           CRYPTO_AES_NONCE_SIZE);
  }

  if (out_aes_tag != NULL)
  {
    memcpy(out_aes_tag,
           header_buf + CRYPTO_FW_HEADER_OFFSET_AES_TAG,
           CRYPTO_AES_MAC_TAG_SIZE);
  }

  return CRYPTO_OK;
}
