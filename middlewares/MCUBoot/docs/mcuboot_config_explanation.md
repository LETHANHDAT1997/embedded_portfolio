# Giải thích chi tiết TOÀN BỘ Macro trong `mcuboot_config.h`

Tệp này chứa toàn bộ các macro cấu hình có trong `mcuboot_config.h` (bao gồm cả những macro đang được bật và những macro bị comment `/* #define ... */`).

---

## 1. Chiến lược nâng cấp (Upgrade strategy)
Quyết định cách MCUBoot xử lý hình ảnh firmware nằm ở Secondary Slot.

| Macro | Trạng thái hiện tại | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_OVERWRITE_ONLY` | Off | Firmware mới ở Secondary sẽ ghi đè trực tiếp lên Primary. Nhanh gọn, không tốn Flash cho Scratch, nhưng **KHÔNG THỂ ROLLBACK** nếu app mới bị lỗi. |
| `MCUBOOT_OVERWRITE_ONLY_FAST` | Off | Tương tự như trên nhưng tối ưu hóa tốc độ ghi đè (thường bỏ qua một số bước xác nhận an toàn). |
| `MCUBOOT_SWAP_USING_SCRATCH` | **ON** | Hoán đổi từng sector giữa Primary và Secondary thông qua phân vùng đệm Scratch. **CÓ THỂ ROLLBACK** về app cũ nếu app mới không gọi hàm confirm. |
| `MCUBOOT_SWAP_USING_MOVE` | Off | Hoán đổi không cần vùng Scratch (sử dụng khoảng trống bên trong chính Secondary slot). Đòi hỏi cấu trúc flash đặc biệt và thuật toán phức tạp hơn. |
| `MCUBOOT_DIRECT_XIP` | Off | "eXecute In Place" - Chạy trực tiếp app từ cả Primary hoặc Secondary mà không cần copy. Đòi hỏi chip hỗ trợ chạy code trực tiếp trên cả 2 phân vùng flash. |
| `MCUBOOT_DIRECT_XIP_REVERT` | Off | Bổ sung cơ chế revert (quay lui) cho chế độ XIP ở trên. |
| `MCUBOOT_RAM_LOAD` | Off | MCUBoot sẽ copy firmware từ Flash vào RAM và boot nó từ RAM thay vì chạy trên Flash. |
| `MCUBOOT_SINGLE_APPLICATION_SLOT`| Off | Thiết lập chỉ có duy nhất 1 slot chạy ứng dụng (không có OTA, không có Secondary). Dùng khi chỉ cần Secure Boot. |

---

## 2. Thuật toán chữ ký (Signature algorithm)
Dùng để xác thực tính toàn vẹn và nguồn gốc của firmware.

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_SIGN_RSA` | Off | Sử dụng thuật toán chữ ký RSA. Phổ biến nhưng tốn bộ nhớ flash và RAM, tính toán chậm. |
| `MCUBOOT_SIGN_RSA_LEN` | Off | Độ dài khóa RSA (Ví dụ: `2048` hoặc `3072` bit). |
| `MCUBOOT_SIGN_EC256` | **ON** | Dùng thuật toán ECDSA trên đường cong secp256r1. Nhanh, bảo mật tốt, tốn rất ít Flash/RAM. Là chuẩn được khuyên dùng nhất cho vi điều khiển. |
| `MCUBOOT_SIGN_EC384` | Off | Dùng thuật toán ECDSA trên đường cong secp384r1 (bảo mật cực cao nhưng chậm hơn p256). |
| `MCUBOOT_SIGN_ED25519` | Off | Thuật toán EdDSA (đường cong Curve25519). Cực kỳ nhanh, an toàn nhưng ít thư viện hỗ trợ native hơn ECDSA. |
| `MCUBOOT_SIGN_ED25519_NO_PSA` | Off | Cấu hình chuyên biệt cho Ed25519 để không phụ thuộc vào bộ thư viện PSA Crypto. |

---

## 3. Thuật toán Hash (Hash algorithm)
Thuật toán băm dùng để xác thực dữ liệu. (Khi dùng chữ ký, mặc định MCUBoot sẽ dùng SHA-256).

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_SHA256` | Off | Ép buộc sử dụng hàm băm SHA-256 (Mặc định thường đã được tự động bật kèm với EC256/RSA). |
| `MCUBOOT_SHA512` | Off | Ép buộc sử dụng hàm băm SHA-512 (bảo mật cao hơn, băm chậm hơn). |

---

## 4. Mã hóa hình ảnh (Image encryption)
Dùng để bảo mật (chống đọc trộm) file firmware.

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_ENC_IMAGES` | Off | Bật tính năng giải mã firmware khi swap. Khi bật, image tải về qua OTA phải được mã hóa trước bằng công cụ imgtool. |
| `MCUBOOT_ENCRYPT_RSA` | Off | Dùng RSA để bọc (wrap) khóa giải mã AES. |
| `MCUBOOT_ENCRYPT_EC256` | Off | Dùng ECIES (EC256) để bọc khóa giải mã AES. |
| `MCUBOOT_ENCRYPT_X25519` | Off | Dùng X25519 để bọc khóa giải mã AES. |
| `MCUBOOT_AES_128` / `AES_256` | Off | Thuật toán giải mã thân firmware thực tế là AES-128-CTR hoặc AES-256-CTR. |
| `MCUBOOT_SWAP_SAVE_ENCTLV` | Off | Khi hoán đổi (Swap), MCUBoot lưu khóa giải mã đã được mã hóa vào vùng trạng thái (trailer) để có thể phục hồi nếu mất điện giữa chừng. |

---

## 5. Thư viện Mật mã (Crypto back-end)
Nền tảng thư viện toán học để thực thi việc giải mã chữ ký, hash.

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_USE_MBED_TLS` | **ON** | Dùng thư viện mbedTLS. Cực kỳ ổn định, nhưng tốn khá nhiều Flash. Rất hợp với hệ sinh thái STM32. |
| `MCUBOOT_USE_TINYCRYPT` | Off | Dùng thư viện TinyCrypt (siêu nhỏ gọn), tiết kiệm rất nhiều dung lượng bộ nhớ. |
| `MCUBOOT_USE_PSA_CRYPTO` | Off | Dùng kiến trúc ARM PSA (Platform Security Architecture). |
| `MCUBOOT_USE_NRF_EXTERNAL_CRYPTO`| Off | Dùng driver mã hóa phần cứng riêng của dòng chip nRF (Nordic). |
| `MCUBOOT_BUILTIN_KEY` | Off | Cho phép nhúng trực tiếp public key vào mã nguồn bootloader (thay vì lưu dạng TLV). |
| `MCUBOOT_HW_KEY` | Off | Cho phép đọc khóa công khai từ vùng nhớ an toàn của phần cứng (Hardware Root of Trust). |

---

## 6. Hành vi xác thực hình ảnh (Image validation behaviour)

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_VALIDATE_PRIMARY_SLOT` | Off | Mặc định MCUBoot chỉ kiểm tra app lúc mới swap. Nếu bật cái này, MCUBoot sẽ kiểm tra chữ ký của app *mỗi lần bật nguồn thiết bị*. Chống can thiệp vật lý nhưng làm chậm quá trình boot. |
| `MCUBOOT_VALIDATE_PRIMARY_SLOT_ONCE`| Off | Phiên bản tối ưu của macro trên: Chỉ kiểm tra 1 lần đầu tiên và lưu trạng thái vào flash để các lần boot sau bỏ qua. |
| `MCUBOOT_DOWNGRADE_PREVENTION` | Off | Chống hạ cấp. MCUBoot sẽ từ chối nạp firmware mới nếu nó có phiên bản (Version) nhỏ hơn firmware đang chạy ở Primary. |
| `MCUBOOT_DOWNGRADE_PREVENTION_SECURITY_COUNTER`| Off | Chống hạ cấp nâng cao dựa trên Security Counter (chống lại các đòn tấn công phát lại - rollback attacks). |
| `MCUBOOT_HW_ROLLBACK_PROT` | Off | Tích hợp chống hạ cấp vào OTP / phần cứng bảo mật của chip thay vì chỉ dựa vào phần mềm. |
| `MCUBOOT_USE_TLV_ALLOW_LIST` | Off | Tính năng bảo mật chuyên sâu: Chỉ chấp nhận các TLV (Tag-Length-Value) đặc biệt có trong danh sách cho phép khi đọc header của image. |

---

## 7. Slot / Hình ảnh (Slot / image count)

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_IMAGE_NUMBER` | `1` | Số lượng hình ảnh độc lập có khả năng cập nhật OTA. Để là 1 nếu chỉ có 1 ứng dụng. Nếu bạn có 2 ứng dụng độc lập (như lõi mạng và lõi app), đặt là 2. |
| `MCUBOOT_BOOT_MAX_ALIGN` | `4` | Mức căn lề (Alignment) bắt buộc khi ghi Flash. Chip STM32F4 ghi flash theo bội số của 4 byte (Word) nên giá trị này phải là 4. Rất quan trọng để tính kích thước Trailer. |
| `MCUBOOT_MAX_IMG_SECTORS` | `128` | Tổng số lượng sector phần cứng tối đa có trong 1 phân vùng Image. MCUBoot cần số này để cấp phát mảng quản lý trạng thái Swap. |

---

## 8. Đo lường khởi động (Measured boot & Data sharing)

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_MEASURED_BOOT` | Off | Ghi lại mã băm (Hash) của app vào bộ nhớ chia sẻ (RAM). Dành cho hệ thống cần cung cấp bằng chứng cho máy chủ (Attestation) chứng minh thiết bị đang chạy code đúng chuẩn. |
| `MCUBOOT_DATA_SHARING` | Off | Cho phép Bootloader chia sẻ dữ liệu chung vào RAM để Ứng dụng đọc được sau khi boot xong. |

---

## 9. Phục hồi qua cổng nối tiếp (Serial recovery)
Cho phép nạp code trực tiếp từ Bootloader qua UART/USB mà không cần App.

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_SERIAL` | Off | Kích hoạt chế độ DFU qua cổng Serial ngay trong MCUBoot. Thường được kích hoạt khi nhấn đè một nút bấm vật lý lúc cấp nguồn. |
| `MCUBOOT_SERIAL_DIRECT_IMAGE_UPLOAD`| Off | Cho phép upload trực tiếp vào Primary slot (bỏ qua Swap) qua cổng Serial. |
| `MCUBOOT_SERIAL_IMG_GRP_HASH` | Off | Gửi thêm hash để kiểm tra chéo nhóm ảnh (image group) qua Serial. |
| `MCUBOOT_SERIAL_IMG_GRP_IMAGE_STATE`| Off | Truy vấn trạng thái các nhóm ảnh hiện tại qua Serial. |

---

## 10. Chống tấn công vật lý (FIH - Fault Injection Hardening)
Bảo vệ thiết bị khỏi tấn công Voltage Glitching (làm sụt áp tức thời) hoặc Clock Glitching nhằm nhảy cóc qua lệnh "kiểm tra chữ ký".

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_FIH_PROFILE_OFF` | **ON** | Tắt FIH. Mã nguồn chuẩn, gọn nhẹ. |
| `MCUBOOT_FIH_PROFILE_LOW` | Off | Bật chống nhiễu cấp Thấp. Các vòng lặp kiểm tra xác thực sẽ được chạy lại nhiều lần để chắc chắn. |
| `MCUBOOT_FIH_PROFILE_MEDIUM` | Off | Cấp Trung bình. Bổ sung các độ trễ ngẫu nhiên (random delay) để hacker không canh được chính xác micro-second nào để làm nhiễu điện áp. |
| `MCUBOOT_FIH_PROFILE_HIGH` | Off | Cấp Cao. Áp dụng tất cả các biện pháp, bao gồm lưu trạng thái luồng rẽ nhánh, khiến cho code sinh ra rất phức tạp. |

---

## 11. Ghi nhận lỗi / Nhật ký (Logging)

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_HAVE_LOGGING` | `1` | Kích hoạt in log ra màn hình console (qua UART). |
| `MCUBOOT_LOG_LEVEL` | `INFO` | Mức độ in log. (Bao gồm: OFF, ERR, WRN, INFO, DBG). |
| `MCUBOOT_HAVE_ASSERT_H` | Off | Dùng thư viện `assert.h` của hệ thống để bắt các lỗi logic nghiêm trọng. |
| `MCUBOOT_USE_SNPRINTF` | Off | (Tùy chọn) Bật dùng `snprintf` thay cho trình định dạng chuỗi tự chế của MCUBoot. |

---

## 12. Tương tác Nền tảng (Platform behaviour)

| Macro | Trạng thái | Ý nghĩa |
| :--- | :---: | :--- |
| `MCUBOOT_WATCHDOG_FEED()` | `mcuboot_watchdog_feed()` | Khai báo hàm dùng để "nuôi chó" (Clear Watchdog timer). Quá trình xóa sector trên STM32 rất lâu, nếu không gọi hàm này chip sẽ bị reset giữa chừng. |
| `MCUBOOT_USE_FLASH_AREA_GET_SECTORS`| **ON** | **BẮT BUỘC cho SWAP:** Chỉ định MCUBoot gọi hàm API `flash_area_get_sectors()` để hỏi tự động kích thước các sector của phần cứng, thay vì phải cấu hình chết một kích thước tĩnh. |
| `MCUBOOT_SWAP_USING_OFFSET` | Off | Bật tính năng cho phép Primary và Secondary không bằng nhau hoặc bị lệch offset. |
| `MCUBOOT_BOOTSTRAP` | Off | Nếu Primary Slot đang trống trơn, MCUBoot tự động lấy firmware từ Secondary nạp vào Primary. Rất hữu ích ở khâu sản xuất hàng loạt trong nhà máy (chỉ cần nạp 1 lần vào chip). |
| `MCUBOOT_ENCRYPT_KW` | Off | Chỉ định dùng thuật toán AES-Key-Wrap để mã hóa khóa. |
