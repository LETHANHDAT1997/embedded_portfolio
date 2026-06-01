# STEP 2: Hash CIPHERTEXT bằng SHA-256 (Encrypt-then-Hash)

## 1. Tổng quan

Đây là bước **thứ hai** trong pipeline bảo mật firmware.  
Sau khi firmware đã được mã hóa (STEP 1), ta tính **SHA-256 của CIPHERTEXT** — không phải plaintext.

```
firmware.bin ──[AES-128-CCM]──► ciphertext
                                     │
                          ───────────►│─── STEP 2: SHA-256(ciphertext)  ← đây
                                     ▼
                              digest[32]  ──► STEP 3: ECDSA sign
```

---

## 2. Tại sao hash CIPHERTEXT thay vì plaintext?

**Pipeline hiện tại (Encrypt-then-Hash):**

| Bước | Host | Bootloader |
|------|------|-----------|
| 1 | Encrypt fw → ciphertext | *(nhận ciphertext)* |
| 2 | SHA-256(**ciphertext**) → digest | SHA-256(**ciphertext**) → digest |
| 3 | ECDSA sign(digest) | ECDSA verify(digest) ← **không cần decrypt!** |
| 4 | Pack | AES decrypt (chỉ khi verify PASS) |

**Lợi ích:**
- **Bootloader verify chữ ký mà KHÔNG cần giải mã trước** — nhanh hơn, tiết kiệm RAM
- Firmware giả bị reject ngay ở bước 3 — AES key không bao giờ bị khai thác để decrypt firmware rác
- Bảo vệ kép: nếu ciphertext bị tamper → ECDSA verify fail; nếu tamper sau khi sign → AES tag fail

---

## 3. Cơ chế SHA-256 (giống STEP 1 cũ)

SHA-256 hoạt động theo nguyên lý **dây chuyền**: đọc dữ liệu từng khối 64 bytes, "trộn" vào **state** nội bộ, lặp lại cho đến hết.

```
ciphertext (N bytes)
│
├── chunk[0]   64 bytes ──► COMPRESS vào state[8] ──► state mới
├── chunk[1]   64 bytes ──► COMPRESS vào state[8] ──► state mới
│   ...
├── chunk[N]   64 bytes ──► COMPRESS vào state[8] ──► state mới
└── padding    (phần còn lại < 64 bytes + padding chuẩn)
                                                          │
                                                          ▼
                                                 DIGEST = 32 bytes
```

**State nội bộ TinyCrypt (32 bytes):**

```c
struct tc_sha256_state_struct {
    unsigned int  iv[8];           // 8 × uint32 = 32 bytes state
    uint64_t      bits_hashed;     // tổng bits đã xử lý
    uint8_t       leftover[64];    // buffer chunk chưa đủ 64 bytes
    size_t        leftover_offset; // vị trí hiện tại trong leftover
};
```

**Giá trị khởi tạo `iv[8]` (FIPS 180-4):**
```c
iv[0] = 0x6a09e667   iv[1] = 0xbb67ae85
iv[2] = 0x3c6ef372   iv[3] = 0xa54ff53a
iv[4] = 0x510e527f   iv[5] = 0x9b05688c
iv[6] = 0x1f83d9ab   iv[7] = 0x5be0cd19
```

---

## 4. Streaming SHA-256 — Hash theo chunk

`tc_sha256_update()` có thể gọi **nhiều lần với chunk bất kỳ kích thước** — rất quan trọng khi bootloader hash ciphertext trực tiếp từ flash mà không cần load toàn bộ vào RAM.

```
Ví dụ firmware 32,768 bytes, chunk 512 bytes:
  512 lần gọi tc_sha256_update(ptr, 512)
  Kết quả giống hệt gọi 1 lần tc_sha256_update(ptr, 32768)
```

> [!IMPORTANT]
> **Chunk size bất kỳ đều cho kết quả đúng:**  
> TinyCrypt tự động gom dữ liệu vào `leftover[64]`. Chỉ khi đủ 64 bytes mới thực hiện compress. Phần lẻ được giữ lại và nhồi tiếp ở lần gọi sau. Khi `_final()`, phần lẻ cuối cùng được padding theo chuẩn SHA-256.

---

## 5. Ví dụ sử dụng — Bootloader STM32

```c
#include "tinycrypt/sha256.h"
#include "SHA256_ECDSA_P256_Encryption.h"

/* Giả sử ciphertext đang trong flash, sau header 512 bytes */
const uint8_t *cipher_ptr = fw_package_base + CRYPTO_FW_HEADER_SIZE;
uint32_t       cipher_len = fw_size;  /* = plaintext size = ciphertext size */

/* --- Khởi tạo --- */
Crypto_Result_t res = SHA256_Hash_Init();

/* --- Hash theo từng chunk 512 bytes (đọc từ flash từng block) --- */
uint32_t offset = 0;
while (offset < cipher_len)
{
    uint32_t chunk = (cipher_len - offset > 512U) ? 512U : (cipher_len - offset);
    res = SHA256_Hash_Update(cipher_ptr + offset, chunk);
    offset += chunk;
}

/* --- Lấy digest --- */
Crypto_Digest_t digest;
res = SHA256_Hash_Final(&digest);
/* digest.digest[32] = SHA-256 của toàn bộ ciphertext */
```

---

## 6. Tính chất quan trọng của SHA-256

| Tính chất | Mô tả |
|-----------|-------|
| **Output cố định** | Luôn ra đúng 32 bytes, dù input là 1 byte hay 1 GB |
| **Một chiều** | Từ digest không thể suy ngược ra ciphertext gốc |
| **Avalanche Effect** | Thay đổi 1 bit trong ciphertext → digest thay đổi hoàn toàn |
| **Deterministic** | Cùng ciphertext → luôn ra cùng digest |
| **Collision resistance** | Cực kỳ khó tìm 2 input khác nhau có cùng digest |

---

## 7. Tham khảo

- Chuẩn gốc: [FIPS 180-4](https://csrc.nist.gov/publications/detail/fips/180/4/final)
- TinyCrypt source: `middlewares/TinyCrypt/lib/source/sha256.c`
- Header: `middlewares/TinyCrypt/lib/include/tinycrypt/sha256.h`
- Xem thêm: `tinycrypt_guide.md` — mục 6.1
- Pipeline: `STEP 1: Encrypt firmware by AES-128-CCM.md`
- Tiếp theo: `STEP 3: Sign Digest by ECDSA P-256.md`
