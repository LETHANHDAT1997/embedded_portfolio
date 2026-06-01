# MCUBoot STM32 Porting Driver
### HAL + mbedTLS back-end for STM32F4/F7/L4/H7

---

## Overview

This repository provides a complete, production-grade porting layer for
[MCUBoot](https://github.com/mcu-tools/mcuboot) targeting STM32 microcontrollers,
using the STM32 HAL flash driver and mbedTLS for cryptographic verification.

### What MCUBoot does

MCUBoot is a secure bootloader for Cortex-M devices. On every boot it:

1. Reads the image header from the **primary slot** in internal flash.
2. Verifies the SHA-256 hash of the image payload.
3. Verifies the **ECDSA-P256 signature** using the embedded public key.
4. If a new image is pending in the **secondary slot** (OTA candidate):
   - Copies it over the primary slot *(OVERWRITE_ONLY mode)*.
   - Or performs an atomic sector swap *(SWAP_USING_MOVE mode)*.
5. Jumps to the verified application.

### What this port provides

| File | Purpose |
|---|---|
| `src/flash_map_backend.c` | Flash read/write/erase via STM32 HAL |
| `src/crypto_backend.c` | ECDSA-P256 verification via mbedTLS |
| `src/os_abstraction.c` | Logging, static heap, assertions, watchdog |
| `src/boot_main.c` | Entry point, peripheral init, application jump |
| `include/flash_layout.h` | Physical slot addresses & sizes |
| `include/mcuboot_config/mcuboot_config.h` | MCUBoot compile-time knobs |
| `include/mbedtls_config.h` | Trimmed mbedTLS config (< 60 KB flash) |
| `STM32F407_BOOT.ld` | Bootloader linker script |
| `CMakeLists.txt` | Build system |

---

## Flash Layout (STM32F407, 1 MB)

```
0x08000000 ┌─────────────────────────┐
           │  Bootloader  (64 KB)    │  ← sectors 0-3 (4 × 16 KB)
0x08010000 ├─────────────────────────┤
           │  Unused / padding (64K) │  ← sector 4 (64 KB)
0x08020000 ├─────────────────────────┤
           │  Primary slot  (256 KB) │  ← sectors 5-6, application runs here
0x08060000 ├─────────────────────────┤
           │  Secondary slot (256KB) │  ← sectors 7-8, OTA staging area
0x080A0000 ├─────────────────────────┤
           │  Scratch area  (128 KB) │  ← sector 9, used by SWAP strategy
0x080C0000 ├─────────────────────────┤
           │  Free                   │
0x08100000 └─────────────────────────┘
```

Adjust `include/flash_layout.h` and the sector table in
`src/flash_map_backend.c` for your device.

---

## Prerequisites

### Host tools

```bash
# ARM GCC toolchain
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi

# CMake ≥ 3.20
sudo apt install cmake ninja-build

# MCUBoot imgtool (for signing application images)
pip install imgtool

# OpenOCD (for flashing)
sudo apt install openocd
```

### Third-party sources (clone once)

```bash
mkdir third_party && cd third_party

# MCUBoot
git clone https://github.com/mcu-tools/mcuboot.git

# mbedTLS (use the version MCUBoot lists in its requirements)
git clone --branch v3.4.0 https://github.com/Mbed-TLS/mbedtls.git

# STM32CubeF4 HAL (or F7/L4/H7 as appropriate)
git clone https://github.com/STMicroelectronics/STM32CubeF4.git
```

---

## Quick Start

### 1. Generate the signing key pair (offline, once)

```bash
# Private key – keep secret, never goes on the device
openssl ecparam -name prime256v1 -genkey -noout -out keys/priv.pem

# Public key – embedded in the bootloader firmware
openssl ec -in keys/priv.pem -pubout -outform DER | \
    python3 -c "
import sys
d = sys.stdin.buffer.read()
print(','.join(f'0x{b:02x}' for b in d))
"
```

Paste the output bytes into the `BOOT_PUBLIC_KEY_DER[]` array in
`src/crypto_backend.c`.

### 2. Configure flash layout

Edit `include/flash_layout.h` to match your STM32 variant's sector map.
Then update the `s_flash_sectors[]` table in `src/flash_map_backend.c`
with the matching `FLASH_SECTOR_*` constants.

### 3. Build the bootloader

```bash
cmake -B build -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DMCUBOOT_ROOT=third_party/mcuboot \
    -DMBEDTLS_ROOT=third_party/mbedtls \
    -DSTM32_HAL_ROOT=third_party/STM32CubeF4 \
    -DSTM32_FAMILY=STM32F4xx \
    -DSTM32_DEVICE=STM32F407xx

cmake --build build
```

Output: `build/mcuboot.bin`, `build/mcuboot.hex`, `build/mcuboot.map`

### 4. Sign your application image

```bash
imgtool sign \
    --key         keys/priv.pem \
    --header-size 32 \
    --align       4 \
    --version     1.0.0 \
    --slot-size   0x40000 \
    app.bin \
    app_signed.bin
```

The `--header-size` must match `IMAGE_HEADER_SIZE` in your application's
linker script (see §Application Linker Script below).

### 5. Flash bootloader + application

```bash
# Flash the bootloader to sector 0
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
    -c "program build/mcuboot.bin 0x08000000 verify reset exit"

# Flash the signed application to the primary slot
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
    -c "program app_signed.bin 0x08020000 verify reset exit"
```

---

## Application Linker Script

Your application must be linked to start at the **primary slot base + header size**:

```ld
/* In your application's .ld file */
MEMORY
{
  /* Skip the 32-byte MCUBoot image header */
  FLASH (rx) : ORIGIN = 0x08020000 + 32, LENGTH = 256K - 32
  RAM  (xrw) : ORIGIN = 0x20000000,      LENGTH = 128K
}
```

And the vector table must be relocated at runtime:

```c
/* In your application's SystemInit() or early startup */
SCB->VTOR = 0x08020000 + 32;   /* primary slot base + header */
```

---

## Adapting to Other STM32 Families

### STM32L4 / G4 (uniform pages)

- All pages are the same size (typically 2 KB or 4 KB).
- Replace `FLASH_SECTOR_*` constants with page numbers.
- Change `FLASH_TYPEERASE_SECTORS` → `FLASH_TYPEERASE_PAGES`.
- Change `FLASH_TYPEPROGRAM_WORD` → `FLASH_TYPEPROGRAM_DOUBLEWORD`.
- Change `FLASH_VOLTAGE_RANGE_3` → remove (L4 HAL uses BANK instead).

### STM32H7 (dual-bank, 256-bit write granularity)

- `FLASH_TYPEPROGRAM_FLASHWORD` writes 32 bytes at a time.
- Set `FLASH_WRITE_ALIGN 32` in `flash_layout.h`.
- Use `FLASH_BANK_1` / `FLASH_BANK_2` explicitly.
- Enable the ART Accelerator and instruction cache after the jump.

### STM32F1 / F2

- No `FLASH_VOLTAGE_RANGE` parameter in the erase config.
- Write granularity is 2 bytes (`FLASH_TYPEPROGRAM_HALFWORD`).

---

## Security Considerations

| Topic | Recommendation |
|---|---|
| Public key storage | Compile into read-only flash; consider write-protecting bootloader sectors via `FLASH_OBR` option bytes. |
| Option bytes | Enable Read Protection Level 1 (`RDP = 0xBB`) to prevent JTAG readback of flash. |
| IWDG | Enable the independent watchdog before calling `boot_main()`; feed it via `mcuboot_watchdog_feed()`. |
| FIH | Set `MCUBOOT_FIH_PROFILE_MEDIUM` or `HIGH` for laser/voltage-glitch resistance. |
| Key generation | Generate signing keys on an HSM or air-gapped machine; rotate per product batch. |
| Entropy | For devices that need RNG (encryption, ECDH), wire `mbedtls_hardware_poll()` to the STM32 TRNG (`RNG_TypeDef`). |

---

## Troubleshooting

**`boot_go()` returns `FIH_FAILURE`**
- Verify the image was signed with the matching private key.
- Check that `--slot-size` in imgtool matches `MCUBOOT_FLASH_AREA_IMAGE_PRIMARY_SIZE`.
- Check that `--header-size` matches the value in `loader.c` (`IMAGE_HEADER_SIZE`).
- Enable `MCUBOOT_LOG_LEVEL_DBG` and inspect the UART output.

**Flash erase fails (`HAL_ERROR`)**
- Ensure the sector is not write-protected (check `FLASH_SR` and option bytes).
- Call `HAL_FLASH_Unlock()` before any erase/write (done inside `flash_area_erase()`).

**Application does not start after jump**
- Check that `SCB->VTOR` is set correctly in the application.
- Verify the application stack pointer (word 0 of the vector table) falls within valid RAM.
- Confirm all HAL peripherals are de-initialised before the jump.

**mbedTLS `pk_parse_public_key` fails**
- The `BOOT_PUBLIC_KEY_DER[]` placeholder bytes are invalid – replace with your real key.
- Verify the DER encoding is a `SubjectPublicKeyInfo` (starts `0x30 0x59` for P-256).
