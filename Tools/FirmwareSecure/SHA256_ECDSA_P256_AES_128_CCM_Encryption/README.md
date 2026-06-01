# Firmware Secure Packaging Tool

**Công cụ đóng gói firmware an toàn cho STM32 Bootloader**  
Chạy trên **HOST (build server / máy lập trình viên)** — không bao giờ chạy trên thiết bị.

---

## Tổng quan kiến trúc bảo mật

Hệ thống bảo vệ firmware theo mô hình **Encrypt-then-Hash** với hai lớp bảo vệ độc lập:

| Lớp | Thuật toán | Mục đích |
|-----|-----------|---------|
| **Confidentiality** | AES-128-CCM | Mã hóa nội dung firmware — chỉ bootloader có key mới đọc được |
| **Integrity + Auth** | SHA-256 + ECDSA P-256 | Chứng minh firmware do build server ký, không bị tamper |

### Tại sao dùng Encrypt-then-Hash?

```
[Cách khác]  Hash(plaintext) → Sign → Encrypt
             Bootloader phải: decrypt → hash → verify  (chậm, tốn RAM)

[Cách dùng]  Encrypt → Hash(ciphertext) → Sign
             Bootloader có thể: hash(ciphertext) → verify  ← KHÔNG cần decrypt
             Chỉ sau khi verify PASS mới cần decrypt        ← AN TOÀN hơn
```

Lợi ích:
- **Nhanh hơn**: Bootloader verify chữ ký trực tiếp trên ciphertext đang trong flash, không cần giải mã
- **Phát hiện giả mạo sớm**: Firmware giả bị reject ngay ở ECDSA verify — không waste thời gian decrypt
- **Không leak plaintext**: Nếu ECDSA fail thì AES key không bao giờ được dùng

---

## Pipeline chi tiết

```
╔══════════════════════════════════════════════════════════════════╗
║                 HOST — sha256_ecdsa_p256_aes_128_ccm_encryption.py       ║
╠══════════════════════════════════════════════════════════════════╣
║                                                                  ║
║  firmware.bin (plaintext)                                        ║
║       │                                                          ║
║       ▼  STEP 1: AES-128-CCM encrypt                            ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  Key : aes_key.bin (16 bytes)               │                ║
║  │  Nonce: random 13 bytes (sinh mỗi lần)      │                ║
║  │  Tag : 16 bytes (CCM authentication tag)    │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  ciphertext (same size as plaintext)                    ║
║       │                                                          ║
║       ▼  STEP 2: SHA-256(ciphertext)                            ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  digest = SHA256(ciphertext)  [32 bytes]    │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  STEP 3: ECDSA P-256 sign(digest)                       ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  Key : private_key.pem                      │                ║
║  │  r   : 32 bytes                             │                ║
║  │  s   : 32 bytes                             │                ║
║  │  sig : r || s = 64 bytes                    │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  STEP 4: Pack header + ciphertext                        ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  Header 512B  +  Ciphertext N bytes         │                ║
║  │  → firmware.enc.signed                      │                ║
║  └─────────────────────────────────────────────┘                ║
╚══════════════════════════════════════════════════════════════════╝

╔══════════════════════════════════════════════════════════════════╗
║              STM32 BOOTLOADER — SHA256_ECDSA_P256_AES_128_CCM_Encryption.c  ║
╠══════════════════════════════════════════════════════════════════╣
║                                                                  ║
║  firmware.enc.signed (từ flash / OTA buffer)                    ║
║       │                                                          ║
║       ▼  BƯỚC 1: FW_Package_Header_Parse()                      ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  Verify magic "FWUP"                        │                ║
║  │  Anti-rollback: version > current           │                ║
║  │  Extract: fw_size, signature, nonce, tag    │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  BƯỚC 2: SHA256_Hash_Init/Update/Final(ciphertext)      ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  Hash ciphertext theo chunk (streaming)     │                ║
║  │  → digest[32]  (KHÔNG cần decrypt trước)    │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  BƯỚC 3: ECDSA_P256_Verify()                            ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  uECC_verify(PUBLIC_KEY, digest, signature) │                ║
║  │  FAIL → reject, không decrypt               │                ║
║  │  PASS → tiếp tục                            │                ║
║  └─────────────────────────────────────────────┘                ║
║       │                                                          ║
║       ▼  BƯỚC 4: AES_CCM_Decrypt()  [chỉ khi PASS]             ║
║  ┌─────────────────────────────────────────────┐                ║
║  │  tc_ccm_decryption_verification(...)        │                ║
║  │  → plaintext + verify MAC tag               │                ║
║  │  FAIL → reject (tamper sau ECDSA sign)      │                ║
║  │  PASS → flash plaintext                     │                ║
║  └─────────────────────────────────────────────┘                ║
╚══════════════════════════════════════════════════════════════════╝
```

---

## Cấu trúc gói `firmware.enc.signed`

```
┌──────────────────┬────────────┬──────────────┬─────────────────────────────────────────────────┐
│ Khoảng Byte      │ Kích thước │ Kiểu dữ liệu │ Mô tả                                           │
├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
│ 0   - 3          │ 4 bytes    │ char[4]      │ Magic bytes ("FWUP")                            │
│ 4   - 7          │ 4 bytes    │ uint32_t     │ Kích thước PLAINTEXT firmware (little-endian)   │
│ 8   - 11         │ 4 bytes    │ uint32_t     │ Phiên bản firmware (little-endian)              │
│ 12  - 75         │ 64 bytes   │ uint8_t[64]  │ Chữ ký ECDSA P-256 [r (32B) || s (32B)]         │
│ 76  - 87         │ 12 bytes   │ uint8_t[12]  │ AES-128-CCM Nonce                               │
│ 88  - 103        │ 16 bytes   │ uint8_t[16]  │ AES-128-CCM Authentication Tag                  │
│ 104 - 511        │ 408 bytes  │ uint8_t[408] │ Đệm dữ liệu 0xFF (để header tròn 512 bytes)     │
├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
│ 512 trở đi       │ N bytes    │ uint8_t[N]   │ Ciphertext (N = fw_size bytes)                  │
└──────────────────┴────────────┴──────────────┴─────────────────────────────────────────────────┘
```

> **Lưu ý:** `fw_size` là kích thước **plaintext**, không phải ciphertext. Tuy nhiên với AES-CCM (stream cipher mode), `len(ciphertext) == len(plaintext)` — nên cũng là kích thước ciphertext sau header.

---

## Yêu cầu cài đặt

```bash
# Linux/Ubuntu
bash ../install_deps.sh

# Hoặc cài thủ công
pip install cryptography
```

```cmd
:: Windows
..\install_deps.bat

:: Hoặc cài thủ công
pip install cryptography
```

---

## Cách sử dụng

### Bước 0: Tạo cặp khóa (chỉ làm một lần)

```bash
python3 sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey
```

Tạo ra trong thư mục `keys/`:

| File | Mô tả | Bảo mật |
|------|-------|---------|
| `private_key.pem` | ECDSA P-256 private key | **KHÔNG commit git** |
| `public_key.pem` | ECDSA P-256 public key PEM | An toàn chia sẻ |
| `public_key_raw.bin` | Public key 64 bytes raw (x\|\|y) | Hardcode vào bootloader |
| `aes_key.bin` | AES-128 symmetric key 16 bytes | **KHÔNG commit git** |

Khi chạy `--genkey`, tool in ra **C arrays** sẵn sàng paste vào bootloader:

```
--- ECDSA P-256 Key Pair ---
  // Paste đoạn này vào SHA256_ECDSA_P256_AES_128_CCM_Encryption.h:
  static const uint8_t ECDSA_PUBLIC_KEY[64U] = {
      0x5cU, 0x46U, 0xf9U, ...
  };

--- AES-128 Symmetric Key ---
  // Paste đoạn này vào SHA256_ECDSA_P256_AES_128_CCM_Encryption.h:
  static const uint8_t AES_CCM_KEY[16U] = {
      0x12U, 0x51U, 0x3cU, ...
  };
```

### Bước 1+2+3+4: Đóng gói firmware

```bash
# Build firmware trước
arm-none-eabi-objcopy -O binary firmware.elf firmware.bin

# Đóng gói với version mặc định 0x00010000
python3 sha256_ecdsa_p256_aes_128_ccm_encryption.py --firmware firmware.bin

# Đóng gói với version và output tùy chỉnh
python3 sha256_ecdsa_p256_aes_128_ccm_encryption.py \
  --firmware firmware.bin \
  --version 0x00010002 \
  --output firmware_v1.2.enc.signed \
  --key keys/private_key.pem \
  --aes-key keys/aes_key.bin
```

### Tất cả tham số

| Tham số | Mô tả | Mặc định |
|---------|-------|---------|
| `--firmware`, `-f` | File firmware.bin đầu vào | *(bắt buộc)* |
| `--output`, `-o` | File output | `firmware.enc.signed` |
| `--key`, `-k` | ECDSA private key PEM | `keys/private_key.pem` |
| `--aes-key`, `-a` | AES key binary | `keys/aes_key.bin` |
| `--version`, `-v` | Version hex | `0x00010000` |
| `--genkey` | Tạo cặp khóa mới | — |
| `--keydir` | Thư mục lưu key | `keys/` |

---

## Output mẫu

```
============================================================
  Firmware Secure Packaging Tool
  AES-128-CCM + SHA-256 + ECDSA P-256
  (Host/Build Server — keys chỉ ở đây, KHÔNG trên STM32)
============================================================

  Firmware   : firmware.bin  (32,768 bytes plaintext)
  ECDSA key  : keys/private_key.pem
  AES key    : keys/aes_key.bin
  Version    : 0x00010001
  Output     : firmware.enc.signed

============================================================
  STEP 1: Mã hóa firmware bằng AES-128-CCM
============================================================
  Input    : 32,768 bytes plaintext
  Nonce    : ff9a575b891b7e48ff8ade4ea4  (13 bytes)
  MAC Tag  : e34432b9677e451570662f73313194f7  (16 bytes)
  Cipher   : 491ab749e26b5199...  (32,768 bytes)

============================================================
  STEP 2: Hash ciphertext bằng SHA-256
============================================================
  Input  : 32,768 bytes ciphertext
  Chunks : 512 × 64B + 0 bytes còn lại (→ padding)
  Digest : eebb1110...
  Size   : 32 bytes ✓

============================================================
  STEP 3: Ký digest bằng ECDSA P-256
============================================================
  r (32 bytes) : 52b7e601...
  s (32 bytes) : 69109a2f...
  Sig size     : 64 bytes ✓

============================================================
  STEP 4: Đóng gói firmware.enc.signed
============================================================
  Header raw   : 105 bytes
  Header padded: 512 bytes (align 0x200 ✓)
    fw_size    : 32,768 bytes (plaintext)
    version    : 0x00010001
  Ciphertext   : 32,768 bytes
  Total package: 33,280 bytes (512 + 32,768)
```

---

## Quan hệ với C Service (Bootloader STM32)

```
[Tool Python — Host]              [C Service — STM32 Bootloader]
────────────────────              ───────────────────────────────
STEP 1: AES-128-CCM encrypt       BƯỚC 4: AES_CCM_Decrypt()
  AESCCM(key).encrypt(fw)           tc_ccm_decryption_verification()

STEP 2: SHA-256(ciphertext)       BƯỚC 2: SHA256_Hash_Init/Update/Final()
  hashlib.sha256(ciphertext)        tc_sha256_init/update/final()

STEP 3: ECDSA.sign(digest)        BƯỚC 3: ECDSA_P256_Verify()
  private_key.sign(digest)          uECC_verify(PUBLIC_KEY, digest, sig)

STEP 4: Pack header               BƯỚC 1: FW_Package_Header_Parse()
  struct.pack(HEADER_FORMAT)        memcpy() theo từng OFFSET_* define
```

**Đảm bảo đồng bộ:** Mọi hằng số `CRYPTO_FW_HEADER_OFFSET_*` và `CRYPTO_*_SIZE` trong Python tool phải khớp 1:1 với `SHA256_ECDSA_P256_AES_128_CCM_Encryption.h` trong C service.

---

## Bảo mật

### Quản lý key

| Key | Đặt ở đâu | Mức độ bảo mật |
|-----|-----------|--------------|
| `private_key.pem` | Chỉ build server | Bí mật tuyệt đối |
| `aes_key.bin` | Chỉ build server | Bí mật tuyệt đối |
| `ECDSA_PUBLIC_KEY` | Hardcode vào bootloader | An toàn |
| `AES_CCM_KEY` | Hardcode vào bootloader (read-protect) | Cần bảo vệ HW |

### .gitignore khuyến nghị

```gitignore
# Firmware Secure Keys — KHÔNG BAO GIỜ commit
Tools/FirmwareSecure/SHA256_ECDSA_P256_AES_128_CCM_Encryption/keys/private_key.pem
Tools/FirmwareSecure/SHA256_ECDSA_P256_AES_128_CCM_Encryption/keys/aes_key.bin
```

### Các điểm bảo mật quan trọng

1. **Nonce CCM** được sinh ngẫu nhiên mỗi lần encrypt — không bao giờ tái sử dụng
2. **RFC 6979** — Python dùng deterministic k cho ECDSA, loại bỏ rủi ro RNG yếu
3. **AES_CCM_KEY trong bootloader** — nên kích hoạt STM32 Read Protection (RDP Level 2) để ngăn đọc flash
4. Bootloader chỉ có `PUBLIC_KEY` và `AES_CCM_KEY` — không có `private_key`, không thể ký firmware giả

---

## File trong thư mục này

```
SHA256_ECDSA_P256_AES_128_CCM_Encryption/
├── sha256_ecdsa_p256_aes_128_ccm_encryption.py   ← Tool chính
├── README.md                          ← Tài liệu này
└── keys/                              ← Sinh bởi --genkey (KHÔNG commit)
    ├── private_key.pem
    ├── public_key.pem
    ├── public_key_raw.bin
    └── aes_key.bin
```
