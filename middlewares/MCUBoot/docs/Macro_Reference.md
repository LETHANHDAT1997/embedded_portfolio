## Complete `MCUBOOT_` macro reference

### Upgrade strategy — choose exactly one

| Macro | Effect |
|---|---|
| `MCUBOOT_OVERWRITE_ONLY` | Secondary slot is copied over primary. Simplest. No rollback. |
| `MCUBOOT_OVERWRITE_ONLY_FAST` | Same as above but only erases/writes sectors that differ. Faster, same risk. |
| `MCUBOOT_SWAP_USING_SCRATCH` | Atomic sector swap using a dedicated scratch area. Supports rollback. |
| `MCUBOOT_SWAP_USING_MOVE` | Swap without scratch area (moves sectors). Supports rollback, needs extra sector. |
| `MCUBOOT_DIRECT_XIP` | Execute-in-place from either slot. No copy ever occurs. |
| `MCUBOOT_DIRECT_XIP_REVERT` | XIP with rollback support if the new image doesn't confirm itself. |
| `MCUBOOT_RAM_LOAD` | Load image into RAM and execute from there (used for external flash targets). |
| `MCUBOOT_SINGLE_APPLICATION_SLOT` | No secondary slot at all. Bootloader only validates primary, never upgrades. |

---

### Signature algorithm — choose exactly one

| Macro | Notes |
|---|---|
| `MCUBOOT_SIGN_RSA` | RSA-2048 or RSA-3072. Set `MCUBOOT_SIGN_RSA_LEN` to `2048` or `3072`. |
| `MCUBOOT_SIGN_RSA_LEN` | Integer. Used alongside `MCUBOOT_SIGN_RSA`. |
| `MCUBOOT_SIGN_EC256` | ECDSA over NIST P-256. Compact keys, recommended default. |
| `MCUBOOT_SIGN_EC384` | ECDSA over NIST P-384. |
| `MCUBOOT_SIGN_ED25519` | EdDSA over Curve25519. Fast, simple. |
| `MCUBOOT_SIGN_ED25519_NO_PSA` | Force non-PSA Ed25519 path even when PSA is available. |

---

### Hash algorithm

| Macro | Notes |
|---|---|
| `MCUBOOT_SHA256` | Use SHA-256 for image integrity (default for most configs). |
| `MCUBOOT_SHA512` | Use SHA-512 instead of SHA-256. Needed for P-384 / Ed25519 in some configs. |

---

### Image encryption

| Macro | Notes |
|---|---|
| `MCUBOOT_ENC_IMAGES` | Enable encrypted image support. Must be paired with one of the below. |
| `MCUBOOT_ENCRYPT_RSA` | KEK (key encryption key) wrapped with RSA-OAEP. |
| `MCUBOOT_ENCRYPT_EC256` | KEK wrapped with ECIES over P-256. |
| `MCUBOOT_ENCRYPT_X25519` | KEK wrapped with ECIES over X25519. |
| `MCUBOOT_AES_128` | Use AES-128-CTR for payload encryption (default). |
| `MCUBOOT_AES_256` | Use AES-256-CTR instead. |
| `MCUBOOT_SWAP_SAVE_ENCTLV` | Persist the encrypted TLV (key) in the swap status area so decryption survives a power loss mid-swap. |

---

### Crypto back-end — choose exactly one

| Macro | Notes |
|---|---|
| `MCUBOOT_USE_MBED_TLS` | Use mbedTLS for all crypto. Your port's choice when not on Zephyr. |
| `MCUBOOT_USE_TINYCRYPT` | Use TinyCrypt (lighter, subset of algorithms). |
| `MCUBOOT_USE_PSA_CRYPTO` | Use the PSA Crypto API (TF-M, Zephyr with PSA). |
| `MCUBOOT_USE_NRF_EXTERNAL_CRYPTO` | nRF-specific: use cc310 / cracen hardware crypto. |
| `MCUBOOT_BUILTIN_KEY` | Key is stored in a secure element / ITS, not compiled-in DER bytes. |
| `MCUBOOT_HW_KEY` | Public key is supplied by hardware (e.g. OTP) rather than embedded at build time. |

---

### Image validation behaviour

| Macro | Default | Notes |
|---|---|---|
| `MCUBOOT_VALIDATE_PRIMARY_SLOT` | off | Re-verify the primary slot's signature on every boot (not just after upgrade). Slower boot, higher security. |
| `MCUBOOT_VALIDATE_PRIMARY_SLOT_ONCE` | off | Verify primary slot signature once, write a flag, skip on subsequent boots. |
| `MCUBOOT_DOWNGRADE_PREVENTION` | off | Reject an upgrade image whose version is lower than the current primary. |
| `MCUBOOT_DOWNGRADE_PREVENTION_SECURITY_COUNTER` | off | Use a security counter TLV (monotonic) for anti-rollback instead of version comparison. |
| `MCUBOOT_HW_ROLLBACK_PROT` | off | Delegate anti-rollback to a hardware counter (OTP/eFuse). Implement `boot_nv_security_counter_*`. |
| `MCUBOOT_USE_TLV_ALLOW_LIST` | off | Only accept TLV entries from an explicit allowlist. Hardens against future TLV type additions. |

---

### Image count and multi-image

| Macro | Default | Notes |
|---|---|---|
| `MCUBOOT_IMAGE_NUMBER` | `1` | Number of independently updatable images. Set to `2` for dual-core (M0+/M4). |
| `MCUBOOT_BOOT_MAX_ALIGN` | `8` | Minimum write alignment of the flash in bytes. Must match your flash hardware. `4` for STM32 PSIZE_WORD, `8` for H7. |
| `MCUBOOT_MAX_IMG_SECTORS` | `128` | Maximum number of flash sectors MCUBoot will track per image slot. Increase for large/fine-grained flash. |

---

### Boot record / shared data (measured boot)

| Macro | Notes |
|---|---|
| `MCUBOOT_MEASURED_BOOT` | Record image measurements (hash, version, signer) in a shared memory region for the application to read. Requires implementing `boot_save_boot_status()`. |
| `MCUBOOT_DATA_SHARING` | Pass arbitrary data from the bootloader to the application via shared SRAM. Requires implementing `boot_save_shared_data()`. |
| `MCUBOOT_BOOT_MAX_ALIGN` | Also gates the shared data alignment. |

---

### Serial recovery (in-bootloader DFU)

| Macro | Notes |
|---|---|
| `MCUBOOT_SERIAL` | Enable the built-in serial recovery protocol (UART or USB CDC). Allows uploading a new image without OTA. |
| `MCUBOOT_SERIAL_DIRECT_IMAGE_UPLOAD` | Accept a raw binary upload directly to a slot (bypasses the normal SMP framing). |
| `MCUBOOT_SERIAL_IMG_GRP_HASH` | Include image hash in serial recovery image list response. |
| `MCUBOOT_SERIAL_IMG_GRP_IMAGE_STATE` | Enable image state management via serial. |

---

### Fault injection hardening (FIH)

| Macro | Notes |
|---|---|
| `MCUBOOT_FIH_PROFILE_OFF` | No FIH. Smallest code. Vulnerable to glitch attacks. |
| `MCUBOOT_FIH_PROFILE_LOW` | Basic double-checks on critical comparisons. |
| `MCUBOOT_FIH_PROFILE_MEDIUM` | Adds random delays and redundant execution paths. |
| `MCUBOOT_FIH_PROFILE_HIGH` | Full CFI (control flow integrity) checks. Largest overhead. |

---

### Logging

| Macro | Notes |
|---|---|
| `MCUBOOT_HAVE_LOGGING` | Set to `1` to enable the logging subsystem. Set to `0` for silent boot (saves flash). |
| `MCUBOOT_LOG_LEVEL` | One of: `MCUBOOT_LOG_LEVEL_OFF`, `_ERROR`, `_WARNING`, `_INFO`, `_DEBUG`. |
| `MCUBOOT_HAVE_ASSERT_H` | Define if your platform provides `mcuboot_config/mcuboot_assert.h` with a custom `ASSERT` macro. |
| `MCUBOOT_USE_SNPRINTF` | Set to `1` if your libc provides `snprintf`. Required for some log formatting. |

---

### Platform behaviour

| Macro | Notes |
|---|---|
| `MCUBOOT_WATCHDOG_FEED()` | Expression (macro-as-statement) called during long erase/write operations. Implement to refresh your IWDG. |
| `MCUBOOT_HAVE_LOGGING` | See above. |
| `MCUBOOT_USE_FLASH_AREA_GET_SECTORS` | Define if your `flash_area_get_sectors()` is available. Required for swap strategies. |
| `MCUBOOT_SWAP_USING_OFFSET` | Secondary slot starts at a different offset than primary. Rarely needed. |
| `MCUBOOT_BOOTSTRAP` | Allow booting from a completely empty primary slot by copying secondary directly. Useful for factory programming flows. |
| `MCUBOOT_ENCRYPT_KW` | Use AES Key Wrap (RFC 3394) instead of ECIES for key encryption. Rarely used. |

---
