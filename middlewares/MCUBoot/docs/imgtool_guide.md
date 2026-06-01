# Hướng Dẫn Sử Dụng `imgtool.py` Cho MCUBoot STM32F446

## Tóm Tắt Cấu Hình Hiện Tại

Từ `mcuboot_config.h` và `flash_layout.h` của bạn:

| Cấu hình | Giá trị |
|---|---|
| **Upgrade strategy** | `MCUBOOT_SWAP_USING_SCRATCH` |
| **Signature** | `MCUBOOT_SIGN_EC256` (ECDSA-P256) |
| **Encryption** | Không bật (`MCUBOOT_ENC_IMAGES` commented) |
| **Image number** | 1 (single image) |
| **Max align** | 8 |
| **Slot size** | 128 KB (`0x20000`) |
| **Header size** | 32 bytes (mặc định MCUBoot `IMAGE_HEADER_SIZE`) |
| **Write align** | 4 (`FLASH_WRITE_ALIGN`) |
| **Erased value** | `0xFF` |

---

## Bước 1: Cài đặt dependencies

```bash
pip install -r D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\requirements.txt
```

Hoặc cài từng package:
```bash
pip install cryptography intelhex click cbor2 setuptools pyyaml
```

---

## Bước 2: Tạo cặp khoá ECDSA-P256

```bash
python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py keygen ^
    -t ecdsa-p256 ^
    -k signing_key.pem
```

> [!CAUTION]
> File `signing_key.pem` chứa **private key**. KHÔNG được commit vào git!
> Thêm `signing_key.pem` vào `.gitignore` ngay.

---

## Bước 3: Xuất public key dạng C array

```bash
python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py getpub ^
    -k signing_key.pem ^
    -e lang-c
```

Kết quả sẽ in ra một mảng C như sau:
```c
const unsigned char ecdsa_pub_key[] = {
    0x04, 0x...  /* 65 bytes for P-256 uncompressed public key */
};
const unsigned int ecdsa_pub_key_len = 65;
```

Bạn cần copy mảng này vào file source code của bootloader (ví dụ `crypto_backend.c` hoặc tạo file `signing_keys.c`) để MCUBoot dùng để xác thực chữ ký khi boot.

---

## Bước 4: Ký firmware ứng dụng (Application)

### Lệnh ký cơ bản (chế độ test swap):

```bash
python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py sign 
    -k signing_key.pem 
    --align 4 
    -v 1.0.0+0 
    -H 0x20 
    --pad-header 
    -S 0x20000 
    --pad 
    --confirm
    -R 0xff 
    --max-align 8 
    D:\R_And_D\STM32_Project_Structure\build\MyCProject.bin 
    D:\R_And_D\STM32_Project_Structure\build\app_signed.bin
```

### Giải thích từng tham số:

| Tham số | Giá trị | Ánh xạ từ |
|---|---|---|
| `-k signing_key.pem` | Private key để ký | `MCUBOOT_SIGN_EC256` → dùng ECDSA-P256 |
| `--align 4` | Flash write alignment | `FLASH_WRITE_ALIGN = 4U` |
| `-v 1.0.0+0` | Firmware version (major.minor.rev+build) | Bạn tự đặt |
| `-H 0x20` | Header size = 32 bytes | MCUBoot `IMAGE_HEADER_SIZE` = 32 |
| `--pad-header` | Chèn 32 bytes zero vào đầu binary | Vì GCC compiler không để chừa header |
| `-S 0x20000` | Slot size = 128 KB | `MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE` |
| `--pad` | Pad binary đến đúng slot size | Cần cho `SWAP_USING_SCRATCH` (để có trailer) |
| `--confirm` | "Chốt" luôn firmware này là bản chuẩn ngay từ lúc build | Cần cho Firmware nạp lần đầu tiên thẳng vào Slot, tránh lỗi PGSERR (Programming Sequence Error) khi ghi flash cho stm32 |
| `-R 0xff` | Giá trị flash đã xoá | `FLASH_ERASED_VAL = 0xFF` |
| `--max-align 8` | Max alignment cho swap trailer | `MCUBOOT_BOOT_MAX_ALIGN = 8` |

> [!IMPORTANT]
> **`--pad`** là **bắt buộc** cho chế độ `SWAP_USING_SCRATCH`. Nếu không có flag này,
> MCUBoot sẽ không tìm thấy swap trailer và từ chối nâng cấp firmware.

---

## Bước 5: Xác thực image đã ký

```bash
python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py verify ^
    -k signing_key.pem ^
    D:\R_And_D\STM32_Project_Structure\build\app_signed.bin
```

Kết quả mong đợi:
```
Image was correctly validated
Image version: 1.0.0+0
Image digest: abcdef...
```

---

## Bước 6: Xem thông tin image

```bash
python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py dumpinfo ^
    D:\R_And_D\STM32_Project_Structure\build\app_signed.bin
```

---

## Quy trình nạp firmware

### Flash lần đầu (Development):
```
┌─────────────────────────────────────────────────────────┐
│ 0x08000000  Bootloader (MyCProject.bin)    → Nạp bằng   │
│                                              ST-Link    │
│ 0x08020000  Primary slot (app_signed.bin)  → Nạp bằng   │
│                                              ST-Link    │
│ 0x08040000  Secondary slot (trống)                      │
│ 0x08060000  Scratch area   (trống)                      │
└─────────────────────────────────────────────────────────┘
```

- **Bootloader** nạp vào địa chỉ `0x08000000`
- **Application đã ký** nạp vào địa chỉ `0x08020000` (Primary slot)

### Nâng cấp OTA:
1. Ghi `app_signed_v2.bin` (version mới) vào **Secondary slot** (`0x08040000`)
2. Đánh dấu **test swap** (hoặc confirm)
3. Reset MCU → Bootloader sẽ swap Primary ↔ Secondary qua Scratch

---

## Production: Image đã xác nhận (Confirmed)

Khi muốn nạp image đã được xác nhận (không cần revert):

```bash
python ...imgtool.py sign ^
    -k signing_key.pem ^
    --align 4 ^
    -v 1.0.0+0 ^
    -H 0x20 ^
    --pad-header ^
    -S 0x20000 ^
    --pad ^
    --confirm ^
    -R 0xff ^
    --max-align 8 ^
    MyCProject.bin ^
    app_signed_confirmed.bin
```

> [!NOTE]
> `--confirm` tự động bật `--pad` và đánh dấu image là "confirmed" trong trailer.
> MCUBoot sẽ không rollback image này.

---

## Tích hợp vào Build System (batch script)

Bạn có thể thêm vào cuối file `Build_and_Run.bat`:

```batch
@echo off
set IMGTOOL=python D:\R_And_D\STM32_Project_Structure\middlewares\MCUBoot\scripts\imgtool.py
set KEY=D:\R_And_D\STM32_Project_Structure\signing_key.pem
set BUILD_DIR=D:\R_And_D\STM32_Project_Structure\build
set SLOT_SIZE=0x20000
set HEADER_SIZE=0x20

echo === Signing application image ===
%IMGTOOL% sign ^
    -k %KEY% ^
    --align 4 ^
    -v 1.0.0+0 ^
    -H %HEADER_SIZE% ^
    --pad-header ^
    -S %SLOT_SIZE% ^
    --pad ^
    -R 0xff ^
    --max-align 8 ^
    %BUILD_DIR%\MyCProject.bin ^
    %BUILD_DIR%\app_signed.bin

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Image signing failed!
    exit /b 1
)

echo === Verifying signed image ===
%IMGTOOL% verify -k %KEY% %BUILD_DIR%\app_signed.bin

echo === Done! ===
```
