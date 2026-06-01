# 🏗️ Layered Architecture Framework — Tài Liệu Kiến Trúc & Thiết Kế Kỹ Thuật

Tài liệu này mô tả chi tiết kiến trúc phân lớp (Layered Architecture) của dự án **Layered Architecture Framework**. Framework này được thiết kế để giải quyết bài toán code spaghetti, tăng tính tái sử dụng (Portability), độc lập phần cứng (Hardware Abstraction), hỗ trợ đa nhiệm (FreeRTOS) và đi kèm các công cụ cấu hình tự động.

---

## 🎯 Bối Cảnh & Mục Tiêu Thiết Kế

Trong phát triển phần mềm nhúng (Embedded Software Development) truyền thống, các dự án thường đối mặt với những thách thức lớn về cấu trúc và khả năng bảo trì:

* **Tình trạng mã nguồn thiếu cấu trúc (Spaghetti Code)**: 
  Khi quy mô dự án mở rộng, logic ứng dụng, giao thức truyền thông và các mã nguồn điều khiển phần cứng cấp thấp thường bị trộn lẫn. Điều này khiến việc cô lập lỗi (debugging) và phát triển tính năng mới trở nên cực kỳ phức tạp.

* **Khả năng tái sử dụng kém (Low Reusability)**: 
  Các driver ngoại vi thường bị gắn chặt (hardcoded) vào cấu hình phần cứng cụ thể của một vi điều khiển. Khi thay đổi nền tảng phần cứng, thay đổi chip hoặc cảm biến, kỹ sư thường phải viết lại phần lớn mã nguồn từ đầu.

* **Khó khăn trong việc cộng tác và mở rộng đội ngũ**: 
  Sự thiếu nhất quán trong tiêu chuẩn tổ chức thư mục và luồng dữ liệu khiến việc bàn giao dự án hoặc onboarding thành viên mới tốn nhiều thời gian và dễ phát sinh sai sót.

* **Thiếu công cụ cấu hình tự động hóa**: 
  Các cấu hình build, liên kết thư viện phụ thuộc và quản lý tài nguyên hệ thống thường phải thực hiện thủ công thông qua các file script biên dịch phức tạp, dễ xảy ra lỗi và thiếu giao diện trực quan.

**➡️ Mục tiêu của Framework:**
Xây dựng một kiến trúc phần mềm phân lớp chuẩn hóa, cung cấp giải pháp đồng bộ từ cấu trúc mã nguồn đến công cụ tự động hóa, giúp rút ngắn thời gian phát triển, đảm bảo tính di động cao và sẵn sàng làm nền tảng cho các sản phẩm thương mại chuyên nghiệp.

---

## 🧭 Triết Lý Thiết Kế & Nguyên Tắc Cốt Lõi

1. **Nguyên tắc phân lớp một chiều (One-Way Layer Dependency)**:
   * Tầng phía trên chỉ được phép gọi API của tầng ngay bên dưới hoặc các tầng thấp hơn.
   * Tuyệt đối không có chiều ngược lại (tầng dưới gọi tầng trên).
   * Các thư viện tiện ích (Utility Libraries) chạy xuyên suốt và được gọi ở bất kỳ tầng nào do tính chất độc lập phần cứng hoàn toàn.

2. **Tính di động độc lập phần cứng (Hardware Independence)**:
   * Toàn bộ mã nguồn driver cảm biến (`devices/`) và dịch vụ (`services/`) được viết tách biệt khỏi ngoại vi đăng ký của một MCU cụ thể.
   * Khi đổi chip điều khiển (ví dụ từ dòng STM32F4 sang STM32L4), kỹ sư chỉ cần sửa đổi cấu hình ở **Platform Layer**; tầng ứng dụng và dịch vụ hoàn toàn giữ nguyên.

3. **Cấu trúc Build Modular (Kiến trúc đóng gói module)**:
   * Thiết kế phân rã hệ thống thành các module độc lập, tự quản lý và đóng gói các phụ thuộc mã nguồn riêng.
   * Quá trình biên dịch và liên kết tài nguyên được tự động hóa hoàn toàn dựa trên các tính năng được lựa chọn, giúp tối ưu hóa dung lượng bộ nhớ (Footprint) bằng cách chỉ biên dịch các thành phần thực sự sử dụng.

---

## 🧱 Chi Tiết Phân Lớp: Đã Có (Implemented) & Kế Hoạch Tiếp Theo (Roadmap)

Dưới đây là bảng phân tích chi tiết của 6 tầng chức năng, tầng thư viện tiện ích và hạ tầng build dựa trên mã nguồn thực tế và sơ đồ quy hoạch:

### 📱 Sơ đồ kiến trúc phân lớp
![Sơ đồ kiến trúc phân lớp](stm32_project_layered_architecture.png)

### 📱 Tầng 6 — UI/UX & Host Applications
![Phần mềm cấu hình](GUI_Generate.png)
![Phần mềm log](Serial_Log_GUI.png)
* **Vị trí thư mục**: `Tools/` & `user_interface/`
* **Mục tiêu**: Cung cấp giao diện cấu hình, công cụ debug và giám sát chạy trên máy tính (PC)/Web/Mobile.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **PC Configurator** | ✅ Đã có | Ứng dụng đồ họa Python GUI (`Tools/Generate_CMake`) giúp chọn module, thuật toán, cấu hình build và tự sinh tệp CMake cấu hình hệ thống. |
| **Serial Log GUI** | ✅ Đã có | Công cụ Python GUI (`Tools/Serial_Log`) nhận log UART thời gian thực, tự động phát hiện cổng COM, hỗ trợ xuất và lưu file log. |
| **Serial CLI** | ✅ Đã có | CLI dòng lệnh hỗ trợ debug tương tác thông qua lệnh Terminal thô sơ. |
| **Web Dashboard** | 🔄 Kế hoạch | Giao diện Web (React/Vue/HTML5) kết nối cổng Serial/WebSocket giám sát đồ thị trực quan dữ liệu cảm biến real-time. |
| **Mobile App** | 🔄 Kế hoạch | Ứng dụng di động (Flutter/Android) giám sát và cấu hình các thông số hệ thống thông qua Bluetooth/WiFi. |
| **Debug Tools GUI/CLI** | 🔄 Kế hoạch | Bộ công cụ đồ họa/dòng lệnh hỗ trợ nạp firmware và gỡ lỗi trực tiếp tích hợp OpenOCD/GDB. |

---

### 🚀 Tầng 5 — Application Layer
* **Vị trí thư mục**: `application/`
* **Mục tiêu**: Nơi chứa luồng điều khiển chính và logic nghiệp vụ cốt lõi của thiết bị. Hoàn toàn độc lập thiết bị vật lý cụ thể.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **BareMetal Test App** | ✅ Đã có | Mã nguồn mẫu chạy kiểm thử môi trường Super loop (vòng lặp vô hạn cơ bản không dùng OS) tại `application/BareMetal_Test`. |
| **FreeRTOS Test App** | ✅ Đã có | Mã nguồn mẫu chạy đa nhiệm thời gian thực với hệ điều hành FreeRTOS tại `application/FreeRTOS_Test`. |
| **BootLoader Test App** | ✅ Đã có | Mã nguồn kiểm thử cấu hình phân vùng bộ nhớ và kiểm tra tích hợp MCUBoot tại `application/BootLoader_Test`. |
| **Self Balancing Robot** | 🔄 Kế hoạch | Ứng dụng điều khiển robot tự cân bằng 2 bánh (kết hợp MPU6050, bộ lọc Kalman, thuật toán PID và Driver Động cơ). |
| **RFID Smart Lock** | 🔄 Kế hoạch | Ứng dụng khóa cửa thông minh (đọc RFID RC522, kiểm tra quyền truy cập và ghi chép nhật ký ra thẻ SDCard bằng FatFs). |
| **Wireless Sensor Node** | 🔄 Kế hoạch | Nút mạng cảm biến không dây thu thập dữ liệu môi trường và gửi qua RF24L01/LoRa. |
| **Smart Weather Station** | 🔄 Kế hoạch | Trạm giám sát thời tiết đo đạc nhiệt độ, độ ẩm và áp suất khí quyển. |
| **GPS Data Logger** | 🔄 Kế hoạch | Ứng dụng ghi nhật ký hành trình di chuyển thu nhận từ module GPS. |
| **Các App mẫu khác** | 🔄 Kế hoạch | *Industrial Gateway, Smart Agriculture, Autonomous Mini Rover, USB Data Acquisition, Air Quality Monitor.* |

---

### 🛠️ Tầng 4 — Service Layer & System Startup
* **Vị trí thư mục**: `services/` & `system_startup/`
* **Mục tiêu**: Đóng gói các driver vật lý riêng lẻ thành các dịch vụ logic cấp cao để tầng Application dễ dàng sử dụng, kèm quản lý khởi tạo hệ thống toàn cục.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **Orientation Sensor** | ✅ Đã có | Dịch vụ tính toán góc nghiêng (Roll/Pitch/Yaw) dung hợp dữ liệu cảm biến MPU6050 thông qua Kalman Filter/Madgwick. |
| **RFID Module** | ✅ Đã có | Dịch vụ quản lý thẻ từ, xử lý luồng đọc thẻ, ghi thẻ và kiểm tra UID từ đầu đọc RC522. |
| **Radio Module** | ✅ Đã có | Dịch vụ đóng gói giao thức truyền nhận không dây, cấu hình kênh và công suất phát qua chip RF24L01. |
| **SDCard Drive** | ✅ Đã có | Dịch vụ quản lý tệp tin, ghi log, đọc cấu hình trên thẻ nhớ SD qua giao tiếp FAT File System. |
| **USB Drive** | ✅ Đã có | Dịch vụ mô phỏng USB Mass Storage hoặc Virtual COM truyền nhận dữ liệu tốc độ cao. |
| **Startup Config** | ✅ Đã có | Nằm trong `system_startup/Startup_Config` thực hiện thiết lập clock hệ thống ban đầu, phân bổ vector ngắt, khởi tạo phần cứng tối thiểu. |
| **System Manager** | ✅ Đã có | Nằm trong `system_startup/System_Manager` chịu trách nhiệm quản lý hệ thống log toàn cục (`system_log`), khởi tạo và phân chia tài nguyên Task RTOS. |
| **Các Service mở rộng** | 🔄 Kế hoạch | *LoRA Module, Bluetooth Module, WiFi Module, GPS Module, Motor Drive, Led Drive, Display Drive, Touch Drive, Encoder Drive.* |

---

### 🧩 Tầng 3 — Device Drivers & Middlewares
* **Vị trí thư mục**: `devices/` & `middlewares/`
* **Mục tiêu**: Chứa driver phần cứng của từng IC cảm biến/ngoại vi cụ thể (không phụ thuộc MCU) và tích hợp các thư viện bên thứ ba.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **MPU6050** | ✅ Đã có | Driver cho cảm biến gia tốc và con quay hồi chuyển 6 trục. |
| **DHT22** | ✅ Đã có | Driver cho cảm biến đo nhiệt độ và độ ẩm không khí. |
| **HMC5883L / QMC5883L**| ✅ Đã có | Driver cho các dòng cảm biến la bàn số xác định phương hướng. |
| **RC522** | ✅ Đã có | Driver giao tiếp IC đọc thẻ RFID/NFC tần số 13.56MHz. |
| **RF24L01** | ✅ Đã có | Driver giao tiếp IC thu phát RF sóng vô tuyến 2.4GHz. |
| **SDCard & USB Host** | ✅ Đã có | Driver quản lý phần cứng thẻ SD (SPI/SDIO) và driver USB Host giao tiếp vật lý. |
| **FatFs** | ✅ Đã có | Middleware hệ thống quản lý file FAT hỗ trợ thao tác tệp tin trên thẻ nhớ SD hoặc bộ nhớ Flash. |
| **MCUBoot** | ✅ Đã có | Middleware Secure Bootloader hỗ trợ quản lý phân vùng và cập nhật firmware an toàn. |
| **Microrl** | ✅ Đã có | Middleware xây dựng giao diện dòng lệnh tương tác (Interactive CLI) gọn nhẹ trên thiết bị. |
| **TinyCrypt** | ✅ Đã có | Middleware cung cấp các thuật toán mã hóa bảo mật (AES, SHA-256, HMAC). |
| **Các Driver hiển thị & cảm ứng** | 🔄 Kế hoạch | *ST7789, SSD1306, ILI9341, ILI9488 (Màn hình LCD/OLED); FT6236, GT911 (Cảm ứng điện dung); GPS (Phân tích cú pháp NMEA).* |

---

### 💻 Tầng 2 — Platform Layer
* **Vị trí thư mục**: `platform/`
* **Mục tiêu**: Trừu tượng hóa hoàn toàn cấu trúc phần cứng vi điều khiển cụ thể, đóng vai trò "cầu nối" cho các tầng trên.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **BSP** (Board Support Package) | ✅ Đã có | Định nghĩa sơ đồ chân, ánh xạ các nút nhấn, LED và ngoại vi kiểm thử vật lý cụ thể trên bo mạch. |
| **CMSIS** | ✅ Đã có | Thư viện chuẩn ARM Cortex-M giao tiếp với thanh ghi cấu trúc nhân CPU. |
| **RTOS Support** | ✅ Đã có | Nhân hệ điều hành FreeRTOS hỗ trợ quản lý luồng, hàng đợi (Queue), đồng bộ hóa (Semaphore/Mutex). |
| **HAL & LL Drivers** | ✅ Đã có | Thư viện trừu tượng hóa ngoại vi của dòng chip STM32 cụ thể (STM32F4 HAL). |
| **Vendor HAL** | ✅ Đã có | Các driver đặc thù tương thích trực tiếp từ nhà cung cấp chip. |
| **Extended hardware library** | 🔄 Kế hoạch | Thư viện mở rộng quản lý năng lượng (Low Power Management) và tối ưu hóa hiệu năng CPU. |
| **Hỗ trợ MCU bổ sung** | 🔄 Kế hoạch | Cấu hình thêm BSP và HAL cho dòng **STM32L4xx** (siêu tiết kiệm năng lượng) để minh chứng khả năng di động độc lập của framework. |

---

### 📐 Tầng 1 — Utility Libraries (Thư viện dùng chung)
* **Vị trí thư mục**: `libraries/`
* **Mục tiêu**: Chứa các thư viện toán học thuần túy và cấu trúc dữ liệu không phụ thuộc phần cứng, có thể biên dịch và chạy kiểm thử được ngay trên PC.

| Thành phần | Trạng thái | Mô tả chi tiết kỹ thuật |
| :--- | :---: | :--- |
| **Kalman_Filter_Algorithms** | ✅ Đã có | Bộ lọc Kalman 1D/2D giúp lọc nhiễu tín hiệu cảm biến góc nghiêng. |
| **MadgwickAHRS** | ✅ Đã có | Thuật toán dung hợp cảm biến 6 trục / 9 trục tính toán Quaternion hướng. |
| **PID_Algorithms** | ✅ Đã có | Thuật toán PID điều khiển phản hồi vòng kín và đi kèm module tự động dò tham số (**Auto-tuning**). |
| **Utility_Algorithms** | ✅ Đã có | Bộ lọc bù (Complementary Filter), thuật toán ánh xạ khoảng giá trị (`MAP`). |
| **define_macro_math.h** | ✅ Đã có | Các định nghĩa macro hằng số toán học, chuyển đổi Radian <-> Degree. |
| **calculate_Elapsed_Time** | ✅ Đã có | Thư viện tính khoảng thời gian trôi qua hỗ trợ nhiều đơn vị (giây, mili giây, micro giây, nano giây). |
| **ring_buffer** | ✅ Đã có | Cấu trúc dữ liệu bộ đệm xoay vòng FIFO tối ưu hóa truyền nhận dữ liệu ngắt UART/SPI. |
| **define_macro_time.h** | ✅ Đã có | Định nghĩa macro thời gian trễ hỗ trợ BareMetal và RTOS. |
| **libraries_support.h** | ✅ Đã có | Header tổng hợp giúp các tầng trên dễ dàng nhúng toàn bộ thư viện toán học/tiện ích thông qua một file duy nhất. |

---

### 🔧 Hạ Tầng Build & Biên Dịch (Build Infrastructure)
* **Vị trí thư mục**: `enviroment/` & `build/`
* **Mục tiêu**: Hạ tầng là những nền tảng cần thiết cho dự án, nó không chỉ là môi trường cho dự án mà là các phần mềm cần có phục vụ cho công tác quản lí và phát triển dự án. Đây không phải là tầng mà mình có thể tự làm một mình mà cần có sự hỗ trợ của cộng đồng và các phần mềm có sẵn.
* Các phần mềm tối thiểu cần có bao gồm:
  1. **Trình biên dịch chéo (Cross-Compiler)**: Trình biên dịch mã nguồn C/C++ sang mã máy tối ưu cho kiến trúc nhân ARM Cortex-M (tiêu biểu là `GNU Arm Embedded Toolchain` với bộ công cụ `arm-none-eabi-gcc`).
  2. **Hệ quản trị cấu hình hệ thống build (Build Generator)**: Công cụ tự động hóa việc thu thập dependencies, phân bổ liên kết tài nguyên giữa các lớp và thiết lập cấu hình biên dịch chéo trên đa nền tảng (như `CMake`).
  3. **Trình thực thi biên dịch (Build Engine)**: Động cơ tăng tốc độ xây dựng mã nguồn thông qua cơ chế biên dịch song song đa luồng (như `Ninja` hoặc `GNU Make`).
  4. **Hệ thống quản lý phiên bản mã nguồn (Version Control System)**: Công cụ theo dõi lịch sử phát triển mã nguồn, phục vụ quản lý lịch sử commit và cộng tác phát triển (như `Git`).
  5. **Môi trường ngôn ngữ kịch bản (Scripting Runtime)**: Nền tảng để thông dịch và vận hành các công cụ tự động hóa cấu hình và giám sát đồ họa thời gian thực chạy trên máy tính Host (như `Python 3.x`).
  6. **Hạ tầng nạp và gỡ lỗi phần cứng (Programming & Debugging Tools)**: Bộ phần cứng trung gian và công cụ kết nối lệnh từ máy tính Host xuống MCU vật lý để thực thi việc nạp firmware và gỡ lỗi dòng lệnh thời gian thực (như `OpenOCD`, `STM32CubeProgrammer CLI` hoặc `J-Link`).

---

## 🎯 Kế Hoạch Lộ Trình Phát Triển Chi Tiết (Technical Roadmap)

Hiện tại dự án vẫn đang tiến hành, do độ lớn của dự án khá lớn nên tôi muốn lập kế hoạch để phát triển dự án này đạt tiêu chuẩn công nghiệp (Production-Ready), lộ trình phát triển kỹ thuật được đề xuất tập trung vào 4 cột mốc chính:

```mermaid
gantt
    title Lộ Trình Phát Triển Framework Kỹ Thuật
    dateFormat  YYYY-MM-DD
    section Bảo mật & OTA
    Hoàn thiện OTA MCUBoot + SD Card/USB :active, des1, 2026-06-01, 30d
    section Tiện ích Web/PC
    Xây dựng Web Dashboard giám sát Real-time : des2, after des1, 30d
    section Kiểm thử & CI/CD
    Tích hợp Unit Test (Unity) trên PC Host : des3, after des2, 20d
    Xây dựng Pipeline CI/CD tự động : des4, after des3, 15d
    section Mở rộng phần cứng
    Tương thích dòng chip STM32 khác, ESP32, Raspberry Pi pico,...
```

1. **Hoàn thiện luồng Cập nhật Firmware An toàn (Secure OTA)**:
   * Tối ưu hóa bộ nạp khởi động MCUBoot để tự động kiểm tra tính toàn vẹn (SHA256) và chữ ký số của firmware mới trên thẻ SD/USB Drive trước khi cho phép nạp ghi đè.
2. **Xây dựng Giao diện Giám sát Số liệu (Web Dashboard)**:
   * Triển khai giao diện Dashboard bằng React hoặc HTML5 để nhận dữ liệu góc nghiêng (Roll/Pitch/Yaw) từ sensor, vẽ biểu đồ dạng sóng thời gian thực thông qua kết nối USB Virtual COM.
3. **Phát triển Hạ tầng Kiểm thử Tự động (Unit Testing & CI/CD)**:
   * Nhờ thiết kế tách biệt phần cứng của tầng `libraries/`, chúng ta sẽ sử dụng thư viện **Unity** để viết các kịch bản kiểm thử thuật toán PID, Kalman, Ring Buffer và biên dịch bằng trình biên dịch thông thường (`gcc` trên PC) để chạy kiểm thử ngay lập tức.
   * Xây dựng GitHub Actions tự động build mã nguồn với CMake bất khi nào có thay đổi mã nguồn (Commit/Pull Request).
4. **Mở rộng Đa Dòng Chip (Multi-MCU Support)**:
   * Viết thêm lớp BSP và ánh xạ ngoại vi cho dòng chip **STM32L4xx** để khẳng định tính độc lập của tầng Application và khả năng chuyển đổi bo mạch dễ dàng của framework.
---

**#EmbeddedSystems #STM32 #FreeRTOS #SoftwareArchitecture #Firmware #IoT #CMake #LayeredArchitecture #EmbeddedDevelopment #MicrocontrollerProgramming #ARM #CortexM #OpenSource**