# Tối Ưu Hóa & Sửa Lỗi Nhận Dữ Liệu CLI (serial_cli.py)

Tệp tài liệu này tổng hợp chi tiết các vấn đề đã được phát hiện, phân tích chuyên sâu cơ chế phần cứng/hệ điều hành, và phương án tối ưu hóa cho công cụ nhận dữ liệu dòng lệnh [serial_cli.py](file:///d:/R_And_D/STM32_Project_Structure/Tools/LibThirdParty/Serial/serial_cli.py) cùng lỗi liên quan tới phần cứng/firmware STM32.

---

## 1. Các Vấn Đề Được Phát Hiện (Root Causes)

Trong quá trình vận hành thực tế tại tốc độ Baudrate cao (`250000`), công cụ dòng lệnh gặp 3 vấn đề lớn:

### ⚠️ A. Lỗi Nghẽn CPU (Busy-Waiting Loop)
*   **Chi tiết:** Luồng nhận dữ liệu (`receive_data`) sử dụng vòng lặp kiểm tra trạng thái bộ đệm cổng serial liên tục:
    ```python
    while True:
        if ser.in_waiting > 0:
            data = ser.read(ser.in_waiting)
    ```
*   **Hậu quả:** Vòng lặp không có lệnh chặn (`blocking`) hay nghỉ (`sleep`), chạy liên tục ở tốc độ tối đa của một nhân CPU (gây ngốn **100% CPU** trên luồng đó). Máy tính bị nóng, quạt quay to, và tăng độ trễ xử lý của OS dẫn đến nguy cơ tràn bộ đệm UART của Driver hệ điều hành và mất gói tin.

### ⚠️ B. Lỗi Phân Mảnh Byte UTF-8 (Split Multi-byte UTF-8)
*   **Chi tiết:** Dữ liệu truyền từ STM32 qua UART được nhận thành các mảnh byte ngẫu nhiên. Các ký tự tiếng Việt có dấu (như `á`, `à`, `đ`) chiếm từ 2-3 bytes trong bảng mã UTF-8. Nếu gói tin bị ngắt ở giữa các byte của một ký tự đa byte:
    *   Ở chế độ `string`, lệnh giải mã độc lập từng mảnh `data.decode('utf-8', errors='replace')` sẽ thay thế byte bị thiếu bằng ký tự lỗi `\ufffd` (hiển thị dạng `` hoặc ô vuông).
    *   Ở chế độ `auto`, giải mã thất bại gây ra ngoại lệ `UnicodeDecodeError`, lập tức kích hoạt in hex thô `[Raw Data]: ...` phá vỡ định dạng hiển thị.

### ⚠️ C. Lỗi Race Condition DMA trên Firmware STM32 (Lỗi then chốt gây vỡ dòng)
*   **Chi tiết:** Khi liệt kê tài nguyên thẻ nhớ (List Directory), STM32 thực hiện in liên tục danh sách tệp qua UART dùng hàm `system_log_print_simple` (macro `LOG_FILE`).
*   **Hậu quả:** Hàm `system_log_print_simple` sử dụng một bộ đệm truyền tĩnh (`static char log_buffer`) chung và bắt đầu truyền bất đồng bộ qua **DMA UART**. Tuy nhiên, hàm này **hoàn toàn không kiểm tra trạng thái DMA đang bận**. Vòng lặp in danh sách tệp chạy quá nhanh làm CPU liên tục gọi `memset(log_buffer, 0, ...)` để ghi tệp mới đè lên tệp cũ khi DMA vẫn chưa truyền xong. 
*   Lệnh xuống dòng `\r\n` và ký tự Reset màu `\x1B[0m` ở cuối tệp trước bị xóa sạch trước khi kịp truyền đi, dẫn đến hiện tượng các tệp bị ghép chung dòng và mất định dạng ANSI Color dở dang (ví dụ: chỉ còn `  [9`).

---

## 2. Phân Tích Chuyên Sâu: Cơ Chế Giảm Tải CPU của `ser.read(1)`

Để hiểu rõ tại sao việc thay đổi cách đọc giúp CPU giảm tải từ **100% xuống ~0%**, ta hãy so sánh hai cơ chế:

### 🔄 Cách làm cũ: Active Polling (Thăm dò chủ động - Busy-Waiting)
1.  **Cơ chế:** Lệnh `ser.in_waiting` là một thuộc tính **không chặn (non-blocking)**. Nó chỉ kiểm tra tức thì trạng thái bộ đệm của Driver hệ điều hành rồi trả về kết quả ngay (ví dụ: `0` nếu chưa có dữ liệu).
2.  **Hoạt động CPU:** Vì không có cơ chế nghỉ (`sleep`), vòng lặp `while True` liên tục chất vấn hạt nhân hệ điều hành hàng triệu lần mỗi giây: *"Có dữ liệu chưa?"*, *"Có dữ liệu chưa?"*.
3.  **Hệ quả:** CPU phải liên tục tính toán, không có thời gian rảnh rỗi dẫn tới **quá tải 100% của 1 core CPU**, làm máy nóng và tốn điện năng vô ích.

### 🛑 Cách làm mới: Passive Blocking (Chờ thụ động)
1.  **Cơ chế:** Lệnh `ser.read(1)` là một lệnh **chặn (blocking)**. Khi luồng yêu cầu đọc đúng `1` byte dữ liệu, nếu bộ đệm đang trống, luồng sẽ gửi tín hiệu xuống Kernel của Hệ điều hành.
2.  **Hoạt động OS & CPU:** Hệ điều hành lập tức chuyển Luồng này sang **trạng thái Ngủ (Blocked/Sleeping state)** và ngắt nó khỏi danh sách cấp phát thời gian chạy của CPU. Tại thời điểm này, luồng **tiêu thụ đúng 0% CPU**.
3.  **Cơ chế đánh thức (Hardware Interrupt):** Khi STM32 truyền dữ liệu vật lý đến chân RX, bộ thu UART trên máy tính sẽ phát ra một **Ngắt phần cứng (Hardware Interrupt)**. Hệ điều hành tiếp nhận ngắt, nạp byte đó vào bộ đệm và lập tức **đánh thức luồng của Python dậy** (chuyển về trạng thái *Ready* rồi *Running*).
4.  **Tối ưu hóa băng thông (Drain Buffer):** Ngay sau khi được đánh thức và nhận `1` byte đầu tiên, chương trình sẽ gọi tiếp `ser.in_waiting` để hút nhanh tất cả các byte còn lại đang đợi trong hàng đợi cùng một lúc nhằm tối ưu hiệu năng truyền nhận, trước khi quay lại đầu vòng lặp để tiếp tục đi ngủ ở lệnh `ser.read(1)`.

### 📊 Bảng so sánh cơ chế hoạt động

| Đặc tính | Cách làm cũ (`ser.in_waiting > 0`) | Cách làm mới (`ser.read(1)`) |
| :--- | :--- | :--- |
| **Cơ chế chờ** | **Chờ chủ động (Busy-Waiting)**. Hỏi liên tục không ngừng nghỉ. | **Chờ thụ động (Blocking)**. Đi ngủ và đợi Hệ điều hành đánh thức. |
| **Tiêu hao CPU** | **Rất cao (~100% của 1 core)**, bất kể có dữ liệu truyền hay không. | **Cực kỳ thấp (~0%)**, chỉ hoạt động khi có dữ liệu thực sự đến. |
| **Nhiệt độ & Năng lượng** | Làm nóng máy, hao pin, quạt tản nhiệt quay mạnh. | Máy mát, tiết kiệm pin tối đa. |
| **Độ trễ (Latency)** | Thấp, nhưng có nguy cơ trễ do hệ điều hành điều phối luồng nghẽn. | Cực thấp, được đánh thức ngay lập tức nhờ ngắt phần cứng (Interrupt). |

---

## 3. Mã Nguồn Thay Đổi Trên CLI

Dưới đây là phần mã nguồn tối ưu đã được cập nhật thành công:

```diff
-def receive_data(ser, display_mode='auto'):
-    """Luồng (Thread) nhận dữ liệu từ cổng Serial và in ra màn hình."""
-    while True:
-        try:
-            if ser.in_waiting > 0:
-                data = ser.read(ser.in_waiting)
-                
-                if display_mode == 'string':
-                    text = data.decode('utf-8', errors='replace')
-                    print(text, end='', flush=True)
-                elif display_mode == 'hex':
-                    print(f"{data.hex(' ')} ", end='', flush=True)
-                else:
-                    try:
-                        # Thử giải mã dạng UTF-8
-                        text = data.decode('utf-8')
-                        print(text, end='', flush=True)
-                    except UnicodeDecodeError:
-                        # Nếu không phải chuỗi ký tự hợp lệ thì in chuỗi thô (hex)
-                        print(f"\n[Raw Data]: {data.hex(' ')}")
+def receive_data(ser, display_mode='auto'):
+    """Luồng (Thread) nhận dữ liệu từ cổng Serial và in ra màn hình."""
+    # Khởi tạo bộ giải mã UTF-8 tăng trưởng
+    errors = 'replace' if display_mode == 'string' else 'strict'
+    decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)
+    
+    while True:
+        try:
+            # Sử dụng read(1) làm lệnh chặn (blocking read) để không tốn CPU
+            data = ser.read(1)
+            if not data:
+                continue
+            
+            # Gom thêm dữ liệu hiện có trong bộ đệm (nếu có)
+            if ser.in_waiting > 0:
+                data += ser.read(ser.in_waiting)
+                
+            if display_mode == 'hex':
+                print(f"{data.hex(' ')} ", end='', flush=True)
+            else:
+                try:
+                    # Sử dụng incremental decoder để ghép nối các mảnh UTF-8 bị chia cắt
+                    text = decoder.decode(data)
+                    if text:
+                        print(text, end='', flush=True)
+                except UnicodeDecodeError:
+                    decoder.reset()
+                    print(f"\n[Raw Data]: {data.hex(' ')}")
```

---

## 4. Giải Quyết Trên Firmware STM32
Thêm cấu trúc khóa kiểm tra trạng thái bận của bộ phát UART DMA vào đầu hàm `system_log_print_simple` trong [system_log.c](file:///d:/R_And_D/STM32_Project_Structure/system_startup/System_Manager/src/system_log.c):
```c
while (BSP_UART1_GetStateTX() != HAL_UART_STATE_READY) 
{
    /* Đợi truyền xong buffer trước rồi mới cho phép ghi đè */
}
```

---

## 5. Kết Luận
*   **CLI Tool:** Hoạt động ổn định, nhẹ nhàng không tốn CPU, hiển thị chính xác mọi nội dung tiếng Việt có dấu truyền qua Serial.
*   **STM32:** Khắc phục được hoàn toàn lỗi xung đột tài nguyên đệm DMA, đảm bảo log xuất ra thẳng dòng, định dạng ANSI rõ ràng.
