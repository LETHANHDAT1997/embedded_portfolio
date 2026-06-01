# Tối Ưu Hóa & Sửa Lỗi Nhận Giao Diện Đồ Họa GUI (Serial_Log_GUI.py)

Tệp tài liệu này tổng hợp chi tiết các vấn đề đã được phát hiện, phân tích chuyên sâu cơ chế phần cứng/hệ điều hành, và phương án tối ưu hóa cho công cụ giao diện đồ họa [Serial_Log_GUI.py](file:///d:/R_And_D/STM32_Project_Structure/Tools/Serial_Log/Serial_Log_GUI.py) cùng lỗi liên quan tới phần cứng/firmware STM32.

---

## 1. Các Vấn Đề Được Phát Hiện (Root Causes)

Công cụ đồ họa GUI được thiết kế hiện đại nhưng mắc phải các lỗi tương tự bản CLI cùng các thách thức riêng về mặt lưu trạng thái ANSI Color:

### ⚠️ A. Lỗi Nghẽn CPU trên Luồng Chạy Ngầm (Background Thread)
*   **Chi tiết:** Luồng phụ `_receive_loop` liên tục thăm dò trạng thái cổng kết nối bằng lệnh quét không chặn:
    ```python
    while self.connected and self.ser and self.ser.is_open:
        if self.ser.in_waiting > 0:
            data = self.ser.read(self.ser.in_waiting)
    ```
*   **Hậu quả:** CPU luôn hoạt động hết công suất (**~100% CPU core**) trên luồng này, gây giật lag giao diện Tkinter GUI khi có lượng lớn dữ liệu đổ về dồn dập.

### ⚠️ B. Lỗi Vỡ Ký Tự Đa Byte UTF-8 & Vỡ ANSI Escape Codes
*   **Chi tiết:** Khi luồng nhận dữ liệu thô và tiến hành `.decode("utf-8")` trực tiếp ngay trên mỗi gói đơn lẻ.
*   **Hậu quả:** 
    *   Các byte lẻ của ký tự UTF-8 đa byte ở cuối gói tin bị lỗi decode.
    *   Các chuỗi mã màu ANSI (như `\x1B[95m` dùng để đổi màu hiển thị trên GUI) cũng dễ bị chia cắt giữa các gói tin. Dù GUI đã có bộ đệm `self._rx_buf` để gom chuỗi ANSI dở dang ở cuối, nhưng do quá trình giải mã ký tự chuỗi bị lỗi Unicode trước đó, chương trình buộc phải nhảy vào khối xử lý ngoại lệ `UnicodeDecodeError` và in ra chuỗi hex `[Raw]: ...`, phá hủy hoàn toàn bộ đệm gom ANSI và định dạng dòng.

### ⚠️ C. Lỗi Race Condition DMA trên STM32 (Nguyên nhân trực tiếp gây dính dòng trên GUI)
*   **Chi tiết:** Trình điều khiển STM32 thực hiện in liên tục tên các thư mục/file dùng hàm `system_log_print_simple`.
*   Do hàm này truyền bất đồng bộ qua DMA mà **không kiểm tra cờ UART Ready**, CPU của STM32 đã liên tục xóa đè bộ đệm truyền tĩnh `log_buffer` trong các lần lặp tiếp theo.
*   Lượng byte truyền đi bị đứt đoạn giữa chừng, mất byte kết thúc dòng `\r\n` khiến giao diện GUI nhận được một chuỗi dính liền trên một hàng thay vì tách dòng, đồng thời làm mất đi các ký tự định danh màu sắc dở dang (ví dụ: mất đi số `5` và chữ `m` của mã `\x1B[95m`, tạo ra các ký tự lạ hiển thị trực tiếp lên Text widget như `  [9` hay `  [`).

---

## 2. Phân Tích Chuyên Sâu: Cơ Chế Giảm Tải CPU của `ser.read(1)`

Để hiểu rõ tại sao việc thay đổi cách đọc giúp CPU giảm tải từ **100% xuống ~0%**, ta hãy so sánh hai cơ chế:

### 🔄 Cách làm cũ: Active Polling (Thăm dò chủ động - Busy-Waiting)
1.  **Cơ chế:** Lệnh `ser.in_waiting` là một thuộc tính **không chặn (non-blocking)**. Nó chỉ kiểm tra tức thì trạng thái bộ đệm của Driver hệ điều hành rồi trả về kết quả ngay (ví dụ: `0` nếu chưa có dữ liệu).
2.  **Hoạt động CPU:** Vì không có cơ chế nghỉ (`sleep`), vòng lặp `while True` liên tục chất vấn hạt nhân hệ điều hành hàng triệu lần mỗi giây: *"Có dữ liệu chưa?"*, *"Có dữ liệu chưa?"*.
3.  **Hệ quả:** CPU phải liên tục tính toán, không có thời gian rảnh rỗi dẫn tới **quá tải 100% của 1 core CPU**, làm máy nóng và tốn điện năng vô ích. Đồng thời gây tranh chấp luồng render chính của Tkinter dẫn đến giật lag khung hình giao diện.

### 🛑 Cách làm mới: Passive Blocking (Chờ thụ động)
1.  **Cơ chế:** Lệnh `self.ser.read(1)` là một lệnh **chặn (blocking)**. Khi luồng yêu cầu đọc đúng `1` byte dữ liệu, nếu bộ đệm đang trống, luồng sẽ gửi tín hiệu xuống Kernel của Hệ điều hành.
2.  **Hoạt động OS & CPU:** Hệ điều hành lập tức chuyển Luồng chạy ngầm này sang **trạng thái Ngủ (Blocked/Sleeping state)** và ngắt nó khỏi danh sách cấp phát thời gian chạy của CPU. Tại thời điểm này, luồng **tiêu thụ đúng 0% CPU**, nhường toàn bộ tài nguyên cho luồng chính UI của Tkinter render mượt mà.
3.  **Cơ chế đánh thức (Hardware Interrupt):** Khi STM32 truyền dữ liệu vật lý đến chân RX, bộ thu UART trên máy tính sẽ phát ra một **Ngắt phần cứng (Hardware Interrupt)**. Hệ điều hành tiếp nhận ngắt, nạp byte đó vào bộ đệm và lập tức **đánh thức luồng của Python dậy** (chuyển về trạng thái *Ready* rồi *Running*).
4.  **Tối ưu hóa băng thông (Drain Buffer):** Ngay sau khi được đánh thức và nhận `1` byte đầu tiên, chương trình sẽ gọi tiếp `ser.in_waiting` để hút nhanh tất cả các byte còn lại đang đợi trong hàng đợi cùng một lúc nhằm tối ưu hiệu năng truyền nhận, trước khi quay lại đầu vòng lặp để tiếp tục đi ngủ ở lệnh `self.ser.read(1)`.

### 📊 Bảng so sánh cơ chế hoạt động

| Đặc tính | Cách làm cũ (`ser.in_waiting > 0`) | Cách làm mới (`ser.read(1)`) |
| :--- | :--- | :--- |
| **Cơ chế chờ** | **Chờ chủ động (Busy-Waiting)**. Hỏi liên tục không ngừng nghỉ. | **Chờ thụ động (Blocking)**. Đi ngủ và đợi Hệ điều hành đánh thức. |
| **Tiêu hao CPU** | **Rất cao (~100% của 1 core)**, bất kể có dữ liệu truyền hay không. | **Cực kỳ thấp (~0%)**, chỉ hoạt động khi có dữ liệu thực sự đến. |
| **Nhiệt độ & Năng lượng** | Làm nóng máy, hao pin, quạt tản nhiệt quay mạnh. | Máy mát, tiết kiệm pin tối đa. |
| **Độ trễ (Latency)** | Thấp, nhưng có nguy cơ trễ do hệ điều hành điều phối luồng nghẽn. | Cực thấp, được đánh thức ngay lập tức nhờ ngắt phần cứng (Interrupt). |
| **Hiệu năng UI (Tkinter)** | Dễ gây giật lag giao diện đồ họa khi xử lý dữ liệu dồn dập. | Giao diện UI render siêu mượt mà vì luồng phụ hoàn toàn giải phóng CPU. |

---

## 3. Mã Nguồn Thay Đổi Trên GUI

Dưới đây là phần mã nguồn tối ưu đã được cập nhật thành công:

```diff
     def _receive_loop(self):
         """Background thread — mirrors original receive_data() logic."""
+        mode = self.display_mode_var.get()
+        errors = 'replace' if mode == 'string' else 'strict'
+        decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)
+
         while self.connected and self.ser and self.ser.is_open:
             try:
-                if self.ser.in_waiting > 0:
-                    data = self.ser.read(self.ser.in_waiting)
-                    self._rx_bytes += len(data)
-                    mode = self.display_mode_var.get()
-
-                    if mode == "hex":
-                        text = data.hex(" ") + " "
-                        self.after(0, self._append_rx, text)
-                    else:
-                        text = data.decode("utf-8", errors="replace" if mode == "string" else "strict")
-
+                # Sử dụng read(1) làm lệnh chặn (blocking read) để không tốn CPU
+                data = self.ser.read(1)
+                if not data:
+                    continue
+                
+                # Gom thêm dữ liệu hiện có trong bộ đệm (nếu có)
+                if self.ser.in_waiting > 0:
+                    data += self.ser.read(self.ser.in_waiting)
+                    
+                self._rx_bytes += len(data)
+                mode = self.display_mode_var.get()
+
+                if mode == "hex":
+                    text = data.hex(" ") + " "
+                    self.after(0, self._append_rx, text)
+                else:
+                    # Cập nhật error mode nếu người dùng thay đổi cấu hình hiển thị động
+                    errors = 'replace' if mode == 'string' else 'strict'
+                    if decoder.errors != errors:
+                        decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)
+
+                    # Sử dụng incremental decoder để ghép nối các mảnh UTF-8
+                    text = decoder.decode(data)
+
+                    if text:
                         # ── Reassembly buffer ─────────────────────────────────
                         # Prepend any incomplete escape sequence saved from the
                         # previous read(), then check if this chunk itself ends
                         # with a new incomplete sequence and hold it back.
                         text = self._rx_buf + text
                         tail = _ANSI_TAIL_RE.search(text)
                         if tail:
                             self._rx_buf = tail.group(1)
                             text = text[:tail.start()]
                         else:
                             self._rx_buf = ""
                         # ─────────────────────────────────────────────────────
 
                         if text:
                             self.after(0, self._append_rx, text)
 
-                    self.after(0, self._update_counters)
+                self.after(0, self._update_counters)
 
             except UnicodeDecodeError:
                 # auto mode strict decode failed — fall back to hex for this chunk
-                text = self._rx_buf + data.decode("utf-8", errors="replace")
+                decoder.reset()
                 self._rx_buf = ""
-                self.after(0, self._append_rx, f"[Raw]: {data.hex(' ')}\n")
+                self.after(0, self._append_rx, f"\n[Raw]: {data.hex(' ')}\n")
                 self.after(0, self._update_counters)
```

---

## 4. Giải Quyết Trên Firmware STM32
Chúng ta đã bổ sung vòng lặp chờ trạng thái DMA truyền xong vào đầu hàm `system_log_print_simple` tại [system_log.c](file:///d:/R_And_D/STM32_Project_Structure/system_startup/System_Manager/src/system_log.c#L60-L65):
```c
while (BSP_UART1_GetStateTX() != HAL_UART_STATE_READY) 
{
    /* Đợi truyền DMA xong buffer hiện tại trước khi ghi đè dữ liệu mới */
}
```

---

## 5. Kết Luận
Bằng việc phối hợp sửa đổi đồng bộ cả hai phía **Firmware STM32** (chặn ghi đè DMA) và **Phần mềm Python** (blocking read + incremental decoder), giao diện GUI hiện đã hiển thị toàn vẹn 100% định dạng, màu sắc tệp tin rõ ràng, tự động xuống dòng chuẩn xác và chạy với mức tiêu hao tài nguyên phần cứng cực kỳ thấp.
