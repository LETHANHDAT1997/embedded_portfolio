# 🏗️ Architecture Review & MCU Portability Analysis

## 1. Tổng quan kiến trúc hiện tại

```mermaid
graph TD
    subgraph APP["Application Layer"]
        A1["BareMetal_Test"]
        A2["FreeRTOS_Test"]
        A3["BootLoader_Test"]
    end

    subgraph SVC["Services Layer"]
        S1["Radio_Module"]
        S2["RFID_Module"]
        S3["SDCard_Drive"]
        S4["USB_Drive"]
        S5["Orientation_Sensor"]
    end

    subgraph DEV["Devices Layer"]
        D1["RF24L01"]
        D2["RC522"]
        D3["MPU6050"]
        D4["DHT22"]
        D5["HMC5883L / QMC5883L"]
    end

    subgraph MID["Middlewares"]
        M1["FatFs"]
        M2["Microrl"]
        M3["MCUBoot"]
        M4["TinyCrypt"]
    end

    subgraph PLAT["Platform Layer (STM32F4)"]
        P1["BSP: WeAct_STM32446"]
        P2["STM32F4xx_HAL_Driver"]
        P3["CMSIS"]
        P4["FreeRTOS"]
        P5["USB Host Library"]
    end

    subgraph SYS["System Startup"]
        SS1["Startup_Config"]
        SS2["System_Manager"]
    end

    subgraph LIB["Libraries"]
        L1["LibMath"]
        L2["LibUtility"]
    end

    APP --> SVC
    APP --> SYS
    SVC --> DEV
    SVC --> MID
    DEV --> PLAT
    SYS --> PLAT
    MID --> PLAT
```

---

## 2. Điểm mạnh hiện tại ✅

| # | Điểm mạnh | Chi tiết |
|---|-----------|----------|
| 1 | **Phân tầng rõ ràng** | 7 layer riêng biệt với trách nhiệm được phân chia hợp lý |
| 2 | **Feature toggle tốt** | Hệ thống `USE_*` flags trong `build_config.cmake` cho phép bật/tắt module mà không sửa code |
| 3 | **BSP tách board** | BSP nằm riêng theo board (`WeAct_STM32446`) - dễ thêm board mới |
| 4 | **Driver Wrapper pattern** | `RF24L01_Wrapper.h` tách phần HAL-dependent ra khỏi driver logic chính |
| 5 | **GPIO Callback system** | `BSP_GPIO_SetCallback()` cho phép decouple ISR khỏi application logic |
| 6 | **Flash abstraction tốt** | `BSP_Flash_DeviceInfo` descriptor pattern rất hay - dễ mở rộng cho chip mới |
| 7 | **Conditional compilation** | `#ifdef STM32F446xx` trong code, `#ifdef USE_FREERTOS` tách logic RTOS |
| 8 | **Toolchain portability** | CMake detect OS (Linux/Windows/macOS) để chọn toolchain |

---

## 3. Các điểm cần cải thiện 🔧

### 3.1. Hardcode board name ở quá nhiều nơi

> [!WARNING]
> Đây là vấn đề lớn nhất khi chuyển MCU. Tên `WeAct_STM32446` và `STM32F4` xuất hiện khắp nơi dưới dạng literal path.

**Các file bị ảnh hưởng:**

| File | Vấn đề |
|------|--------|
| [platform/CMakeLists.txt](file:///d:/R_And_D/STM32_Project_Structure/platform/CMakeLists.txt) | 56 dòng hardcode path `STM32F4/...` |
| [system_startup/Startup_Config/CMakeLists.txt](file:///d:/R_And_D/STM32_Project_Structure/system_startup/Startup_Config/CMakeLists.txt#L5-L6) | Hardcode `WeAct_STM32446/src/startup_stm32f446xx.s` |
| [gcc-arm-none-eabi.cmake](file:///d:/R_And_D/STM32_Project_Structure/enviroment/cmake_config/gcc-arm-none-eabi.cmake#L26-L29) | Hardcode `WeAct_STM32446` cho linker script |
| [gcc-arm-none-eabi.cmake](file:///d:/R_And_D/STM32_Project_Structure/enviroment/cmake_config/gcc-arm-none-eabi.cmake#L104) | Hardcode `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16` |

**Ví dụ cụ thể** - khi chuyển sang STM32H5 (Cortex-M33), bạn sẽ phải sửa:
```diff
# gcc-arm-none-eabi.cmake
- set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
+ set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard")
```

### 3.2. Thiếu HAL Abstraction Layer (HAL Interface)

> [!IMPORTANT]
> Đây là điểm yếu cốt lõi cho portability. Các layer trên **trực tiếp gọi BSP functions cụ thể** mà không đi qua một interface chung.

**Vấn đề trong** [system_manager.c](file:///d:/R_And_D/STM32_Project_Structure/system_startup/System_Manager/src/system_manager.c):
```c
// ❌ system_manager.c gọi trực tiếp BSP functions của WeAct_STM32446
BSP_SystemClock_Config();  // → Hàm này chỉ tồn tại cho WeAct board
BSP_GPIO_Init();
BSP_USART1_Init();         // → Hardcode USART1, chip khác có thể dùng LPUART1
BSP_I2C1_Init();           // → Hardcode I2C1
BSP_SPI1_Init();           // → Hardcode SPI1
BSP_USB_HOST_Init();       // → STM32H5 dùng USB khác hoàn toàn
BSP_TIM14_Init();          // → TIM14 không tồn tại trên tất cả các chip
```

**Vấn đề**: Khi chuyển sang STM32H5, bạn phải sửa trực tiếp `system_manager.c` - một file đáng lẽ không nên biết về hardware.

### 3.3. `platform_support.h` quá mỏng, không phải là true abstraction

```c
// ❌ Hiện tại chỉ là redirect, không phải interface
#ifdef STM32F446xx
    #include "weact_stm32446.h"    // Expose TOÀN BỘ BSP API
    #include "usbh_core.h"         // Hardcode USB Host
    #include "usbh_msc.h"
    #include "usb_host.h"
#endif
```

Mọi file include `platform_support.h` đều **thấy** toàn bộ `weact_stm32446.h` (757 dòng) → tạo ra coupling rất chặt.

### 3.4. Device drivers trực tiếp depend vào HAL types

**Trong** [RF24L01_Wrapper.h](file:///d:/R_And_D/STM32_Project_Structure/devices/RF24L01/inc/RF24L01_Wrapper.h):
```c
#ifdef STM32F446xx
#include "platform_support.h"
extern SPI_HandleTypeDef hspi1;     // ❌ STM32 HAL type lộ ra ngoài device layer
#define POINTER_TO_SPI_HANDLE_NRF24L01P  &hspi1
```

Khi chuyển sang STM32H5, `SPI_HandleTypeDef` vẫn tồn tại nhưng cấu trúc internal khác. Quan trọng hơn, `hspi1` là biến global thuộc BSP, device driver không nên biết.

### 3.5. `system_manager.c` vi phạm nguyên tắc Open-Closed

```c
// ❌ Mỗi khi thêm/bớt peripheral, phải sửa system_manager.c
if( BSP_I2C1_Init() == false ) { ... }
if( BSP_SPI1_Init() == false ) { ... }
if( BSP_USB_HOST_Init() == false ) { ... }
if( BSP_TIM14_Init() == false ) { ... }
```

Nên dùng **Init Table pattern** để System Manager không cần biết có bao nhiêu peripheral.

### 3.6. Compiler flags hardcoded cho Cortex-M4

[gcc-arm-none-eabi.cmake](file:///d:/R_And_D/STM32_Project_Structure/enviroment/cmake_config/gcc-arm-none-eabi.cmake#L104) hardcode:
```cmake
-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard
```

STM32H5 dùng Cortex-M33, cần flags hoàn toàn khác: `-mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -march=armv8-m.main+dsp+fp`

### 3.7. Startup code & Linker scripts không có cơ chế chọn tự động

[Startup_Config/CMakeLists.txt](file:///d:/R_And_D/STM32_Project_Structure/system_startup/Startup_Config/CMakeLists.txt) hardcode:
```cmake
WeAct_STM32446/src/startup_stm32f446xx.s
WeAct_STM32446/src/system_stm32f4xx.c
```

Không có điều kiện `if(MCU_FAMILY ...)` để chọn startup file phù hợp.

---

## 4. Đánh giá mức độ sẵn sàng chuyển MCU ⚡

### Portability Scorecard: STM32F4 → STM32H5

| Thành phần | Sẵn sàng? | Mức thay đổi | Ghi chú |
|-----------|-----------|-------------|---------|
| `application/` | 🟡 Tạm | Nhỏ | Nếu không import BSP trực tiếp thì OK |
| `services/` | 🟢 Tốt | Không đổi | `radio_module.h` interface clean, không depend HAL |
| `devices/` | 🟡 Tạm | Trung bình | Wrapper pattern đúng hướng nhưng cần thêm `#elif STM32H5xx` cho mỗi wrapper |
| `libraries/` | 🟢 Tốt | Không đổi | Pure algorithm, hardware-independent |
| `middlewares/` | 🟢 Tốt | Nhỏ | MCUBoot/FatFs có porting layer riêng |
| `platform/` | 🔴 Nặng | Viết lại 80% | Cần tạo folder `STM32H5/` + BSP mới hoàn toàn |
| `system_startup/` | 🔴 Nặng | Viết lại 60% | Startup file, linker, system_manager đều hardcode |
| `enviroment/cmake_config/` | 🔴 Nặng | Sửa nhiều | Compiler flags, linker script path, MCU family logic |

### Ước tính effort chuyển sang STM32H5

Với kiến trúc **hiện tại**: phải sửa **~15-20 files** trải đều trên 4-5 layers.

Với kiến trúc **cải thiện** (xem phần 5): chỉ cần tạo thêm files mới trong `platform/STM32H5/` và sửa `build_config.cmake`.

---

## 5. Đề xuất cải thiện – Roadmap cụ thể

### 5.1. Tạo MCU Config Map trong CMake (Ưu tiên: 🔴 Cao)

Thêm file `enviroment/cmake_config/mcu_config.cmake`:

```cmake
# ─── MCU Configuration Map ───
if(MCU_FAMILY STREQUAL "STM32F446xx")
    set(MCU_SERIES       "STM32F4")
    set(MCU_CORE         "cortex-m4")
    set(MCU_FPU          "fpv4-sp-d16")
    set(MCU_FLOAT_ABI    "hard")
    set(MCU_ARCH_FLAGS   "")
    set(MCU_BOARD        "WeAct_STM32446")
    set(FREERTOS_PORT    "GCC/ARM_CM4F")
    set(STARTUP_ASM      "startup_stm32f446xx.s")
    set(SYSTEM_INIT_C    "system_stm32f4xx.c")

elseif(MCU_FAMILY STREQUAL "STM32H563xx")
    set(MCU_SERIES       "STM32H5")
    set(MCU_CORE         "cortex-m33")
    set(MCU_FPU          "fpv5-sp-d16")
    set(MCU_FLOAT_ABI    "hard")
    set(MCU_ARCH_FLAGS   "-march=armv8-m.main+dsp+fp")
    set(MCU_BOARD        "Nucleo_STM32H563")
    set(FREERTOS_PORT    "GCC/ARM_CM33_NTZ/non_secure")
    set(STARTUP_ASM      "startup_stm32h563xx.s")
    set(SYSTEM_INIT_C    "system_stm32h5xx.c")

else()
    message(FATAL_ERROR "Unsupported MCU_FAMILY: ${MCU_FAMILY}")
endif()
```

Sau đó sửa `gcc-arm-none-eabi.cmake` thành:
```cmake
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mcpu=${MCU_CORE} -mfpu=${MCU_FPU} -mfloat-abi=${MCU_FLOAT_ABI} ${MCU_ARCH_FLAGS}")
```

### 5.2. Cấu trúc `platform/` theo MCU_SERIES tự động (Ưu tiên: 🔴 Cao)

```
platform/
├── CMakeLists.txt              ← Dùng ${MCU_SERIES} để chọn subfolder
├── STM32F4/
│   ├── BSP/WeAct_STM32446/
│   ├── STM32F4xx_HAL_Driver/
│   ├── CMSIS/
│   └── RTOS/
└── STM32H5/                    ← Thêm folder mới, không sửa gì cũ
    ├── BSP/Nucleo_STM32H563/
    ├── STM32H5xx_HAL_Driver/
    ├── CMSIS/
    └── RTOS/
```

Sửa `platform/CMakeLists.txt` để dùng biến:
```cmake
# Thay vì hardcode STM32F4/STM32F4xx_HAL_Driver/Src/...
file(GLOB_RECURSE HAL_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/${MCU_SERIES}/${MCU_SERIES}xx_HAL_Driver/Src/*.c"
)
# Hoặc dùng danh sách rõ ràng theo ${MCU_SERIES}
```

### 5.3. Tạo BSP Interface Header chuẩn (Ưu tiên: 🟡 Trung bình)

Thay vì `platform_support.h` expose toàn bộ BSP header cụ thể, tạo một **bsp_interface.h** chuẩn hoá:

```c
// platform/bsp_interface.h  ← Interface chung cho MỌI board
#ifndef BSP_INTERFACE_H
#define BSP_INTERFACE_H

#include <stdint.h>
#include <stdbool.h>

/* ── System ── */
bool BSP_System_Init(void);          // Thay cho BSP_SystemClock_Config + BSP_GPIO_Init
void BSP_System_Reset(void);
uint32_t BSP_GetTick_ms(void);
void BSP_Delay_ms(uint32_t ms);

/* ── UART/Debug Console ── */
typedef struct BSP_UART_Handle BSP_UART_Handle;  // Opaque handle
bool BSP_Console_Init(void);
void BSP_Console_Print(const char* str);

/* ── SPI ── */
typedef struct BSP_SPI_Handle BSP_SPI_Handle;    // Opaque handle
bool BSP_SPI_Init(uint8_t port_id);
bool BSP_SPI_Transfer(uint8_t port_id, uint8_t *tx, uint8_t *rx, uint16_t len);

/* ── I2C ── */
bool BSP_I2C_Init(uint8_t port_id);
bool BSP_I2C_Write(uint8_t port_id, uint8_t addr, uint8_t *data, uint16_t len);
bool BSP_I2C_Read(uint8_t port_id, uint8_t addr, uint8_t *data, uint16_t len);

/* ── GPIO ── */
typedef void (*BSP_GPIO_Callback_t)(void);
void BSP_GPIO_Write(uint16_t pin_id, bool state);
bool BSP_GPIO_Read(uint16_t pin_id);
void BSP_GPIO_RegisterCallback(uint16_t pin_id, BSP_GPIO_Callback_t cb);

/* ── Flash ── */
// (Giữ nguyên BSP_Flash_DeviceInfo pattern hiện tại - rất tốt rồi!)

#endif
```

Mỗi BSP board implement interface này. `system_manager.c` chỉ gọi `BSP_System_Init()`, không cần biết bên trong init bao nhiêu peripheral.

### 5.4. Device Wrapper dùng function pointers thay ifdef (Ưu tiên: 🟡 Trung bình)

```c
// devices/RF24L01/inc/RF24L01_HAL.h ← Hardware abstraction cho driver
typedef struct {
    bool (*spi_transfer)(uint8_t *tx, uint8_t *rx, uint16_t len);
    void (*cs_low)(void);
    void (*cs_high)(void);
    void (*ce_low)(void);
    void (*ce_high)(void);
    void (*delay_us)(uint32_t us);
} RF24L01_HAL_t;

// Driver init nhận HAL interface, không cần biết platform
void RF24L01_Init(const RF24L01_HAL_t *hal);
```

BSP cung cấp implementation:
```c
// platform/STM32F4/BSP/WeAct_STM32446/src/rf24l01_hal_impl.c
static const RF24L01_HAL_t rf24l01_hal_stm32f4 = {
    .spi_transfer = weact_spi1_transfer,
    .cs_low       = weact_spi1_cs_low,
    .cs_high      = weact_spi1_cs_high,
    .ce_low       = weact_spi1_ce_low,
    .ce_high      = weact_spi1_ce_high,
    .delay_us     = weact_delay_us,
};
```

### 5.5. Init Table cho System Manager (Ưu tiên: 🟢 Thấp)

```c
// system_manager.c
typedef struct {
    const char *name;
    bool (*init_fn)(void);
    SystemInitState_e error_code;
} SystemInitEntry_t;

static const SystemInitEntry_t init_table[] = {
    { "SystemClock",  BSP_SystemClock_Config,  SYSTEM_INIT_CLOCK_ERROR },
    { "GPIO",         BSP_GPIO_Init,           SYSTEM_INIT_GPIO_ERROR  },
    { "USART1",       BSP_USART1_Init,         SYSTEM_INIT_USART_ERROR },
    // ... thêm/bớt entries mà không sửa logic init
};

SystemInitState_e System_Manager_Init(void) {
    for (size_t i = 0; i < ARRAY_SIZE(init_table); i++) {
        if (!init_table[i].init_fn()) {
            LOG_ERROR("%s Init Failed!", init_table[i].name);
            return init_table[i].error_code;
        }
        LOG_INFOR("%s Init OK", init_table[i].name);
    }
    return SYSTEM_INIT_SUCCESS_STATE;
}
```

---

## 6. Kiến trúc mục tiêu – Sau cải thiện

```mermaid
graph TD
    subgraph APP["Application (Không đổi)"]
        A["main.c / Application_Process.c"]
    end

    subgraph SVC["Services (Không đổi)"]
        S["Radio / RFID / SDCard / USB"]
    end

    subgraph DEV["Devices (Cải thiện)"]
        DI["RF24L01_HAL.h (Interface)"]
        D["RF24L01.c (Logic)"]
    end

    subgraph MID["Middlewares (Không đổi)"]
        MW["FatFs / MCUBoot / Microrl"]
    end

    subgraph IFACE["🆕 BSP Interface Layer"]
        BSP_IF["bsp_interface.h"]
    end

    subgraph PLAT_F4["Platform: STM32F4"]
        PF4["WeAct_STM32446 BSP<br/>STM32F4xx HAL<br/>FreeRTOS CM4F"]
    end

    subgraph PLAT_H5["Platform: STM32H5"]
        PH5["Nucleo_H563 BSP<br/>STM32H5xx HAL<br/>FreeRTOS CM33"]
    end

    subgraph CMAKE["🆕 MCU Config Map"]
        CM["mcu_config.cmake<br/>Tự động chọn MCU_SERIES, MCU_CORE,<br/>MCU_BOARD, linker, startup"]
    end

    APP --> SVC
    SVC --> DEV
    DEV --> DI
    DI --> BSP_IF
    SVC --> MID
    BSP_IF --> PLAT_F4
    BSP_IF --> PLAT_H5
    CMAKE -.->|build time select| PLAT_F4
    CMAKE -.->|build time select| PLAT_H5

    style IFACE fill:#FFE4B5,stroke:#FF8C00,stroke-width:2px
    style CMAKE fill:#E8F5E9,stroke:#4CAF50,stroke-width:2px
```

### Lưu đồ chuyển MCU sau cải thiện

```
Bước 1: Sửa build_config.cmake
         MCU_FAMILY = "STM32H563xx"

Bước 2: Tạo platform/STM32H5/BSP/MyBoard/
         Implement bsp_interface.h cho board mới

Bước 3: Build → Done ✅
         (Không sửa application, services, devices, libraries, middlewares)
```

---

## 7. Bảng so sánh trước/sau

| Tiêu chí | Hiện tại | Sau cải thiện |
|----------|---------|---------------|
| Số file phải sửa khi đổi MCU | ~15-20 files | 1 file config + tạo BSP mới |
| `system_manager.c` biết gì | Tên cụ thể từng peripheral | Chỉ gọi `BSP_System_Init()` |
| Device driver depend | `SPI_HandleTypeDef` (HAL type) | Function pointer interface |
| Compiler flags | Hardcode Cortex-M4 | Biến `${MCU_CORE}`, `${MCU_FPU}` |
| Thêm board mới | Copy+sửa file cũ | Chỉ tạo folder BSP mới |
| Linker script path | Hardcode trong cmake | `${MCU_BOARD}/src/${LINKER_FILE}` |

---

## 8. Thứ tự hành động đề xuất

| # | Hành động | Ưu tiên | Lý do |
|---|-----------|---------|-------|
| 1 | Tạo `mcu_config.cmake` | 🔴 Cao | Nền tảng cho mọi thay đổi khác |
| 2 | Sửa `gcc-arm-none-eabi.cmake` dùng biến | 🔴 Cao | Compiler flags sai = build fail |
| 3 | Sửa `platform/CMakeLists.txt` dùng `${MCU_SERIES}` | 🔴 Cao | Cho phép thêm `STM32H5/` folder |
| 4 | Sửa `Startup_Config/CMakeLists.txt` dùng biến | 🔴 Cao | Startup/linker khác nhau mỗi chip |
| 5 | Thiết kế `bsp_interface.h` | 🟡 Trung bình | Decouple system_manager khỏi BSP cụ thể |
| 6 | Refactor device wrapper dùng function pointers | 🟡 Trung bình | Decouple devices khỏi HAL types |
| 7 | Init Table pattern cho system_manager | 🟢 Thấp | Nice-to-have, giảm boilerplate |

> [!TIP]
> Bước 1-4 có thể hoàn thành **trong cùng 1 ngày** mà không ảnh hưởng đến code C hiện tại (chỉ sửa CMake). Đây là quick win lớn nhất.
>
> Bước 5-7 cần sửa C code, nên làm incrementally khi có thời gian hoặc khi thực sự cần port sang MCU mới.
