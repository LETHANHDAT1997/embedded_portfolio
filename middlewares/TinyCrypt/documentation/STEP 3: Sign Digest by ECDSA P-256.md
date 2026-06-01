# STEP 3: Ký Digest bằng ECDSA P-256

## 1. Tổng quan

Đây là bước **thứ ba** trong pipeline bảo mật firmware.  
Sau khi có `digest[32]` từ SHA-256(ciphertext), ta **ký số** digest bằng ECDSA P-256.

```
ciphertext ──[SHA-256]──► digest[32]
                                │
                     ───────────►│─── STEP 3: ECDSA P-256 sign  ← đây
                                 ▼
                           signature[64]  ──► STEP 4: Pack vào header
```

---

## 2. Mục đích của ECDSA trong pipeline này

Bootloader nhận được một gói firmware mã hóa. Nó cần trả lời câu hỏi:

> *"Gói này có phải do chính tay build server (của chúng ta) tạo ra không, hay do kẻ nào đó giả mạo?"*

Không có kết nối internet. Không có server để hỏi. Bootloader chỉ có:
- `ECDSA_PUBLIC_KEY` hardcoded (64 bytes) trong flash
- Chữ ký `signature` trong header gói firmware

**ECDSA verify giải quyết bài toán này** — xác thực nguồn gốc firmware mà không cần kết nối, không cần private key trên thiết bị.

Trong pipeline **Encrypt-then-Hash**:
- Chữ ký được tính trên **digest của ciphertext**
- Bootloader verify **không cần decrypt** — rất nhanh, an toàn

---

## 3. ECDSA P-256 là gì?

**Elliptic Curve Digital Signature Algorithm** trên đường cong **NIST P-256** (secp256r1).

- Thuật toán mã hóa **bất đối xứng** (Asymmetric Cryptography)
- Chuyên dùng cho **ký số** (Digital Signature) — không phải mã hóa/giải mã dữ liệu
- Bảo mật 128-bit (tương đương RSA 3072-bit) với key size nhỏ hơn nhiều

### Hai thành phần key

| Key | Kích thước | Nơi lưu | Công dụng |
|-----|-----------|---------|-----------|
| **Private key** | 32 bytes | Build server | Ký firmware |
| **Public key** | 64 bytes (x\|\|y) | Bootloader flash | Verify chữ ký |

---

## 4. Cơ chế ký số ECDSA (phía Host)

```
digest[32]  +  private_key[32]
      │               │
      ▼               ▼
  1. Sinh k ngẫu nhiên (RFC 6979: deterministic từ private_key + digest)
  2. R = k × G  (phép nhân điểm trên đường cong P-256)
  3. r = R.x mod n  (lấy tọa độ x của R)
  4. s = k⁻¹ × (digest + r × private_key) mod n
  5. signature = r[32] || s[32]  = 64 bytes
```

**Lưu ý về k (RFC 6979 — Deterministic ECDSA):**
- Thư viện Python (`cryptography`) sử dụng RFC 6979 — k được sinh deterministically từ `private_key + digest`
- Loại bỏ rủi ro RNG yếu — nếu k bị lặp với cùng private_key, attacker có thể tính ngược ra private_key
- Cùng firmware → cùng digest → cùng signature (deterministic) — tiện để test/reproduce

---

## 5. Cơ chế verify (phía Bootloader STM32)

```
digest[32]  +  signature[64]  +  public_key[64]
      │              │                  │
      ▼              ▼                  ▼
  1. Tách r = signature[0:32], s = signature[32:64]
  2. u1 = s⁻¹ × digest mod n
  3. u2 = s⁻¹ × r mod n
  4. R' = u1 × G + u2 × public_key  (phép cộng/nhân điểm)
  5. Kiểm tra: R'.x == r?
     - YES → signature hợp lệ ✓
     - NO  → firmware bị giả mạo ✗
```

**Bootloader chỉ cần public_key** — không bao giờ có private_key trên thiết bị.

---

## 6. Code phía Host (Python)

```python
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature, Prehashed
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.backends import default_backend

# Load private key
private_key = serialization.load_pem_private_key(
    open("keys/private_key.pem", "rb").read(),
    password=None,
    backend=default_backend()
)

# Ký digest (đã tính từ STEP 2)
# Dùng Prehashed vì ta đã tự tính SHA-256 — không muốn thư viện hash lại
der_signature = private_key.sign(
    digest,                               # 32 bytes digest của ciphertext
    ec.ECDSA(Prehashed(hashes.SHA256()))
)

# Chuyển DER format sang raw [r || s] = 64 bytes
r, s = decode_dss_signature(der_signature)
r_bytes = r.to_bytes(32, byteorder='big')
s_bytes = s.to_bytes(32, byteorder='big')
signature = r_bytes + s_bytes  # 64 bytes
```

---

## 7. Code phía Bootloader STM32 (C / TinyCrypt)

```c
#include "tinycrypt/ecc_dsa.h"
#include "tinycrypt/constants.h"

/* ECDSA_PUBLIC_KEY — 64 bytes (x[32] || y[32]) hardcoded từ public_key_raw.bin
 * Tạo bằng: python sha256_ecdsa_p256_encryption.py --genkey */
static const uint8_t ECDSA_PUBLIC_KEY[64U] = {
    /* Paste C array từ output của --genkey */
    0x5c, 0x46, 0xf9, ...
};

Crypto_Result_t ECDSA_P256_Verify(
    const Crypto_Digest_t *digest,    /* SHA-256(ciphertext) từ STEP 2 */
    const uint8_t         *signature, /* 64 bytes từ header[12:76] */
    const uint8_t         *public_key /* ECDSA_PUBLIC_KEY[64] */
)
{
    /*
     * uECC_verify():
     *   public_key : 64 bytes (x=32, y=32) — hardcoded
     *   digest     : 32 bytes SHA-256(ciphertext)
     *   signature  : 64 bytes (r=32, s=32) từ header
     *
     * Return: TC_CRYPTO_SUCCESS (1) nếu hợp lệ
     *         TC_CRYPTO_FAIL    (0) nếu không
     */
    int ret = uECC_verify(
        public_key,
        digest->digest,
        CRYPTO_SHA256_DIGEST_SIZE,   /* 32 */
        signature,
        uECC_secp256r1()
    );

    return (ret == TC_CRYPTO_SUCCESS) ? CRYPTO_OK : CRYPTO_ERR_VERIFY_FAILED;
}
```

---

## 8. Thứ tự thực hiện trên Bootloader

```c
/* 1. Parse header */
FW_Package_Header_Parse(header, "FWUP", 4, current_version,
    &fw_size, &fw_version, extracted_sig, extracted_nonce, extracted_tag);

/* 2. SHA-256(ciphertext) — streaming, chunk 512 bytes */
SHA256_Hash_Init();
SHA256_Hash_Update(ciphertext_ptr, fw_size);
SHA256_Hash_Final(&digest);

/* 3. ECDSA verify — KHÔNG cần decrypt */
res = ECDSA_P256_Verify(&digest, extracted_sig, ECDSA_PUBLIC_KEY);
if (res != CRYPTO_OK) {
    /* REJECT — firmware giả mạo */
    return;
}

/* 4. AES-128-CCM decrypt — CHỈ KHI verify PASS */
AES_CCM_Decrypt(ciphertext_ptr, fw_size,
    extracted_nonce, extracted_tag,
    AES_CCM_KEY, plaintext_buf);

/* 5. Flash plaintext */
```

---

## 9. Lưu ý bảo mật

1. **Private key** chỉ tồn tại trên build server — không bao giờ đưa vào firmware hay commit lên git
2. **Public key** hardcode 64 bytes vào bootloader — an toàn, không thể ký ngược từ public key
3. **RFC 6979** — Deterministic k loại bỏ rủi ro RNG yếu trên build server
4. Bootloader **không bao giờ gọi** `uECC_sign()` — chỉ `uECC_verify()`
5. **uECC_verify() tốn nhiều cycle** (~1-2 giây trên Cortex-M4) — chấp nhận được khi chỉ verify một lần lúc boot

---

## 10. Tham khảo

- Chuẩn gốc: [NIST FIPS 186-4 — ECDSA](https://csrc.nist.gov/publications/detail/fips/186/4/final)
- RFC 6979 — Deterministic ECDSA: [tools.ietf.org/rfc/rfc6979](https://tools.ietf.org/html/rfc6979)
- TinyCrypt source: `middlewares/TinyCrypt/lib/source/ecc_dsa.c`
- Header: `middlewares/TinyCrypt/lib/include/tinycrypt/ecc_dsa.h`
- Xem thêm: `tinycrypt_guide.md` — mục 6.7
- Pipeline trước: `STEP 2: Hash Ciphertext by SHA-256.md`
