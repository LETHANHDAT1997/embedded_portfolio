# 🔐 TinyCrypt – Hướng dẫn thư viện mật mã cho Embedded

## 0. Secure Firmware Pipeline (Ứng dụng chính trong dự án)

Trong dự án STM32 này, TinyCrypt được dùng để xây dựng pipeline **Encrypt-then-Hash** bảo vệ firmware OTA:

```
[HOST — Build Server]                         [STM32 — Bootloader]
──────────────────────────────────────────    ──────────────────────────────────
STEP 1: AES-128-CCM encrypt(fw.bin)           BƯỚC 1: Header Parse + Anti-rollback
  → nonce[13] + ciphertext + mac_tag[16]      BƯỚC 2: SHA-256(ciphertext) → digest
                                               BƯỚC 3: ECDSA verify(digest, sig)  ← không cần decrypt!
STEP 2: SHA-256(ciphertext) → digest[32]      BƯỚC 4: AES-128-CCM decrypt → plaintext
STEP 3: ECDSA P-256 sign(digest)              BƯỚC 5: Flash plaintext firmware
  → signature[64]
STEP 4: Pack header(512B) + ciphertext
  → firmware.enc.signed
```

**Tài liệu chi tiết từng bước:**

| Step | File tài liệu |
|------|---------------|
| STEP 1 — AES-128-CCM Encrypt | `STEP 1: Encrypt firmware by AES-128-CCM.md` |
| STEP 2 — SHA-256(ciphertext) | `STEP 2: Hash Ciphertext by SHA-256.md` |
| STEP 3 — ECDSA P-256 Sign | `STEP 3: Sign Digest by ECDSA P-256.md` |
| Tool Python (Host) | `Tools/FirmwareSecure/SHA256_ECDSA_P256_AES_128_CCM_Encryption/README.md` |
| C Service (Bootloader) | `services/SHA256_ECDSA_P256_AES_128_CCM_Encryption/inc/SHA256_ECDSA_P256_AES_128_CCM_Encryption.h` |

---

## 1. Tổng quan

**TinyCrypt** là thư viện mật mã mã nguồn mở của Intel, thiết kế cho **thiết bị nhúng tài nguyên hạn chế**. Thư viện viết bằng C thuần, không phụ thuộc hệ điều hành, tối ưu kích thước code.

| Thông tin | Chi tiết |
|-----------|----------|
| **Tác giả** | Intel Corporation |
| **Giấy phép** | BSD 3-Clause |
| **Ngôn ngữ** | C (C11) |
| **Phụ thuộc HW** | Không – pure software |
| **Vị trí trong dự án** | `middlewares/TinyCrypt/` |
| **CMake target** | `Lib_TinyCrypt` |

## 2. Cấu trúc thư mục

```
middlewares/TinyCrypt/
├── CMakeLists.txt              ← Build config (STATIC library)
├── documentation/
│   ├── tinycrypt.rst           ← Tài liệu chính thức
│   ├── README
│   └── LICENSE
└── lib/
    ├── include/tinycrypt/      ← 16 header files
    │   ├── aes.h               ← AES-128 block cipher
    │   ├── cbc_mode.h          ← AES-CBC encryption
    │   ├── ctr_mode.h          ← AES-CTR encryption
    │   ├── ccm_mode.h          ← AES-CCM authenticated encryption
    │   ├── cmac_mode.h         ← AES-CMAC message auth
    │   ├── sha256.h            ← SHA-256 hash
    │   ├── sha512.h            ← SHA-512 hash
    │   ├── hmac.h              ← HMAC-SHA256
    │   ├── hmac_prng.h         ← HMAC-based PRNG
    │   ├── ctr_prng.h          ← CTR-based PRNG
    │   ├── ecc.h               ← ECC core (NIST P-256)
    │   ├── ecc_dh.h            ← ECDH key exchange
    │   ├── ecc_dsa.h           ← ECDSA digital signature
    │   ├── ecc_platform_specific.h
    │   ├── constants.h         ← TC_CRYPTO_SUCCESS/FAIL
    │   └── utils.h             ← _copy, _set, _compare
    └── source/                 ← 16 source files tương ứng
```

## 3. Bản đồ module và phụ thuộc

```mermaid
graph TD
    SHA256["SHA-256<br/><i>sha256.h</i>"]
    SHA512["SHA-512<br/><i>sha512.h</i>"]
    HMAC["HMAC-SHA256<br/><i>hmac.h</i>"]
    HMAC_PRNG["HMAC-PRNG<br/><i>hmac_prng.h</i>"]
    AES["AES-128<br/><i>aes.h</i>"]
    CBC["AES-CBC<br/><i>cbc_mode.h</i>"]
    CTR["AES-CTR<br/><i>ctr_mode.h</i>"]
    CCM["AES-CCM<br/><i>ccm_mode.h</i>"]
    CMAC["AES-CMAC<br/><i>cmac_mode.h</i>"]
    CTR_PRNG["CTR-PRNG<br/><i>ctr_prng.h</i>"]
    ECC["ECC Core P-256<br/><i>ecc.h</i>"]
    ECDH["EC-DH<br/><i>ecc_dh.h</i>"]
    ECDSA["EC-DSA<br/><i>ecc_dsa.h</i>"]

    HMAC --> SHA256
    HMAC_PRNG --> HMAC
    HMAC_PRNG --> SHA256
    CBC --> AES
    CTR --> AES
    CCM --> AES
    CMAC --> AES
    CTR_PRNG --> AES
    ECDH --> ECC
    ECDSA --> ECC
```

## 4. Bảng tổng hợp các module

| Module | Loại | Tiêu chuẩn | Bảo mật | Phụ thuộc |
|--------|------|-----------|---------|-----------|
| **SHA-256** | Hash | FIPS 180-4 | 128-bit collision / 256-bit pre-image | Không |
| **SHA-512** | Hash | FIPS 180-4 | 256-bit collision / 512-bit pre-image | Không |
| **HMAC-SHA256** | MAC | RFC 2104 | Phụ thuộc key length | SHA-256 |
| **HMAC-PRNG** | PRNG | SP 800-90A | 256-bit | SHA-256, HMAC |
| **AES-128** | Block cipher | FIPS 197 | 128-bit | Không |
| **AES-CBC** | Encryption | SP 800-38A | Confidentiality only | AES-128 |
| **AES-CTR** | Encryption | SP 800-38A | Confidentiality only | AES-128 |
| **AES-CCM** | AEAD | SP 800-38C | Confidentiality + Integrity | AES-128 |
| **AES-CMAC** | MAC | SP 800-38B | 64-bit collision | AES-128 |
| **CTR-PRNG** | PRNG | SP 800-90A | 128-bit | AES-128 |
| **ECC-DH** | Key exchange | RFC 6090 | 128-bit (P-256) | ECC core |
| **ECC-DSA** | Digital sign | RFC 6090 | 128-bit (P-256) | ECC core |

## 5. Quy ước chung

Tất cả hàm trả về:
- `TC_CRYPTO_SUCCESS` (1) = thành công
- `TC_CRYPTO_FAIL` (0) = thất bại

```c
#include <tinycrypt/constants.h>
// TC_CRYPTO_SUCCESS == 1
// TC_CRYPTO_FAIL    == 0
```

## 6. Ví dụ sử dụng

### 6.1. SHA-256 – Hash dữ liệu

```c
#include <tinycrypt/sha256.h>
#include <tinycrypt/constants.h>
#include <string.h>
#include <stdio.h>

void example_sha256(void)
{
    struct tc_sha256_state_struct sha_state;
    uint8_t digest[TC_SHA256_DIGEST_SIZE]; // 32 bytes

    const char *message = "Hello TinyCrypt!";

    /* Bước 1: Khởi tạo */
    if (tc_sha256_init(&sha_state) != TC_CRYPTO_SUCCESS) {
        printf("SHA256 init failed\n");
        return;
    }

    /* Bước 2: Cập nhật dữ liệu (có thể gọi nhiều lần) */
    if (tc_sha256_update(&sha_state, (const uint8_t *)message,
                         strlen(message)) != TC_CRYPTO_SUCCESS) {
        printf("SHA256 update failed\n");
        return;
    }

    /* Bước 3: Lấy kết quả hash */
    if (tc_sha256_final(digest, &sha_state) != TC_CRYPTO_SUCCESS) {
        printf("SHA256 final failed\n");
        return;
    }

    /* In kết quả */
    printf("SHA-256: ");
    for (int i = 0; i < TC_SHA256_DIGEST_SIZE; i++) {
        printf("%02x", digest[i]);
    }
    printf("\n");
}
```

> [!TIP]
> `tc_sha256_update()` có thể gọi nhiều lần liên tiếp để hash dữ liệu lớn theo từng khối nhỏ – rất hữu ích khi hash firmware image trên MCU có RAM hạn chế.

### 6.2. HMAC-SHA256 – Xác thực tin nhắn

```c
#include <tinycrypt/hmac.h>
#include <tinycrypt/constants.h>
#include <string.h>

void example_hmac(void)
{
    struct tc_hmac_state_struct hmac_state;
    uint8_t tag[TC_SHA256_DIGEST_SIZE]; // 32 bytes

    /* Key bí mật (nên >= 32 bytes cho bảo mật tốt) */
    const uint8_t key[] = "my-secret-key-for-hmac-example!!"; // 32 bytes
    const char *message = "Data to authenticate";

    /* Bước 1: Set key */
    if (tc_hmac_set_key(&hmac_state, key, sizeof(key) - 1)
        != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* Bước 2: Init (bắt đầu phiên HMAC mới) */
    if (tc_hmac_init(&hmac_state) != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* Bước 3: Update dữ liệu */
    if (tc_hmac_update(&hmac_state, message, strlen(message))
        != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* Bước 4: Lấy tag HMAC */
    if (tc_hmac_final(tag, TC_SHA256_DIGEST_SIZE, &hmac_state)
        != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* tag[] chứa 32 bytes HMAC – dùng để xác thực dữ liệu */
}
```

### 6.3. AES-128 CBC – Mã hoá / Giải mã

```c
#include <tinycrypt/aes.h>
#include <tinycrypt/cbc_mode.h>
#include <tinycrypt/constants.h>
#include <string.h>

void example_aes_cbc(void)
{
    /* Key 128-bit (16 bytes) */
    const uint8_t key[TC_AES_KEY_SIZE] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };

    /* IV ngẫu nhiên 16 bytes (phải unique mỗi lần encrypt!) */
    uint8_t iv[TC_AES_BLOCK_SIZE] = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
    };

    /* Plaintext phải là bội số của 16 bytes */
    uint8_t plaintext[32] = "Hello AES-CBC TinyCrypt!12345678";
    /* Ciphertext = IV (16) + encrypted data (32) = 48 bytes */
    uint8_t ciphertext[48];
    uint8_t decrypted[32];

    struct tc_aes_key_sched_struct sched;

    /* ══════ ENCRYPT ══════ */
    /* Set encryption key */
    tc_aes128_set_encrypt_key(&sched, key);

    /* Encrypt: output bao gồm IV + ciphertext */
    if (tc_cbc_mode_encrypt(ciphertext, sizeof(ciphertext),
                            plaintext, sizeof(plaintext),
                            iv, &sched) != TC_CRYPTO_SUCCESS) {
        return; /* Error */
    }

    /* ══════ DECRYPT ══════ */
    /* Set decryption key */
    tc_aes128_set_decrypt_key(&sched, key);

    /* Decrypt: input = IV + ciphertext (48 bytes) */
    if (tc_cbc_mode_decrypt(decrypted, sizeof(decrypted),
                            ciphertext, sizeof(ciphertext),
                            ciphertext, /* IV nằm ở đầu ciphertext */
                            &sched) != TC_CRYPTO_SUCCESS) {
        return; /* Error */
    }

    /* decrypted[] == plaintext[] */
}
```

> [!WARNING]
> - Plaintext **phải** là bội số của 16 bytes (TC_AES_BLOCK_SIZE)
> - Output buffer phải lớn hơn input 16 bytes (chứa IV)
> - CBC chỉ cung cấp **confidentiality**, KHÔNG có integrity. Dùng AES-CCM nếu cần cả hai.

### 6.4. AES-128 CCM – Mã hoá có xác thực (AEAD)

```c
#include <tinycrypt/aes.h>
#include <tinycrypt/ccm_mode.h>
#include <tinycrypt/constants.h>
#include <string.h>

#define CCM_MAC_LEN   8   /* MAC length: 4,6,8,10,12,14,16 */
#define CCM_NONCE_LEN 13  /* Nonce length */

void example_aes_ccm(void)
{
    const uint8_t key[TC_AES_KEY_SIZE] = {
        0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
        0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f
    };
    uint8_t nonce[CCM_NONCE_LEN] = {
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1a, 0x1b, 0x1c
    };

    /* Associated data (authenticated but NOT encrypted) */
    const uint8_t aad[] = "header-info";
    /* Payload (will be encrypted AND authenticated) */
    const uint8_t payload[] = "Secret payload data!";

    uint8_t ciphertext[sizeof(payload) + CCM_MAC_LEN];
    uint8_t decrypted[sizeof(payload)];

    struct tc_aes_key_sched_struct sched;
    struct tc_ccm_mode_struct ccm;

    /* Setup */
    tc_aes128_set_encrypt_key(&sched, key);
    tc_ccm_config(&ccm, &sched, nonce, CCM_NONCE_LEN, CCM_MAC_LEN);

    /* ══════ ENCRYPT + TAG ══════ */
    if (tc_ccm_generation_encryption(
            ciphertext, sizeof(ciphertext),
            aad, sizeof(aad) - 1,
            payload, sizeof(payload) - 1,
            &ccm) != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* ══════ DECRYPT + VERIFY ══════ */
    /* Re-init nonce (CCM modifies it internally) */
    tc_ccm_config(&ccm, &sched, nonce, CCM_NONCE_LEN, CCM_MAC_LEN);

    if (tc_ccm_decryption_verification(
            decrypted, sizeof(decrypted),
            aad, sizeof(aad) - 1,
            ciphertext, sizeof(ciphertext),
            &ccm) != TC_CRYPTO_SUCCESS) {
        /* MAC verification FAILED – data tampered! */
        return;
    }

    /* decrypted[] chứa dữ liệu gốc, đã xác thực */
}
```

> [!IMPORTANT]
> AES-CCM là lựa chọn **tốt nhất** cho embedded vì cung cấp cả **mã hoá + xác thực** trong một thao tác duy nhất. Nonce phải **unique** mỗi lần encrypt với cùng key.

### 6.5. AES-CMAC – Message Authentication Code

```c
#include <tinycrypt/aes.h>
#include <tinycrypt/cmac_mode.h>
#include <tinycrypt/constants.h>
#include <string.h>

void example_cmac(void)
{
    const uint8_t key[TC_AES_KEY_SIZE] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };

    const uint8_t message[] = "Data to authenticate with CMAC";
    uint8_t tag[TC_AES_BLOCK_SIZE]; /* 16 bytes */

    struct tc_aes_key_sched_struct sched;
    struct tc_cmac_struct cmac_state;

    tc_aes128_set_encrypt_key(&sched, key);

    /* Bước 1: Setup key */
    tc_cmac_setup(&cmac_state, key, &sched);

    /* Bước 2: Init phiên tính toán */
    tc_cmac_init(&cmac_state);

    /* Bước 3: Update dữ liệu (scatter-gather) */
    tc_cmac_update(&cmac_state, message, sizeof(message) - 1);

    /* Bước 4: Lấy tag */
    tc_cmac_final(tag, &cmac_state);

    /* Bước 5: Xoá state khi xong */
    tc_cmac_erase(&cmac_state);
}
```

### 6.6. HMAC-PRNG – Sinh số ngẫu nhiên

```c
#include <tinycrypt/hmac_prng.h>
#include <tinycrypt/constants.h>

void example_hmac_prng(void)
{
    struct tc_hmac_prng_struct prng;
    uint8_t random_bytes[32];

    /* Personalization string (phải non-null) */
    const uint8_t pers[] = "STM32F446-MyApp-2026";

    /* Entropy seed – phải lấy từ nguồn ngẫu nhiên thực
       (ADC noise, RNG peripheral, hoặc timer jitter) */
    const uint8_t seed[] = {
        0xab, 0xcd, 0xef, 0x01, 0x23, 0x45, 0x67, 0x89,
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10,
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
        0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00,
        /* Tối thiểu 32 bytes */
    };

    /* Bước 1: Init với personalization */
    tc_hmac_prng_init(&prng, pers, sizeof(pers) - 1);

    /* Bước 2: Seed với entropy */
    tc_hmac_prng_reseed(&prng, seed, sizeof(seed), NULL, 0);

    /* Bước 3: Generate random bytes */
    int result = tc_hmac_prng_generate(random_bytes,
                                       sizeof(random_bytes), &prng);
    if (result == TC_CRYPTO_SUCCESS) {
        /* random_bytes[] chứa 32 bytes ngẫu nhiên */
    } else if (result == TC_HMAC_PRNG_RESEED_REQ) {
        /* Cần reseed trước khi generate tiếp */
    }
}
```

### 6.7. ECC-DSA – Ký và xác minh chữ ký số

```c
#include <tinycrypt/ecc_dsa.h>
#include <tinycrypt/ecc_dh.h>
#include <tinycrypt/sha256.h>
#include <tinycrypt/constants.h>
#include <string.h>

/* Callback cung cấp số ngẫu nhiên cho ECC */
static int my_rng_function(uint8_t *dest, unsigned int size)
{
    /* TODO: Implement bằng HMAC-PRNG hoặc hardware RNG */
    /* Ở đây chỉ là placeholder */
    for (unsigned int i = 0; i < size; i++) {
        dest[i] = (uint8_t)(i ^ 0xA5);
    }
    return 1;
}

void example_ecdsa(void)
{
    uint8_t private_key[32];   /* 256-bit private key */
    uint8_t public_key[64];    /* 512-bit public key (x,y) */
    uint8_t signature[64];     /* 512-bit signature (r,s) */
    uint8_t hash[TC_SHA256_DIGEST_SIZE];

    const char *message = "Message to sign";
    uECC_Curve curve = uECC_secp256r1();

    /* Bước 0: Đăng ký RNG */
    uECC_set_rng(&my_rng_function);

    /* Bước 1: Tạo cặp key */
    if (uECC_make_key(public_key, private_key, curve)
        != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* Bước 2: Hash message */
    struct tc_sha256_state_struct sha;
    tc_sha256_init(&sha);
    tc_sha256_update(&sha, (const uint8_t *)message, strlen(message));
    tc_sha256_final(hash, &sha);

    /* Bước 3: Ký */
    if (uECC_sign(private_key, hash, sizeof(hash),
                  signature, curve) != TC_CRYPTO_SUCCESS) {
        return;
    }

    /* Bước 4: Xác minh chữ ký */
    if (uECC_verify(public_key, hash, sizeof(hash),
                    signature, curve) != TC_CRYPTO_SUCCESS) {
        /* Chữ ký KHÔNG hợp lệ! */
        return;
    }

    /* Chữ ký hợp lệ ✓ */
}
```

### 6.8. ECC-DH – Trao đổi khoá Diffie-Hellman

```c
#include <tinycrypt/ecc_dh.h>
#include <tinycrypt/constants.h>

void example_ecdh(void)
{
    uECC_Curve curve = uECC_secp256r1();

    /* Alice tạo key pair */
    uint8_t alice_priv[32], alice_pub[64];
    uECC_make_key(alice_pub, alice_priv, curve);

    /* Bob tạo key pair */
    uint8_t bob_priv[32], bob_pub[64];
    uECC_make_key(bob_pub, bob_priv, curve);

    /* Alice tính shared secret từ (alice_priv + bob_pub) */
    uint8_t alice_secret[32];
    uECC_shared_secret(bob_pub, alice_priv, alice_secret, curve);

    /* Bob tính shared secret từ (bob_priv + alice_pub) */
    uint8_t bob_secret[32];
    uECC_shared_secret(alice_pub, bob_priv, bob_secret, curve);

    /* alice_secret == bob_secret → dùng làm key cho AES */
}
```

## 7. Ứng dụng trong dự án STM32

### Cách bật TinyCrypt

Trong `build_config.cmake`:
```cmake
set(USE_TINYCRYPT ON)
```

### Kịch bản sử dụng phổ biến

| Kịch bản | Module nên dùng |
|----------|----------------|
| **Secure Firmware OTA (dự án này)** | AES-128-CCM + SHA-256 + ECC-DSA (Encrypt-then-Hash) |
| **Mã hoá dữ liệu OTA** | AES-CCM (encrypt + verify) |
| **Xác thực gói RF24L01** | HMAC-SHA256 hoặc AES-CMAC |
| **Mã hoá dữ liệu SD Card** | AES-CBC + HMAC-SHA256 |
| **Tạo session key giữa 2 node** | ECC-DH + SHA-256 (KDF) |
| **Sinh IV/nonce ngẫu nhiên** | HMAC-PRNG hoặc CTR-PRNG |

### RAM footprint ước tính

| Module | Stack (bytes) | Data (bytes) |
|--------|--------------|--------------|
| SHA-256 | ~120 | ~112 |
| HMAC | ~120 | ~240 |
| AES-128 | ~100 | ~176 |
| AES-CBC | ~120 | ~176 |
| AES-CCM | ~200 | ~200 |
| ECC (P-256) | ~700-1000 | ~600 |

> [!CAUTION]
> ECC operations (sign/verify/keygen) tốn **rất nhiều CPU cycles** trên Cortex-M4 (~1-2 giây cho một phép ký). Không nên gọi trong ISR hoặc real-time loop.

## 8. Lưu ý bảo mật quan trọng

1. **IV/Nonce phải unique**: Không bao giờ tái sử dụng IV (CBC) hoặc Nonce (CCM) với cùng key
2. **Entropy seed**: HMAC-PRNG/CTR-PRNG cần seed từ nguồn ngẫu nhiên thực (ADC noise, HW RNG)
3. **Key management**: Không hardcode key trong firmware production. Dùng OTP hoặc secure storage
4. **CBC không có integrity**: Luôn kết hợp CBC với HMAC, hoặc dùng CCM thay thế
5. **Xoá key khỏi RAM**: Gọi `memset(key, 0, sizeof(key))` sau khi sử dụng xong
6. **Constant-time compare**: Dùng `_compare()` từ `utils.h` thay vì `memcmp()` khi so sánh tag/MAC
