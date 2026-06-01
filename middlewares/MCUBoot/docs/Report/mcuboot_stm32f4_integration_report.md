# Báo Cáo Phân Tích & Gỡ Lỗi: Tích Hợp MCUBoot Trên STM32F446

Tài liệu này tổng hợp lại toàn bộ các hiện tượng, nguyên nhân gốc rễ và giải pháp đã thực hiện để đưa ứng dụng chạy thành công dưới quyền quản lý của MCUBoot trên nền tảng MCU STM32F446 (Cortex-M4).

---

## 1. Lỗi Chọn Sai Linker Script (Application Build Sai Địa Chỉ)

### 📌 Hiện tượng
* Sau khi dùng CMake biên dịch Application và nạp vào Flash (Primary Slot), Bootloader không thể nhảy đến ứng dụng hoặc báo lỗi không thấy firmware hợp lệ.
* Khi dùng công cụ `readelf` kiểm tra file `.elf`, Entry Point Address báo `0x08000000` thay vì vùng `0x08020000` của Primary Slot.

### 🔍 Nguyên nhân
Trong file `CMakeLists.txt`, việc include module cấu hình compiler (`gcc-arm-none-eabi.cmake`) diễn ra **trước** khi biến `USE_BOOTLOADER` được set thành `OFF`. Do đó, câu lệnh `if(USE_BOOTLOADER STREQUAL "ON")` bên trong file cấu hình compiler luôn lấy nhánh TRUE (mặc định của CMake khi biến rỗng), dẫn đến việc bộ liên kết (linker) lấy nhầm script của Bootloader thay vì lấy của Application.

### ✅ Giải pháp
Đảo thứ tự trong `CMakeLists.txt`: Set biến `USE_BOOTLOADER` và `USE_FREERTOS` **lên trước** lệnh `include("enviroment/cmake_config/gcc-arm-none-eabi.cmake")`. Đảm bảo file `.bin` sinh ra luôn biên dịch đúng offset của Application.

---

## 2. Lỗi Hard Fault Ngay Khi Jump (Vi Phạm Căn Lề VTOR)

### 📌 Hiện tượng
* Bootloader log ra dòng chữ *"Jumping to application..."* thành công.
* Tuy nhiên, hệ thống bị treo cứng ngay lập tức. Nếu Debug thì thấy MCU rơi thẳng vào trạng thái Hard Fault.

### 🔍 Nguyên nhân
Thanh ghi **VTOR** (Vector Table Offset Register) của lõi ARM Cortex-M4 yêu cầu địa chỉ gốc của bảng vector phải được căn lề (align) với bội số của số lượng vector interrupt, tối thiểu ở STM32F446 là **512 bytes (`0x200`)**.
MCUBoot header mặc định chỉ là 32 bytes (`0x20`). Nếu đặt Application ngay sau 32 bytes này (`0x08020020`), VTOR sẽ bỏ qua các bit thấp và hiểu nhầm địa chỉ Vector Table là `0x08020000` (đây là vị trí chứa Header chứa rác chứ không phải bảng mã lệnh), gây Hard Fault.

### ✅ Giải pháp
* Chỉnh sửa lệnh `imgtool` tăng header lên 512 bytes: `-H 0x200`.
* Sửa file Linker Script của Application (`STM32F446XX_FLASH_APP.ld`) thành `FLASH ORIGIN = 0x08020200` và `LENGTH = 128K - 0x200`.
* Sửa thông số `VECT_TAB_OFFSET` trong `system_stm32f4xx.c` của Application thành `0x00020200`.

---

## 3. Lỗi Tính Sai Offset Trạng Thái Xác Nhận (Image Confirm Failed)

### 📌 Hiện tượng
* Ứng dụng Application đã khởi động, log thành công ra UART.
* Tuy nhiên hàm xác thực firmware `dfu_is_image_confirmed()` luôn trả về `false`, và App liên tục gọi `dfu_confirm()` dẫn đến lỗi.

### 🔍 Nguyên nhân
Mã nguồn hàm `dfu_is_image_confirmed()` tính toán sai offset của biến cờ `image_ok` nằm ở cuối slot. Nó sử dụng `BOOT_MAX_ALIGN=4` (đọc từ `flash_area_align()`).
Trong khi đó, chế độ swap `SWAP_USING_SCRATCH` của MCUBoot buộc biến `MCUBOOT_BOOT_MAX_ALIGN` phải được set thành **8** trong `mcuboot_config.h`. Điều này khiến cấu trúc Trailer ở cuối sector bị thay đổi (pad thêm offset).
Hậu quả: App đọc sai vị trí byte cờ (đọc trúng vùng rác đệm `0xFF` thay vì đọc cờ `0x01`).

### ✅ Giải pháp
Cập nhật phép tính `IMAGE_OK_OFF` bên trong file `app_dfu.c` thành `fa->fa_size - 16U - 8U` để hoàn toàn đồng bộ với thông số `MCUBOOT_BOOT_MAX_ALIGN=8` của Bootloader.

---

## 4. Lỗi "Programming Sequence Error" (STM32F4 ECC Quirk)

### 📌 Hiện tượng
* App gọi hàm `dfu_confirm()` để ghi giá trị `0x01` lên ô nhớ cờ `image_ok` (đang có giá trị `0xFF`).
* Hàm API `HAL_FLASH_Program` báo lỗi. Firmware bị kẹt và không bao giờ confirm được.

### 🔍 Nguyên nhân (Vấn đề khó nhất)
* **Đặc tính Hardware STM32F4:** Các dòng STM32F4 sử dụng bộ nhớ Flash tích hợp ECC 128-bit. Khi bạn nạp firmware bằng cáp ST-Link (công cụ `STM32_Programmer_CLI`), do `imgtool` đã đệm (pad) bằng `0xFF` cho đủ dung lượng, trình nạp đã ghi vật lý các con số `0xFF` này xuống chip.
* Flash controller sẽ tính và chèn ECC cho các byte `0xFF` này.
* Khi ứng dụng chạy và muốn ghi `0x01` đè lên, Flash STM32F4 không cho phép ghi 2 lần lên một ô nhớ (dù ô nhớ đó trông có vẻ là "trống" `0xFFFFFFFF`), nó lập tức báo lỗi **PGSERR (Programming Sequence Error)**.

### ✅ Giải pháp Kép

**Với OTA Updates sau này:**
Thêm dòng kiểm tra vào hàm `BSP_Flash_ProgramBuffer` (file `weact_stm32f446_Flash.c`). Nếu từ (word) chuẩn bị ghi là `0xFFFFFFFFU` thì sẽ bỏ qua lệnh ghi `HAL_FLASH_Program`.
Động thái này đảm bảo lúc MCUBoot swap firmware mới từ Secondary sang Primary Slot, nó sẽ không "ghi bẩn" vùng trailer (không ép Hardware tính ECC thừa), giúp hàm `dfu_confirm()` của App chạy an toàn vì Flash thực sự vẫn đang ở trạng thái erased.

**Với nạp trực tiếp qua cáp ST-Link:**
Vì phần mềm firmware "gốc" nạp bằng tay vào thẳng Primary Slot đã là bản ổn định 100%, ta không cần phải bắt App tự xác nhận (confirm) nữa.
Sử dụng cờ `--confirm` trong câu lệnh `imgtool` để ghi thẳng `0x01` vào file `.bin` từ máy tính. Trình nạp sẽ nạp `0x01` xuống thẳng Flash, giúp vô hiệu hóa toàn bộ vấn đề lỗi ghi đè.

```bash
# Lệnh imgtool chuẩn cho nạp dây trực tiếp (ST-Link):
python imgtool.py sign -k signing_key.pem --align 4 -v 1.0.0+0 -H 0x200 --pad-header -S 0x20000 --pad --confirm -R 0xff --max-align 8 build\MyCProject.bin build\app_signed.bin
```

---
*Tài liệu này đánh dấu quá trình hoàn thiện kiến trúc nền tảng Bootloader (MCUBoot) ổn định dành cho dự án của bạn.*
