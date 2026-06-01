# 🏗️ Embedded Portfolio: Layered Software Architecture Suite (RTOS-Based)

[![Platform Agnostic](https://img.shields.io/badge/Platform-MCU%20Agnostic-blue.svg?style=flat-square)](#-t%E1%BA%A7ng-2-platform-layer-platform)
[![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green.svg?style=flat-square)](https://www.freertos.org)
[![CMake](https://img.shields.io/badge/CMake-Build%20System-orange.svg?style=flat-square)](#-quy-tr%C3%ACnh-bi%C3%AAn-d%E1%BB%8Bch-v%C3%A0-n%E1%BA%A1p-ch%C6%B0%C6%A1ng-tr%C3%ACnh-build--flash)
[![Python Config](https://img.shields.io/badge/Python-GUI%20Tools-blueviolet.svg?style=flat-square)](#%C4%91i-k%C3%A8m-b%E1%BB%99-c%C3%B4ng-c%E1%BB%A5-host-pc-tools)

Dự án này trình bày một **Kiến trúc Phần Mềm Nhúng Phân Lớp chuyên nghiệp (Production-Ready Layered Firmware Architecture)** chạy trên nền tảng hệ điều hành thời gian thực (RTOS). 

Mục tiêu cốt lõi của thiết kế này là giải quyết bài toán lớn nhất của phát triển phần mềm nhúng truyền thống: **Khớp nối chặt chẽ với phần cứng (Hard hardware coupling)**. Bằng cách tách biệt tuyệt đối giữa các tầng logic ứng dụng, dịch vụ hệ thống, giao thức, trình điều khiển ngoại vi và phần cứng vật lý, kiến trúc mang lại khả năng di động phần cứng (MCU Portability) vượt trội, tính mô-đun hóa cao, dễ viết Unit Test và tối ưu hóa hiệu quả làm việc nhóm trong các dự án nhúng quy mô công nghiệp.

---

## 🗺️ Bản Đồ Kiến Trúc Phân Lớp (Layered Diagram)

Sơ đồ dưới đây mô tả luồng tương tác một chiều từ tầng ứng dụng cấp cao xuống phần cứng vật lý, cùng sự hỗ trợ xuyên suốt của tầng tiện ích độc lập:

![Layered Architecture](Document/stm32_project_layered_architecture.png)

---

## 🧱 Phân Tích Chi Tiết 6 Tầng Kiến Trúc Hệ Thống (Detailed Architecture Layers)

Mã nguồn của dự án được tổ chức vật lý cực kỳ khoa học, phản ánh chính xác mô hình kiến trúc phân lớp ở sơ đồ trên:

### 💻 Tầng 6: UI/UX & Host Applications (`Tools/`)
Tầng này chạy trên máy chủ (Host PC), đóng vai trò cấu hình hệ thống, giám sát trạng thái thời gian thực và đóng gói phần mềm an toàn.
* **GUI Configurator (`Tools/Generate_CMake/`)**: Ứng dụng Python Tkinter trực quan, cho phép kỹ sư lựa chọn mô-đun, thuật toán và tự động sinh file cấu hình CMake (`build_config.cmake`) mà không cần thay đổi mã nguồn hệ thống.
* **Serial Log Monitor (`Tools/Serial_Log/`)**: Công cụ GUI thu nhận, lọc và lưu trữ luồng dữ liệu nhật ký (Debug Log) từ thiết bị gửi lên qua UART với hiệu năng cao.
* **Firmware Secure Signer (`Tools/FirmwareSecure/`)**: Công cụ CLI thực hiện đóng gói, ký chữ ký số và mã hóa firmware nhị phân trước khi truyền tải xuống thiết bị.

### 🚀 Tầng 5: Application Layer (`application/`)
Tầng chứa logic nghiệp vụ chính (Business Logic) của thiết bị. Tầng này **hoàn toàn cách ly** khỏi phần cứng trực tiếp, giao tiếp với các tầng dưới thuần túy thông qua các API dịch vụ ở Tầng 4.
* **FreeRTOS_Test/**: Ứng dụng chạy đa nhiệm thời gian thực phối hợp nhiều tiến trình song song (lấy mẫu cảm biến, xử lý CLI, ghi log dữ liệu).
* **BootLoader_TinyCrypt_Test/**: Hệ thống Bootloader an toàn thực thi việc phân tích gói tin, xác thực chữ ký số và giải mã firmware.
* **BareMetal_Test/**: Ứng dụng chạy trên cấu trúc Super-loop truyền thống dành cho kiểm thử tối giản hoặc hệ thống siêu tiết kiệm năng lượng.

### 🛠️ Tầng 4: Service Layer & System Startup (`services/`, `system_startup/`)
Đóng vai trò quản lý tài nguyên hệ thống, điều phối trạng thái hoạt động và đóng gói các thuật toán dịch vụ mức cao để cung cấp API sạch sẽ cho Tầng 5.
* **System Startup & Manager (`system_startup/`)**: Chứa mã nguồn khởi động ban đầu, cấu hình clock, định nghĩa vùng nhớ Linker Script và quản lý quá trình chuyển dịch Vector Table khi khởi chạy ứng dụng (`System_Manager`, `System_Boot`).
* **Orientation Sensor Service (`services/Orientation_Sensor/`)**: Phối hợp hoạt động của các driver cảm biến góc, thực hiện tính toán góc nghiêng thông qua bộ lọc số.
* **Cryptographic Service (`services/SHA256_ECDSA_P256_AES_128_CCM_Encryption/`)**: Dịch vụ bảo mật lõi cung cấp API băm dữ liệu cuốn chiếu (streaming hash), xác minh chữ ký số và giải mã dữ liệu theo tiêu chuẩn mật mã học.
* **Storage Services (`services/SDCard_Drive/`, `services/USB_Drive/`)**: Quản lý lưu trữ, ghi tệp log và giao tiếp tệp tin hệ thống.
* **RFID & Wireless Services (`services/RFID_Module/`, `services/Radio_Module/`)**: Đóng gói logic định danh thẻ từ và quản lý giao thức truyền thông không dây.

### 🧩 Tầng 3: Middlewares & Device Drivers (`middlewares/`, `devices/`)
Tầng trung gian xử lý các giao thức chuẩn và trực tiếp điều khiển linh kiện ngoại vi:
* **Middlewares (`middlewares/`)**: Các thư viện bổ trợ độc lập phần cứng:
  * `Microrl`: Trình thông dịch CLI (Command Line Interface) giúp gõ lệnh UART tương tác trực tiếp.
  * `TinyCrypt`: Thư viện mã hóa tối giản dành riêng cho hệ thống nhúng giới hạn tài nguyên RAM/Flash.
  * `FatFs`: Hệ điều hành tệp tin FAT phục vụ lưu trữ thẻ nhớ ngoài.
* **Device Drivers (`devices/`)**: Các driver vật lý điều khiển trực tiếp IC cảm biến ngoại vi (`DHT22`, `MPU6050`, `RC522`, `RF24L01`...). **Điểm đặc biệt**: Các driver này giao tiếp với vi điều khiển thông qua **Platform APIs** (các giao tiếp trừu tượng SPI, I2C, UART, GPIO) ở Tầng 2, đảm bảo bản thân driver hoàn toàn độc lập, không bị ràng buộc vào thanh ghi của bất kỳ dòng chip cụ thể nào.

### 🔌 Tầng 2: Platform Layer (`platform/`)
**Lớp cách ly phần cứng vật lý tối cao**. Đây là nơi duy nhất chứa các thư viện cấu hình thanh ghi, SDK của nhà sản xuất vi điều khiển (như HAL, CMSIS), nhân RTOS Kernel, và cấu hình chân vật lý của bo mạch (BSP - Board Support Package).
* Toàn bộ mã nguồn phụ thuộc vào dòng vi điều khiển cụ thể (như dòng chip Cortex-M4 hiện có trong dự án) được đóng gói gọn gàng ở đây. Khi thay thế sang dòng chip khác (ví dụ: STM32 sang NXP, ESP32, hay RISC-V), **chỉ có duy nhất Platform Layer cần được thay đổi/cấu hình lại**, toàn bộ mã nguồn của các tầng 3, 4, 5, 6 và Tầng Tiện ích giữ nguyên vẹn 100%.

### 📐 Tầng Tiện ích: Utility & Helper Libraries (`libraries/`)
Các thư viện toán học và cấu trúc dữ liệu thuần C, **100% độc lập với bất kỳ phần cứng hay hệ điều hành nào**.
* **LibMath/**: Thuật toán lọc số phức tạp (Kalman Filter, Madgwick Filter), bộ điều khiển phản hồi vòng kín PID.
* **LibUtility/**: Cấu trúc hàng đợi vòng (`Ring_Buffer`), đo thời gian thực thi tác vụ nhúng (`Elapsed_Time`).
* Nhờ sự cô lập tuyệt đối, tầng này cực kỳ dễ dàng được tích hợp vào các công cụ Unit Test chạy trực tiếp trên máy tính.

---

## 🛠️ Phân Tích Điểm Mạnh Của Kiến Trúc (Architectural Advantages)

Áp dụng mô hình kiến trúc phân lớp này mang lại các giá trị kỹ thuật to lớn cho một hệ thống nhúng chuyên nghiệp:

### 1. Loose Coupling (Khớp nối lỏng) & Tính Mô-đun Hóa Cao
* **Vấn đề của code truyền thống (Spaghetti Code)**: Code đọc cảm biến trộn lẫn với code ứng dụng chính. Khi đổi cảm biến hoặc giao tiếp vật lý, toàn bộ mã nguồn ứng dụng bị ảnh hưởng và dễ sinh lỗi dây chuyền.
* **Giải pháp của kiến trúc này**: Phân tách tuyệt đối giữa Trình điều khiển (Tầng 3) và Dịch vụ nghiệp vụ (Tầng 4). 
  * *Ví dụ thực tế*: Nếu bạn cần thay đổi linh kiện cảm biến IMU từ dòng giao tiếp I2C sang một linh kiện giao tiếp SPI, bạn chỉ cần tạo driver cho linh kiện đó trong tầng `devices/` tuân thủ các API giao tiếp Platform. Dịch vụ tính toán góc `Orientation_Sensor Service` và logic ứng dụng ở Tầng 5 **hoàn toàn giữ nguyên**, không cần chỉnh sửa hay biên dịch lại.

### 2. MCU Portability (Tính di động linh hoạt phần cứng)
* **Khả năng cách ly tuyệt vời**: Việc cô lập hoàn toàn SDK của nhà sản xuất chíp (HAL/CMSIS/Clock) vào trong `platform/` tạo ra một rào chắn vững chắc.
* **Ý nghĩa thực tiễn**: Trong bối cảnh thay đổi phần cứng hoặc tối ưu hóa chi phí sản xuất, việc chuyển đổi dòng vi điều khiển này sang dòng vi điều khiển của hãng khác chỉ đòi hỏi kỹ sư cập nhật Platform Layer ở Tầng 2 (tái lập cấu hình các ngoại vi SPI, I2C, GPIO). Toàn bộ logic ứng dụng đa nhiệm FreeRTOS, giải thuật toán học lọc số, cấu trúc bảo mật... vẫn hoạt động mượt mà không tốn một giờ tái cấu trúc nào.

### 3. Hardware-Independent Testability (Khả năng kiểm thử độc lập phần cứng)
* **Bài toán kiểm thử nhúng**: Việc chạy Unit Test trên bo mạch thật luôn khó khăn vì cần cắm mạch nạp và đo đạc phần cứng vật lý.
* **Khả năng giải quyết**: Nhờ tách biệt phần thuật toán toán học (lọc Kalman, Madgwick, bộ PID, Ring Buffer) vào tầng `libraries/` thuần C độc lập, bạn có thể dễ dàng liên kết các file này vào các framework Unit Test của Host PC (như Unity, GoogleTest) để mô phỏng và test giải thuật toán học trực tiếp trên máy tính mà không cần bất kỳ bo mạch phần cứng nào. Điều này nâng cao độ tin cậy của thuật toán lên mức tối đa.

### 4. Developer Scalability & CI/CD Ready (Khả năng phát triển song song & Tự động hóa)
* **Làm việc song song hiệu quả**: Cấu trúc phân lớp rõ ràng cho phép phân chia công việc cực kỳ mạch lạc. Kỹ sư phần cứng tập trung hoàn thiện Platform (Tầng 2), kỹ sư giải thuật tập trung tối ưu hóa các bộ lọc trong Utility (Tầng Tiện ích), kỹ sư ứng dụng tập trung viết State Machine ở App (Tầng 5), trong khi lập trình viên PC xây dựng công cụ cấu hình (Tầng 6). Không ai xâm phạm vùng code của ai, giảm thiểu xung đột Git (Conflict) đến mức tối thiểu.
* **Tích hợp CI/CD tự động**: Cấu trúc CMake độc lập của dự án cùng hệ thống script Python cấu hình (`Tools/`) giúp dự án dễ dàng tích hợp vào hệ thống tự động hóa Build & Test (như GitHub Actions, GitLab CI) trên các máy chủ đám mây Cloud.

---

## 📁 Cấu Trúc Thư Mục Ví Dụ

Dưới đây là cấu trúc tổ chức tệp tin thực tế của dự án:

```
Embedded_Portfolio/
├── application/                    # Tầng 5: Mã nguồn ứng dụng logic của người dùng
│   ├── BareMetal_Test/             # Ứng dụng không sử dụng hệ điều hành RTOS (Super-loop)
│   ├── BootLoader_TinyCrypt_Test/  # Ứng dụng kiểm thử Secure Bootloader mã hóa
│   ├── FreeRTOS_Test/              # Ứng dụng đa nhiệm FreeRTOS
│   └── CMakeLists.txt              # Cấu hình build cho tầng Application
│
├── services/                       # Tầng 4: Các dịch vụ hệ thống mức cao
│   ├── Orientation_Sensor/         # Dịch vụ tính toán góc từ cảm biến IMU
│   ├── RFID_Module/                # Dịch vụ quản lý xác thực thẻ từ RFID
│   ├── Radio_Module/               # Dịch vụ quản lý gửi nhận vô tuyến nRF24
│   ├── SDCard_Drive/               # Dịch vụ lưu trữ tệp tin trên thẻ nhớ SD
│   ├── USB_Drive/                  # Dịch vụ kết nối lưu trữ USB MSC
│   └── CMakeLists.txt              # Cấu hình build cho tầng Services
│
├── system_startup/                 # Tầng 4: Khởi động & Quản lý hệ thống
│   ├── Startup_Config/             # Cấu hình clock hệ thống ban đầu, vector ngắt
│   ├── System_Manager/             # Điều phối trạng thái hệ thống và log
│   └── CMakeLists.txt              # Cấu hình build cho tầng Startup
│
├── devices/                        # Tầng 3: Driver vật lý các IC cảm biến/ngoại vi độc lập
│   ├── DHT22/                      # Cảm biến nhiệt độ - độ ẩm DHT22
│   ├── HMC5883L/                   # Cảm biến từ trường la bàn HMC5883L
│   ├── MPU6050/                    # Cảm biến gia tốc - góc quay MPU6050 (Gyro + Accel)
│   ├── QMC5883L/                   # Cảm biến la bàn số QMC5883L
│   ├── RC522/                      # Đầu đọc thẻ từ RFID-RC522 (SPI)
│   ├── RF24L01/                    # Module thu phát RF 2.4GHz nRF24L01
│   └── CMakeLists.txt              # Cấu hình build cho tầng Devices
│
├── middlewares/                    # Tầng 3: Các thư viện bổ trợ/hệ thống file/bảo mật
│   ├── FatFs/                      # Hệ điều hành tệp tin FAT (Generic FAT File System)
│   ├── MCUBoot/                    # Bộ nạp Bootloader an toàn cho MCU
│   ├── Microrl/                    # Thư viện CLI gõ lệnh UART tương tác trực tiếp
│   ├── TinyCrypt/                  # Thư viện mật mã hóa gọn nhẹ cho nhúng
│   └── CMakeLists.txt              # Cấu hình build cho tầng Middlewares
│
├── platform/                       # Tầng 2: Trừu tượng hóa phần cứng vật lý (HAL, RTOS Kernel)
│   └── [Target_MCU]/               # Mã nguồn cụ thể cho vi điều khiển mục tiêu (ví dụ: Cortex-M4)
│
├── libraries/                      # Tầng Tiện ích: Các thuật toán, cấu trúc dữ liệu thuần C
│   ├── LibMath/                    # Thuật toán bộ lọc Kalman, Madgwick, PID, Math Helper
│   ├── LibUtility/                 # Cấu trúc dữ liệu Ring Buffer, bộ đếm thời gian
│   └── CMakeLists.txt              # Cấu hình build cho tầng Utility Libraries
│
├── Tools/                          # Tầng 6: Các công cụ hỗ trợ phát triển (Python GUI & Shells)
│   ├── Generate_CMake/             # Bộ sinh file cấu hình CMake & giao diện cấu hình dự án
│   ├── Serial_Log/                 # Python GUI Serial Monitor thu nhận log thời gian thực
│   ├── FirmwareSecure/             # Python Script đóng gói, ký và mã hóa firmware
│   ├── install_deps.bat            # Script cài đặt tự động các thư viện Python (Win)
│   └── install_deps.sh             # Script cài đặt tự động các thư viện Python (Linux)
│
├── enviroment/                     # Cấu hình môi trường biên dịch & Toolchain
│   ├── Arm_GNU_Toolchain/          # Cấu hình Toolchain ARM GCC compiler
│   └── cmake_config/               # Các tệp kịch bản CMake cốt lõi toàn cục
│
├── Build_and_Run.sh                # Script Linux tự động chạy CMake và Build nhanh
└── CMakeLists.txt                  # Kịch bản CMake chính của toàn dự án (Root CMake)
```

---

## 🛠️ Quy Trình Biên Dịch Và Nạp Chương Trình (Build & Run)

Dự án hỗ trợ biên dịch đa nền tảng bằng hệ thống sinh CMake và trình biên dịch chéo GNU Toolchain.

### Biên dịch nhanh bằng Script tự động
1. Cấp quyền thực thi và chạy file **`Build_and_Run.sh`**:
   ```bash
   chmod +x Build_and_Run.sh
   ./Build_and_Run.sh
   ```
2. Dự án sẽ tự động kích hoạt tiến trình chạy CMake, giải quyết liên kết thư viện phụ thuộc của các lớp và biên dịch chương trình đầu ra thành các tệp nhị phân (`.bin`, `.hex`, `.elf`) sẵn sàng để nạp xuống bo mạch phần cứng.

### Biên dịch nhanh bằng tool Python
Hỗ trợ config dự án và biên dịch  dự án chỉ bằng một tool duy nhất bằng Python, với lợi thế chạy trên hầu hết các nền tảng Linux, Windows và MacOS mà không cần lo về khác biệt môi trường

![Build](Document/GUI_Generate.png)

### Serial Log
Trong các trường hợp không cần debug sâu đến mức độ phần cứng thì tool công cụ nhỏ để debug qua log mà không cần phải dùng đến các phần mềm chuyên sâu.

![Serial Log](Document/Serial_Log_GUI.png)

### Mã hóa firmware
Dành cho việc cần thiết khi muốn bảo về mã nguồn

![Secure Flash](Document/Encrypt_GUI.png)