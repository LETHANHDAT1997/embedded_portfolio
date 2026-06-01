#!/usr/bin/env python3
"""
sha256_ecdsa_p256_aes_128_ccm_encryption.py — Firmware Secure Packaging Tool (Host / Build Server)
========================================================================================
Chạy trên HOST (Linux/Mac/Windows), KHÔNG phải trên STM32.

# Pipeline (Encrypt-then-Hash):
#   STEP 1 : AES-128-CCM encrypt firmware.bin
#              → nonce (12 bytes) + ciphertext + mac_tag (16 bytes)
#   STEP 2 : SHA-256(ciphertext)                → digest (32 bytes)
#   STEP 3 : ECDSA P-256 sign(digest)           → signature (64 bytes)
#   STEP 4 : Đóng gói header + ciphertext       → firmware.enc.signed
# 
# Lý do Encrypt-then-Hash:
#   Bootloader verify chữ ký ECDSA trực tiếp trên ciphertext (không cần giải mã
#   trước) → nhanh hơn. Chỉ sau khi verify pass mới giải mã AES.
# 
# Cấu trúc fw_header_t (khớp với C struct trong SHA256_ECDSA_P256_AES_128_CCM_Encryption.h):
# ┌──────────────────┬────────────┬──────────────┬─────────────────────────────────────────────────┐
# │ Khoảng Byte      │ Kích thước │ Kiểu dữ liệu │ Mô tả                                           │
# ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
# │ 0   - 3          │ 4 bytes    │ char[4]      │ Magic bytes ("FWUP")                            │
# │ 4   - 7          │ 4 bytes    │ uint32_t     │ Kích thước PLAINTEXT firmware (little-endian)   │
# │ 8   - 11         │ 4 bytes    │ uint32_t     │ Phiên bản firmware (little-endian)              │
# │ 12  - 75         │ 64 bytes   │ uint8_t[64]  │ Chữ ký ECDSA P-256 [r (32B) || s (32B)]         │
# │ 76  - 87         │ 12 bytes   │ uint8_t[12]  │ AES-128-CCM Nonce                               │
# │ 88  - 103        │ 16 bytes   │ uint8_t[16]  │ AES-128-CCM Authentication Tag                  │
# │ 104 - 511        │ 408 bytes  │ uint8_t[408] │ Đệm dữ liệu 0xFF (để header tròn 512 bytes)     │
# ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
# │ 512 trở đi       │ N bytes    │ uint8_t[N]   │ Ciphertext (N = fw_size bytes)                  │
# └──────────────────┴────────────┴──────────────┴─────────────────────────────────────────────────┘

Sau header (byte 512): ciphertext (cùng kích thước plaintext)

NOTE:
  - digest KHÔNG lưu trong header — bootloader tự tính lại từ ciphertext.
  - fw_size lưu kích thước plaintext để bootloader biết cấp buffer khi giải mã.
  - CCM (Counter with CBC-MAC) là AEAD mode của TinyCrypt — tương đương GCM
    nhưng dùng AES-128 (TinyCrypt không hỗ trợ AES-256 hay GCM).

Sử dụng:
  python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey
  python sha256_ecdsa_p256_aes_128_ccm_encryption.py --firmware firmware.bin [options]

Dependencies:
  pip install cryptography
"""

import argparse
import hashlib
import os
import struct
import sys
import shutil
from pathlib import Path

# ---------------------------------------------------------------------------
#  Import thư viện cryptography
# ---------------------------------------------------------------------------
try:
    from cryptography.hazmat.primitives.asymmetric import ec
    from cryptography.hazmat.primitives.asymmetric.utils import (
        decode_dss_signature,
        Prehashed,
    )
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.backends import default_backend
    from cryptography.hazmat.primitives.ciphers.aead import AESCCM
except ImportError:
    print("[ERROR] Thiếu thư viện 'cryptography'. Cài đặt bằng lệnh:")
    print("        pip install cryptography")
    sys.exit(1)


# ---------------------------------------------------------------------------
#  Hằng số — khớp 1:1 với C header SHA256_ECDSA_P256_AES_128_CCM_Encryption.h
#  Không hardcode giá trị trực tiếp — tính từ các thành phần để dễ thay đổi
# ---------------------------------------------------------------------------
FIRMWARE_MAGIC               = b"FWUP"

# Kích thước từng trường (bytes) — mirrors C defines
CRYPTO_FW_MAGIC_SIZE         = len(FIRMWARE_MAGIC)  # 4 bytes
CRYPTO_FW_SIZE_FIELD_SIZE    = 4                     # uint32 little-endian
CRYPTO_FW_VERSION_FIELD_SIZE = 4                     # uint32 little-endian
CRYPTO_ECDSA_SIGNATURE_SIZE  = 64                    # ECDSA P-256: r(32) + s(32)
CRYPTO_SHA256_DIGEST_SIZE    = 32                    # SHA-256 output
CRYPTO_ECC_PUBLIC_KEY_SIZE   = 64                    # P-256 public key: x(32) + y(32)

# AES-128-CCM constants — mirrors C defines
CRYPTO_AES_KEY_SIZE          = 16   # AES-128: 16 bytes (TinyCrypt chỉ hỗ trợ AES-128)
CRYPTO_AES_NONCE_SIZE        = 12   # CCM nonce: 12 bytes (để hỗ trợ encrypt firmware >64KB)
CRYPTO_AES_MAC_TAG_SIZE      = 16   # CCM mac tag: 16 bytes (tối đa, bảo mật nhất)

# Offsets tính từ byte đầu header — mirrors C defines
CRYPTO_FW_HEADER_OFFSET_MAGIC     = 0
CRYPTO_FW_HEADER_OFFSET_FW_SIZE   = CRYPTO_FW_HEADER_OFFSET_MAGIC     + CRYPTO_FW_MAGIC_SIZE
CRYPTO_FW_HEADER_OFFSET_VERSION   = CRYPTO_FW_HEADER_OFFSET_FW_SIZE   + CRYPTO_FW_SIZE_FIELD_SIZE
CRYPTO_FW_HEADER_OFFSET_SIGNATURE = CRYPTO_FW_HEADER_OFFSET_VERSION   + CRYPTO_FW_VERSION_FIELD_SIZE
CRYPTO_FW_HEADER_OFFSET_AES_NONCE = CRYPTO_FW_HEADER_OFFSET_SIGNATURE + CRYPTO_ECDSA_SIGNATURE_SIZE
CRYPTO_FW_HEADER_OFFSET_AES_TAG   = CRYPTO_FW_HEADER_OFFSET_AES_NONCE + CRYPTO_AES_NONCE_SIZE

# Kích thước phần có dữ liệu (raw, không padding)
CRYPTO_FW_HEADER_SIZE_RAW = (CRYPTO_FW_MAGIC_SIZE
                           + CRYPTO_FW_SIZE_FIELD_SIZE
                           + CRYPTO_FW_VERSION_FIELD_SIZE
                           + CRYPTO_ECDSA_SIGNATURE_SIZE
                           + CRYPTO_AES_NONCE_SIZE
                           + CRYPTO_AES_MAC_TAG_SIZE)

# Header thực tế = 512 bytes (căn lề VTOR 0x200)
CRYPTO_FW_HEADER_SIZE = 512

# Build struct format — '<' little-endian
# magic(4s) + fw_size(I) + version(I) + signature(64s) + nonce(13s) + tag(16s)
HEADER_FORMAT = (f"<{CRYPTO_FW_MAGIC_SIZE}s"
                 f"II"
                 f"{CRYPTO_ECDSA_SIGNATURE_SIZE}s"
                 f"{CRYPTO_AES_NONCE_SIZE}s"
                 f"{CRYPTO_AES_MAC_TAG_SIZE}s")
HEADER_SIZE_CHECK = struct.calcsize(HEADER_FORMAT)
assert HEADER_SIZE_CHECK == CRYPTO_FW_HEADER_SIZE_RAW, \
    f"Header size mismatch: struct={HEADER_SIZE_CHECK}, constants={CRYPTO_FW_HEADER_SIZE_RAW}"


# ---------------------------------------------------------------------------
#  STEP 1: Mã hóa firmware bằng AES-128-CCM
# ---------------------------------------------------------------------------
def step1_encrypt_firmware(fw_data: bytes, aes_key: bytes):
    """
    Mã hóa firmware binary bằng AES-128-CCM (AEAD mode).

    CCM = Counter with CBC-MAC:
      - Confidentiality: AES-CTR encrypt plaintext → ciphertext
      - Integrity/Auth : CBC-MAC tạo MAC tag 16 bytes
      - Output = ciphertext || mac_tag (cryptography lib ghép chung)

    TinyCrypt CCM:
      - Nonce: 12 bytes (TC_CCM_NONCE_SIZE = 12)
      - MAC tag: 16 bytes (mlen = 16, bảo mật tối đa)
      - Key: AES-128, 16 bytes

    Tương đương C (bootloader):
      tc_ccm_config(&ccm_ctx, &aes_sched, nonce, 12, 16);
      tc_ccm_decryption_verification(plain, ..., cipher, cipher_len, &ccm_ctx);

    Returns:
      nonce      : 12 bytes (CCM nonce — sinh ngẫu nhiên mỗi lần encrypt)
      ciphertext : len(fw_data) bytes (không bao gồm tag)
      mac_tag    : 16 bytes (CCM authentication tag)
    """
    print(f"\n{'='*60}")
    print("  STEP 1: Mã hóa firmware bằng AES-128-CCM")
    print(f"{'='*60}")
    print(f"  Input    : {len(fw_data):,} bytes plaintext")

    # Sinh nonce ngẫu nhiên 12 bytes (CCM nonce)
    nonce = os.urandom(CRYPTO_AES_NONCE_SIZE)

    # AESCCM từ cryptography lib — tag_length mặc định 16
    aesCCM = AESCCM(aes_key, tag_length=CRYPTO_AES_MAC_TAG_SIZE)

    # encrypt() trả về ciphertext || tag (ghép liền)
    cipher_with_tag = aesCCM.encrypt(nonce, fw_data, associated_data=None)

    # Tách ciphertext và tag
    ciphertext = cipher_with_tag[:-CRYPTO_AES_MAC_TAG_SIZE]
    mac_tag    = cipher_with_tag[-CRYPTO_AES_MAC_TAG_SIZE:]

    assert len(ciphertext) == len(fw_data), \
        f"Ciphertext size mismatch: {len(ciphertext)} != {len(fw_data)}"
    assert len(mac_tag) == CRYPTO_AES_MAC_TAG_SIZE

    print(f"  Nonce    : {nonce.hex()}  ({len(nonce)} bytes)")
    print(f"  MAC Tag  : {mac_tag.hex()}  ({len(mac_tag)} bytes)")
    print(f"  Cipher   : {ciphertext[:8].hex()}...  ({len(ciphertext):,} bytes)")

    return nonce, ciphertext, mac_tag


# ---------------------------------------------------------------------------
#  STEP 2: Hash ciphertext bằng SHA-256
# ---------------------------------------------------------------------------
def step2_hash_ciphertext(ciphertext: bytes) -> bytes:
    """
    Hash CIPHERTEXT (không phải plaintext) bằng SHA-256.

    Encrypt-then-Hash: bootloader verify chữ ký trực tiếp trên ciphertext
    mà không cần giải mã trước → nhanh hơn, không leak plaintext khi verify.

    Tương đương C (bootloader):
      tc_sha256_init(&sha_ctx);
      tc_sha256_update(&sha_ctx, ciphertext, ciphertext_len);
      tc_sha256_final(digest, &sha_ctx);
    """
    print(f"\n{'='*60}")
    print("  STEP 2: Hash ciphertext bằng SHA-256")
    print(f"{'='*60}")
    print(f"  Input  : {len(ciphertext):,} bytes ciphertext")

    sha256 = hashlib.sha256()
    sha256.update(ciphertext)
    digest = sha256.digest()  # 32 bytes

    num_full_chunks = len(ciphertext) // 64
    remaining_bytes = len(ciphertext) % 64
    print(f"  Chunks : {num_full_chunks} × 64B + {remaining_bytes} bytes còn lại (→ padding)")
    print(f"  Digest : {digest.hex()}")
    print(f"  Size   : {len(digest)} bytes ✓")

    return digest


# ---------------------------------------------------------------------------
#  STEP 3: Ký digest bằng ECDSA P-256
# ---------------------------------------------------------------------------
def step3_sign_digest(digest: bytes, private_key) -> bytes:
    """
    Ký digest (32 bytes) bằng ECDSA P-256 private key.

    Bên trong thư viện:
      1. Sinh số k ngẫu nhiên (RFC 6979: deterministic từ private_key + digest)
      2. r = (k × G).x  — tọa độ x của điểm trên đường cong
      3. s = (digest + r × private_key) / k  (số học modular trên P-256)
      4. signature = [r || s] — mỗi cái 32 bytes → tổng 64 bytes

    Output: 64 bytes raw [r(32) || s(32)] — khớp với format uECC_verify() STM32.

    Tương đương C (bootloader — chỉ verify):
      uECC_verify(PUBLIC_KEY, digest, 32, signature, uECC_secp256r1());
    """
    print(f"\n{'='*60}")
    print("  STEP 3: Ký digest bằng ECDSA P-256")
    print(f"{'='*60}")
    print(f"  Input digest : {digest.hex()}")

    # Dùng Prehashed vì ta đã tự tính SHA-256 ở STEP 2,
    # không muốn thư viện hash lại lần nữa.
    der_signature = private_key.sign(
        digest,
        ec.ECDSA(Prehashed(hashes.SHA256()))
    )

    # DER → (r, s) integers → raw 64 bytes
    r, s = decode_dss_signature(der_signature)
    r_bytes = r.to_bytes(32, byteorder='big')
    s_bytes = s.to_bytes(32, byteorder='big')
    signature = r_bytes + s_bytes  # 64 bytes

    print(f"  r (32 bytes) : {r_bytes.hex()}")
    print(f"  s (32 bytes) : {s_bytes.hex()}")
    print(f"  Signature    : {signature.hex()}")
    print(f"  Sig size     : {len(signature)} bytes ✓")

    return signature


# ---------------------------------------------------------------------------
#  STEP 4: Đóng gói firmware.enc.signed
# ---------------------------------------------------------------------------
def step4_pack_firmware(fw_data_size: int, signature: bytes, version: int,
                        nonce: bytes, mac_tag: bytes, ciphertext: bytes) -> bytes:
    """
    Tạo gói firmware.enc.signed = fw_header_t (512B) + ciphertext.

    Layout header (khớp với C struct):
    ┌──────────────────┬────────────┬──────────────┬─────────────────────────────────────────────────┐
    │ Slice (Python)   │ Kích thước │ Kiểu dữ liệu │ Mô tả                                           │
    ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
    │ [0   : 4]        │ 4 bytes    │ char[4]      │ Magic bytes ("FWUP")                            │
    │ [4   : 8]        │ 4 bytes    │ uint32_t     │ Kích thước PLAINTEXT firmware (little-endian)   │
    │ [8   : 12]       │ 4 bytes    │ uint32_t     │ Phiên bản firmware (little-endian)              │
    │ [12  : 76]       │ 64 bytes   │ uint8_t[64]  │ Chữ ký ECDSA P-256 [r (32B) || s (32B)]         │
    │ [76  : 88]       │ 12 bytes   │ uint8_t[12]  │ AES-128-CCM Nonce                               │
    │ [88  : 104]      │ 16 bytes   │ uint8_t[16]  │ AES-128-CCM Authentication Tag                  │
    │ [104 : 512]      │ 408 bytes  │ uint8_t[408] │ Đệm dữ liệu 0xFF (để header tròn 512 bytes)     │
    ├──────────────────┼────────────┼──────────────┼─────────────────────────────────────────────────┤
    │ [512 : ...]      │ N bytes    │ uint8_t[N]   │ Ciphertext (N = fw_size bytes)                  │
    └──────────────────┴────────────┴──────────────┴─────────────────────────────────────────────────┘
    """
    print(f"\n{'='*60}")
    print("  STEP 4: Đóng gói firmware.enc.signed")
    print(f"{'='*60}")

    header_raw = struct.pack(
        HEADER_FORMAT,
        FIRMWARE_MAGIC,
        fw_data_size,   # plaintext size
        version,
        signature,
        nonce,
        mac_tag,
    )

    # Căn lề 512 bytes (0x200) cho header
    padding_size = CRYPTO_FW_HEADER_SIZE - len(header_raw)
    padding = b'\xff' * padding_size

    package = header_raw + padding + ciphertext

    print(f"  Header raw   : {len(header_raw)} bytes")
    print(f"  Header padded: {CRYPTO_FW_HEADER_SIZE} bytes (align 0x200 ✓)")
    print(f"    magic      : {FIRMWARE_MAGIC}")
    print(f"    fw_size    : {fw_data_size:,} bytes (plaintext)")
    print(f"    version    : 0x{version:08X}")
    print(f"    signature  : [{signature[:8].hex()}...] (64 bytes)")
    print(f"    aes_nonce  : {nonce.hex()} ({len(nonce)} bytes)")
    print(f"    aes_tag    : {mac_tag.hex()} (16 bytes)")
    print(f"  Ciphertext   : {len(ciphertext):,} bytes")
    print(f"  Total package: {len(package):,} bytes ({CRYPTO_FW_HEADER_SIZE} + {len(ciphertext):,})")

    return package


# ---------------------------------------------------------------------------
#  Key management — ECDSA P-256
# ---------------------------------------------------------------------------
def generate_ecdsa_key_pair(output_dir: Path):
    """Tạo cặp khóa P-256 mới và lưu ra file PEM + raw binary."""
    private_key = ec.generate_private_key(ec.SECP256R1(), default_backend())
    public_key  = private_key.public_key()

    # Private key PEM
    priv_path = output_dir / "private_key.pem"
    priv_path.write_bytes(
        private_key.private_bytes(
            serialization.Encoding.PEM,
            serialization.PrivateFormat.PKCS8,
            serialization.NoEncryption(),
        )
    )

    # Public key PEM
    pub_path = output_dir / "public_key.pem"
    pub_path.write_bytes(
        public_key.public_bytes(
            serialization.Encoding.PEM,
            serialization.PublicFormat.SubjectPublicKeyInfo,
        )
    )

    # Public key raw 64 bytes (x||y) để hardcode vào bootloader
    pub_numbers = public_key.public_numbers()
    pub_raw     = pub_numbers.x.to_bytes(32, 'big') + pub_numbers.y.to_bytes(32, 'big')

    pub_raw_path = output_dir / "public_key_raw.bin"
    pub_raw_path.write_bytes(pub_raw)

    # In C array PUBLIC_KEY
    _print_c_array("ECDSA_PUBLIC_KEY", pub_raw)

    print(f"\n  [KEY-ECDSA] private_key.pem  → {priv_path}")
    print(f"  [KEY-ECDSA] public_key.pem   → {pub_path}")
    print(f"  [KEY-ECDSA] public_key_raw.bin → {pub_raw_path}  (hardcode vào bootloader)")

    return private_key, pub_raw


# ---------------------------------------------------------------------------
#  Key management — AES-128-CCM
# ---------------------------------------------------------------------------
def generate_aes_key(output_dir: Path) -> bytes:
    """
    Sinh AES-128 key ngẫu nhiên 16 bytes và lưu vào aes_key.bin.

    Key này phải được hardcode vào bootloader C code.
    KHÔNG bao giờ commit aes_key.bin lên git.
    """
    aes_key = os.urandom(CRYPTO_AES_KEY_SIZE)  # 16 bytes ngẫu nhiên

    aes_key_path = output_dir / "aes_key.bin"
    aes_key_path.write_bytes(aes_key)

    # In C array AES_KEY
    _print_c_array("AES_CCM_KEY", aes_key)

    print(f"\n  [KEY-AES] aes_key.bin → {aes_key_path}  (hardcode vào bootloader)")
    print(f"  [WARN] KHÔNG commit aes_key.bin lên git!")

    return aes_key


def load_aes_key(path: Path) -> bytes:
    """Load AES key từ file binary."""
    data = path.read_bytes()
    if len(data) != CRYPTO_AES_KEY_SIZE:
        print(f"[ERROR] AES key phải là {CRYPTO_AES_KEY_SIZE} bytes, nhưng file có {len(data)} bytes.")
        sys.exit(1)
    return data


def load_private_key(pem_path: Path):
    """Load ECDSA private key từ file PEM."""
    return serialization.load_pem_private_key(
        pem_path.read_bytes(),
        password=None,
        backend=default_backend()
    )


def _print_c_array(name: str, data: bytes):
    """In mảng C array để paste vào bootloader source code."""
    print(f"\n  // Paste đoạn này vào SHA256_ECDSA_P256_AES_128_CCM_Encryption.h:")
    print(f"  static const uint8_t {name}[{len(data)}U] = {{")
    for i in range(0, len(data), 16):
        chunk   = data[i:i+16]
        hex_str = ", ".join(f"0x{b:02x}U" for b in chunk)
        print(f"      {hex_str},")
    print(f"  }};")


def generate_keys_header(output_dir: Path, pub_raw: bytes, aes_key: bytes):
    """Tạo tệp keys.h chứa các mảng C-array của ECDSA Public Key và AES Key để nạp thẳng vào Bootloader."""
    header_path = output_dir / "keys.h"
    
    def format_c_array_str(name: str, data: bytes) -> str:
        lines = []
        lines.append(f"// static const uint8_t {name}[{len(data)}U]")
        lines.append(f"#define {name}_DEFINED")
        lines.append(f"static const uint8_t {name}[{len(data)}U] = {{")
        for i in range(0, len(data), 16):
            chunk = data[i:i+16]
            hex_str = ", ".join(f"0x{b:02x}U" for b in chunk)
            lines.append(f"    {hex_str},")
        lines.append("};")
        return "\n".join(lines)

    ecdsa_str = format_c_array_str("ECDSA_PUBLIC_KEY", pub_raw)
    aes_str = format_c_array_str("AES_CCM_KEY", aes_key)
    
    content = f"""#ifndef SECURE_KEYS_H
#define SECURE_KEYS_H

#include <stdint.h>

/* ===========================================================================
 *  TỰ ĐỘNG SINH BỞI TOOL ĐÓNG GÓI FIRMWARE (Host / Build Server)
 *  keys.h — Chứa các mảng khóa C-array bảo mật nạp vào STM32 Bootloader.
 *  CẢNH BÁO: Không commit file này lên hệ thống git công khai!
 * =========================================================================== */

/* --- ECDSA P-256 Public Key --- */
{ecdsa_str}

/* --- AES-128 CCM Symmetric Key --- */
{aes_str}

#endif /* SECURE_KEYS_H */
"""
    header_path.write_text(content, encoding='utf-8')
    print(f"\n  [KEY-HEADER] keys.h → {header_path} (Tự động tạo tệp tiêu đề C để include trực tiếp)")

    # Tự động đồng bộ sang thư mục inc/ của BootLoader_TinyCrypt_Test nếu có trong workspace
    try:
        project_root = Path(__file__).resolve().parents[3]
        target_inc_dir = project_root / "application" / "BootLoader_TinyCrypt_Test" / "inc"
        if target_inc_dir.exists():
            shutil.copy2(header_path, target_inc_dir / "keys.h")
            print(f"  [AUTO-COPY] Đã tự động sao chép keys.h vào: {target_inc_dir}/keys.h ✓")
    except Exception as e:
        print(f"  [WARN] Không thể tự động copy keys.h: {e}")


# ---------------------------------------------------------------------------
#  Main
# ---------------------------------------------------------------------------
def main():
    script_dir       = Path(__file__).resolve().parent
    default_key_dir  = script_dir / "keys"
    default_ecdsa_key_path = default_key_dir / "private_key.pem"
    default_aes_key_path   = default_key_dir / "aes_key.bin"

    parser = argparse.ArgumentParser(
        description="Firmware Secure Packaging Tool — AES-128-CCM + SHA-256 + ECDSA P-256",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Pipeline: AES-128-CCM encrypt → SHA-256(ciphertext) → ECDSA P-256 sign → pack

Ví dụ:
  # Tạo key pair lần đầu (ECDSA + AES)
  python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey

  # Đóng gói firmware (mã hóa + ký)
  python sha256_ecdsa_p256_aes_128_ccm_encryption.py --firmware firmware.bin

  # Với version cụ thể
  python sha256_ecdsa_p256_aes_128_ccm_encryption.py --firmware firmware.bin --version 0x00010002 --output fw_v1.2.enc.signed
        """
    )
    parser.add_argument("--firmware",  "-f", type=Path,
                        help="Đường dẫn tới firmware.bin cần xử lý")
    parser.add_argument("--output",   "-o", type=Path, default=Path("firmware.enc.signed"),
                        help="File output (mặc định: firmware.enc.signed)")
    parser.add_argument("--key",      "-k", type=Path, default=default_ecdsa_key_path,
                        help="ECDSA private key PEM (mặc định: keys/private_key.pem)")
    parser.add_argument("--aes-key",  "-a", type=Path, default=default_aes_key_path,
                        help="AES-128 key binary (mặc định: keys/aes_key.bin)")
    parser.add_argument("--version",  "-v", type=lambda x: int(x, 0), default=0x00010000,
                        help="Firmware version hex (mặc định: 0x00010000)")
    parser.add_argument("--genkey",   action="store_true",
                        help="Tạo cặp khóa mới (ECDSA P-256 + AES-128) → keys/")
    parser.add_argument("--keydir",   type=Path, default=default_key_dir,
                        help="Thư mục lưu key (dùng với --genkey, mặc định: keys/)")

    args = parser.parse_args()

    print("=" * 60)
    print("  Firmware Secure Packaging Tool")
    print("  AES-128-CCM + SHA-256 + ECDSA P-256")
    print("  (Host/Build Server — keys chỉ ở đây, KHÔNG trên STM32)")
    print("=" * 60)

    # Tạo key pair (ECDSA + AES)
    if args.genkey:
        args.keydir.mkdir(parents=True, exist_ok=True)
        print(f"\n[KEYGEN] Tạo cặp khóa mới → {args.keydir}/")
        print("\n--- ECDSA P-256 Key Pair ---")
        _, pub_raw = generate_ecdsa_key_pair(args.keydir)
        print("\n--- AES-128 Symmetric Key ---")
        aes_key = generate_aes_key(args.keydir)
        print("\n--- C Header Generation ---")
        generate_keys_header(args.keydir, pub_raw, aes_key)
        print("\n[DONE] Key pair và tệp keys.h đã được tạo.")
        print("[WARN] Giữ private_key.pem, aes_key.bin và keys.h an toàn — KHÔNG commit lên git!")
        if not args.firmware:
            return

    # Kiểm tra đầu vào
    if not args.firmware:
        parser.error("Cần chỉ định --firmware hoặc --genkey")
    if not args.firmware.exists():
        print(f"[ERROR] Không tìm thấy: {args.firmware}")
        sys.exit(1)
    if not args.key.exists():
        print(f"[ERROR] Không tìm thấy ECDSA private key: {args.key}")
        print(f"        Chạy: python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey")
        sys.exit(1)
    if not args.aes_key.exists():
        print(f"[ERROR] Không tìm thấy AES key: {args.aes_key}")
        print(f"        Chạy: python sha256_ecdsa_p256_aes_128_ccm_encryption.py --genkey")
        sys.exit(1)

    fw_data     = args.firmware.read_bytes()
    private_key = load_private_key(args.key)
    aes_key     = load_aes_key(args.aes_key)

    # Tự động đồng bộ/cập nhật keys.h mỗi khi ký firmware
    pub_raw_path = args.key.parent / "public_key_raw.bin"
    if pub_raw_path.exists():
        pub_raw = pub_raw_path.read_bytes()
        generate_keys_header(args.key.parent, pub_raw, aes_key)

    print(f"\n  Firmware   : {args.firmware}  ({len(fw_data):,} bytes plaintext)")
    print(f"  ECDSA key  : {args.key}")
    print(f"  AES key    : {args.aes_key}")
    print(f"  Version    : 0x{args.version:08X}")
    print(f"  Output     : {args.output}")

    # === STEP 1 — AES-128-CCM Encrypt ===
    nonce, ciphertext, mac_tag = step1_encrypt_firmware(fw_data, aes_key)

    # === STEP 2 — SHA-256(ciphertext) ===
    digest = step2_hash_ciphertext(ciphertext)

    # === STEP 3 — ECDSA P-256 Sign ===
    signature = step3_sign_digest(digest, private_key)

    # === STEP 4 — Pack ===
    package = step4_pack_firmware(
        fw_data_size=len(fw_data),
        signature=signature,
        version=args.version,
        nonce=nonce,
        mac_tag=mac_tag,
        ciphertext=ciphertext,
    )

    # Ghi output
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(package)

    print(f"\n{'='*60}")
    print(f"  [OK] {args.output}  ({len(package):,} bytes)")
    print(f"{'='*60}")
    print("\nBootloader sẽ xử lý theo thứ tự (Encrypt-then-Hash):")
    print("  1. Kiểm tra magic 'FWUP' + version (anti-rollback)")
    print("  2. SHA-256(ciphertext) → tự tính digest từ phần data sau header")
    print("  3. uECC_verify(ECDSA_PUBLIC_KEY, digest, signature) → PASS/FAIL")
    print("     ↑ KHÔNG cần giải mã — nhanh và an toàn")
    print("  4. tc_ccm_decryption_verification(ciphertext) → plaintext")
    print("  5. PASS → flash plaintext  |  FAIL → reject")


if __name__ == "__main__":
    main()
