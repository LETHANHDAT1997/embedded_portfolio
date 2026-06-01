# 🔧 Issue Fix – CMake Cross-Compilation Build Failure

> **Ngày:** 2026-05-18  
> **File bị ảnh hưởng:** [gcc-arm-none-eabi.cmake](file:///d:/R_And_D/STM32_Project_Structure/enviroment/cmake_config/gcc-arm-none-eabi.cmake)  
> **Trạng thái:** ✅ Đã sửa

---

## 1. Triệu chứng

Build thất bại với lỗi CMake:

```
CMake Error at enviroment/cmake_config/gcc-arm-none-eabi.cmake:78 (enable_language):
  The CMAKE_C_COMPILER:
    D:/.../enviroment/Arm_GNU_Toolchain/1331/bin/arm-none-eabi-gcc
  is not a full path to an existing compiler tool.
```

Compiler file thực tế **có tồn tại** (`arm-none-eabi-gcc.exe`), nhưng CMake báo không tìm thấy.

---

## 2. Nguyên nhân gốc (2 lỗi)

### Lỗi 1: `CMAKE_EXECUTABLE_SUFFIX` rỗng tại thời điểm include

File `gcc-arm-none-eabi.cmake` được **include** (không phải dùng như toolchain file) trong `CMakeLists.txt`:

```cmake
# CMakeLists.txt dòng 11
include("enviroment/cmake_config/gcc-arm-none-eabi.cmake")
```

Tại thời điểm `include()`, biến `CMAKE_EXECUTABLE_SUFFIX` **chưa được CMake khởi tạo** (biến này chỉ có sau `project()` hoặc `enable_language()`). Do đó:

```cmake
# Kết quả thực tế:
set(CMAKE_C_COMPILER "${TOOLCHAIN_PREFIX}-gcc${CMAKE_EXECUTABLE_SUFFIX}")
# → ".../arm-none-eabi-gcc"     ← THIẾU ".exe"
# → File không tồn tại trên Windows!
```

| Path CMake tạo ra | Tồn tại? |
|---|---|
| `arm-none-eabi-gcc` (không có `.exe`) | ❌ Không |
| `arm-none-eabi-gcc.exe` | ✅ Có |

### Lỗi 2: `CMAKE_TRY_COMPILE_TARGET_TYPE` đặt sau `enable_language()`

```cmake
# THỨ TỰ SAI:
enable_language(C CXX ASM)                          # Dòng 78 ← CMake test compiler ở đây
# ... (nhiều dòng khác) ...
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)   # Dòng 90 ← Quá muộn!
```

Khi `enable_language()` chạy, CMake tự động **compile + link** một chương trình test nhỏ. Nhưng `arm-none-eabi-gcc` là cross-compiler cho ARM, không thể link executable chạy trên Windows → CMake kết luận compiler không hợp lệ.

---

## 3. Giải thích `CMAKE_TRY_COMPILE_TARGET_TYPE`

> [!IMPORTANT]
> Đây là biến **bắt buộc** cho mọi cross-compilation setup trong CMake.

Khi gọi `enable_language()`, CMake kiểm tra compiler bằng cách:

1. Viết file test: `int main() { return 0; }`
2. **Compile** thành object file (`.o`)
3. **Link** thành executable

Bước 3 thất bại vì ARM cross-compiler không thể tạo `.exe` chạy trên Windows.

| Giá trị | CMake làm gì khi test | Kết quả cross-compile |
|---|---|---|
| `EXECUTABLE` *(mặc định)* | Compile → Link thành executable | ❌ Link thất bại |
| `STATIC_LIBRARY` | Compile → Đóng gói `.a` (bỏ qua link) | ✅ Thành công |

---

## 4. Cách sửa

### Fix 1: Tự xác định suffix theo OS

```diff
+# Xác định phần mở rộng thực thi theo hệ điều hành
+if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
+    set(TOOLCHAIN_SUFFIX ".exe")
+else()
+    set(TOOLCHAIN_SUFFIX "")
+endif()

-set(CMAKE_C_COMPILER   "${TOOLCHAIN_PREFIX}-gcc${CMAKE_EXECUTABLE_SUFFIX}")
+set(CMAKE_C_COMPILER   "${TOOLCHAIN_PREFIX}-gcc${TOOLCHAIN_SUFFIX}")
```

### Fix 2: Di chuyển `TRY_COMPILE` lên trước `enable_language()`

```diff
 set(CMAKE_BUILD_TYPE Release)

+# Phải đặt TRƯỚC enable_language() cho cross-compilation
+set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
+
 enable_language(C CXX ASM)

-# Dòng cũ ở vị trí sau enable_language() → quá muộn
-set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
```

---

## 5. Kết quả sau khi sửa

```
[100%] Linking C executable MyCProject.elf
Memory region         Used Size  Region Size  %age Used
             RAM:        9088 B       128 KB      6.93%
           FLASH:       64940 B     130560 B     49.74%
[100%] Built target MyCProject ✅
```

---

> [!TIP]
> **Bài học rút ra:**
> - Trong CMake cross-compilation, `CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY` luôn phải đặt **trước** `enable_language()` hoặc `project()`.
> - Không dùng `CMAKE_EXECUTABLE_SUFFIX` khi set compiler path trước `project()` — biến này chưa tồn tại tại thời điểm đó.
