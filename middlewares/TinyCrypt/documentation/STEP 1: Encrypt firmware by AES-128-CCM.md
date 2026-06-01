# STEP 1: Encrypt firmware bằng AES-128-CCM

## 1. Tổng quan

Đây là bước **đầu tiên** trong pipeline bảo mật firmware.  
Firmware binary được **mã hóa** bằng AES-128-CCM trước khi đưa vào gói `.enc.signed`.

**Pipeline (Encrypt-then-Hash):**
```
firmware.bin  ──[AES-128-CCM]──►  ciphertext + nonce + tag
                                        │
                           ────────────►│─── STEP 2: SHA-256(ciphertext)
                                        │
                           ────────────►│─── STEP 3: ECDSA sign(digest)
                                        │
                           ────────────►│─── STEP 4: Pack → firmware.enc.signed
```

---

## 2. AES-128-CCM là gì?

### 2.1. CCM = Counter with CBC-MAC

CCM là chế độ **AEAD** (Authenticated Encryption with Associated Data), tức là vừa:
- **Mã hóa** (Confidentiality) — dùng AES-CTR mode
- **Xác thực** (Integrity/Authentication) — dùng AES-CBC-MAC

Chuẩn: **NIST SP 800-38C**, **RFC 3610**.

### 2.2. Tại sao dùng CCM thay vì GCM?

| Tiêu chí | AES-GCM | AES-CCM (TinyCrypt) |
|----------|---------|---------------------|
| Tiêu chuẩn | NIST SP 800-38D | NIST SP 800-38C |
| AEAD | ✓ | ✓ |
| Key size | 128/256 bit | 128 bit |
| Nonce | 12 bytes | 7–13 bytes |
| Tag size | 4–16 bytes | 4–16 bytes |
| RAM footprint | ~300 bytes | ~200 bytes |
| TinyCrypt hỗ trợ | ❌ Không có | ✓ Có sẵn |

**Kết luận:** TinyCrypt chỉ cung cấp AES-128-CCM — đây là lựa chọn duy nhất phù hợp cho STM32 với thư viện này. Mức bảo mật tương đương GCM cho ứng dụng firmware update.

---

## 3. Cơ chế hoạt động bên trong CCM

CCM thực hiện **hai lượt** xử lý trên dữ liệu:

### Lượt 1 — Tính MAC tag (CBC-MAC)

```
nonce + fw_size + plaintext
        │
        ▼  Chia thành các block 16 bytes
┌─────────────────────────────────────┐
│  B0 = [Flags | Nonce | FW_Size]     │  ← block đặc biệt chứa metadata
│  B1..Bn = plaintext blocks          │  ← plaintext được chia thành block 16B
└─────────────────────────────────────┘
        │
        ▼  CBC-MAC (chuỗi AES encrypt, mỗi block XOR với output trước)
        │
  Xr[0..15]  ← State cuối cùng sau khi process hết plaintext
        │
        ▼  Encrypt state này (CTR mode, counter = 0)
        │
   MAC Tag[0..15]  ← 16 bytes authentication tag
```

### Lượt 2 — Mã hóa plaintext (CTR mode)

```
Counter block: [Flags | Nonce | Counter]
  - Counter bắt đầu từ 1 (counter 0 dùng cho MAC tag)
  - Tăng 1 mỗi block 16 bytes

plaintext[i*16 .. (i+1)*16]
        │
        XOR   AES_Encrypt(Nonce || Counter_i)
        │
ciphertext[i*16 .. (i+1)*16]
```

### Output tổng hợp

```
Python (cryptography.hazmat.primitives.ciphers.aead.AESCCM):
  encrypt() → ciphertext || mac_tag  (ghép liền)

Tool tách ra:
  ciphertext = output[:-16]   (N bytes)
  mac_tag    = output[-16:]   (16 bytes)

Cả hai được lưu riêng trong header để bootloader tái tạo lại khi decrypt.
```

---

## 4. Tham số CCM trong dự án này

| Tham số | Giá trị | Lý do |
|---------|---------|-------|
| **Key size** | 16 bytes (AES-128) | TinyCrypt chỉ hỗ trợ AES-128 |
| **Nonce size** | 13 bytes | TinyCrypt CCM dùng nonce 13 bytes (TC_CCM_NONCE_SIZE) |
| **MAC tag size** | 16 bytes | Tối đa, bảo mật nhất (128-bit authentication) |
| **AAD** | Không có | Đơn giản hóa — header được bảo vệ bởi ECDSA |
| **Nonce** | Ngẫu nhiên mỗi lần | `os.urandom(13)` — không bao giờ tái dùng |

---

## 5. Tính chất quan trọng

| Tính chất | Mô tả |
|-----------|-------|
| **Confidentiality** | Ciphertext trông hoàn toàn ngẫu nhiên — không thể đọc firmware |
| **Integrity** | MAC tag 16 bytes — nếu ciphertext bị sửa 1 bit → decrypt thất bại |
| **Authentication** | Chỉ ai có AES key mới tạo được ciphertext hợp lệ |
| **Nonce unique** | Mỗi lần encrypt nonce khác nhau → cùng plaintext → ciphertext khác nhau |
| **Length-preserving** | `len(ciphertext) == len(plaintext)` — không tăng kích thước firmware |

---

## 6. Nonce và tầm quan trọng của tính duy nhất

> [!CAUTION]
> **Tuyệt đối không bao giờ tái sử dụng cùng một nonce với cùng key.**
>
> Nếu nonce bị lặp lại, kẻ tấn công có thể XOR hai ciphertext để triệt tiêu keystream, thu được XOR của hai plaintext — đủ để phá vỡ confidentiality.

Trong tool Python:
```python
nonce = os.urandom(CRYPTO_AES_NONCE_SIZE)  # 13 bytes mỗi lần
```

Mỗi lần chạy tool → nonce khác → ciphertext khác, dù firmware y hệt.

---

## 7. Code phía Host (Python)

```python
from cryptography.hazmat.primitives.ciphers.aead import AESCCM
import os

CRYPTO_AES_KEY_SIZE     = 16   # AES-128
CRYPTO_AES_NONCE_SIZE   = 13   # CCM nonce
CRYPTO_AES_MAC_TAG_SIZE = 16   # CCM tag

aes_key = open("keys/aes_key.bin", "rb").read()  # 16 bytes
nonce   = os.urandom(CRYPTO_AES_NONCE_SIZE)       # 13 bytes ngẫu nhiên

# Tạo cipher object
aesCCM = AESCCM(aes_key, tag_length=CRYPTO_AES_MAC_TAG_SIZE)

# Encrypt: trả về ciphertext || tag (ghép liền)
cipher_with_tag = aesCCM.encrypt(nonce, fw_data, associated_data=None)

# Tách ciphertext và tag
ciphertext = cipher_with_tag[:-CRYPTO_AES_MAC_TAG_SIZE]   # N bytes
mac_tag    = cipher_with_tag[-CRYPTO_AES_MAC_TAG_SIZE:]    # 16 bytes
```

---

## 8. Code phía Bootloader STM32 (C / TinyCrypt)

```c
#include "tinycrypt/aes.h"
#include "tinycrypt/ccm_mode.h"
#include "tinycrypt/constants.h"
#include <string.h>

Crypto_Result_t AES_CCM_Decrypt(
    const uint8_t *cipher_in,   /* Ciphertext từ flash (sau header) */
    size_t         cipher_len,  /* = fw_size bytes */
    const uint8_t *nonce,       /* 13 bytes từ header[76:89] */
    const uint8_t *mac_tag,     /* 16 bytes từ header[89:105] */
    const uint8_t *aes_key,     /* AES_CCM_KEY[16] hardcoded */
    uint8_t       *plain_out)   /* Buffer >= cipher_len + 16 bytes */
{
    /* Bước 1: Khởi tạo AES-128 key schedule
     * CCM decrypt dùng ENCRYPT key schedule (đặc điểm CTR mode) */
    struct tc_aes_key_sched_struct aes_sched;
    tc_aes128_set_encrypt_key(&aes_sched, aes_key);

    /* Bước 2: Cấu hình CCM context
     * tc_ccm_config lưu pointer nonce nên cần bản sao mutable */
    uint8_t nonce_mutable[13];
    memcpy(nonce_mutable, nonce, 13);

    struct tc_ccm_mode_struct ccm_ctx;
    tc_ccm_config(&ccm_ctx, &aes_sched, nonce_mutable, 13, 16);

    /* Bước 3: Ghép cipher || tag vào plain_out làm input cho TinyCrypt
     * tc_ccm_decryption_verification() expect: payload = cipher || tag */
    memcpy(plain_out, cipher_in, cipher_len);
    memcpy(plain_out + cipher_len, mac_tag, 16);

    /* Bước 4: Decrypt + verify MAC tag đồng thời
     * Nếu tag không khớp → trả về TC_CRYPTO_FAIL → reject firmware */
    int ret = tc_ccm_decryption_verification(
        plain_out,                          /* output: plaintext */
        (unsigned int)cipher_len,           /* olen: expected plaintext size */
        NULL, 0,                            /* no AAD */
        plain_out,                          /* input: cipher || tag */
        (unsigned int)(cipher_len + 16),    /* plen = cipher + tag */
        &ccm_ctx
    );

    /* Xóa key schedule khỏi stack */
    memset(&aes_sched, 0, sizeof(aes_sched));
    memset(&ccm_ctx,   0, sizeof(ccm_ctx));

    return (ret == TC_CRYPTO_SUCCESS) ? CRYPTO_OK : CRYPTO_ERR_AES_DECRYPT_FAIL;
}
```

> [!IMPORTANT]
> **Buffer yêu cầu:** `plain_out` phải có kích thước `≥ cipher_len + 16`.  
> Lý do: Trước khi gọi `tc_ccm_decryption_verification()`, hàm ghép `cipher || mac_tag` vào `plain_out` làm scratch buffer. TinyCrypt sau đó decrypt in-place từ `plain_out` sang `plain_out`.

---

## 9. Tham khảo

- Chuẩn gốc: [NIST SP 800-38C](https://csrc.nist.gov/publications/detail/sp/800/38/c/final)
- RFC: [RFC 3610 — CCM Mode](https://www.rfc-editor.org/rfc/rfc3610)
- TinyCrypt source: `middlewares/TinyCrypt/lib/source/ccm_mode.c`
- Header: `middlewares/TinyCrypt/lib/include/tinycrypt/ccm_mode.h`
- Xem thêm: `tinycrypt_guide.md` — mục 6.4 (AES-128 CCM)
- Service C: `services/SHA256_ECDSA_P256_Encryption/src/SHA256_ECDSA_P256_Encryption.c`
