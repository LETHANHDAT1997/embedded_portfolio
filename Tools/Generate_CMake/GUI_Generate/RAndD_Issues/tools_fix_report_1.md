# Báo cáo Khắc phục và Cải tiến Công cụ (Tools Fix Report)

Báo cáo này tóm tắt các vấn đề đã được giải quyết liên quan đến môi trường Python và logic giao diện người dùng (GUI) trong dự án STM32 Project Structure.

---

## 1. Lỗi ModuleNotFoundError: 'serial'

### Vấn đề:
Khi chạy script `Serial_Log_GUI.py` bằng lệnh `python3`, hệ thống báo lỗi không tìm thấy module `serial`, mặc dù đã chạy file `install_deps.bat`.

### Nguyên nhân:
Máy tính tồn tại nhiều phiên bản Python song song:
- **`python`**: Trỏ tới Python 3.12.1 (Bản cài đặt chuẩn của Windows). Đây là nơi các thư viện được cài đặt bởi file `.bat`.
- **`python3`**: Trỏ tới Python 3.12.7 (Bản đi kèm với MSYS64/MinGW). Bản này chưa được cài đặt thư viện.

### Giải pháp:
- Sử dụng lệnh `python` thay vì `python3` để đảm bảo dùng đúng môi trường đã cài đặt thư viện.
- Khuyên dùng: `python Tools\Serial_Log\Serial_Log_GUI.py`.

---

## 2. Cải tiến Nút Gạt (make_toggle) trên Windows

### Vấn đề:
Hàm `make_toggle` hoạt động không ổn định trên Windows. Trạng thái bật/tắt (○/●) đôi khi không cập nhật ngay lập tức khi nhấn chuột.

### Giải pháp kỹ thuật:
- **Bổ sung `command` callback**: Thay vì chỉ dựa vào `trace_add` (theo dõi biến), tôi đã thêm tham số `command=_refresh` trực tiếp vào `Checkbutton`. Điều này ép buộc giao diện phải vẽ lại ngay khi có sự kiện click.
- **Xử lý ngoại lệ**: Thêm khối `try-except` khi đọc giá trị biến để đảm bảo tool không bị crash nếu có lỗi truy cập biến tạm thời.

---

## 3. Logic Ẩn/Hiện USE_APPLICATION

### Yêu cầu:
Trong tab Application của công cụ Generate CMake, ô nhập `USE_APPLICATION` chỉ nên xuất hiện khi `USE_BOOTLOADER` ở trạng thái **OFF**.

### Giải pháp kỹ thuật:
- **Grouping**: Nhóm các widget liên quan (nhãn hướng dẫn, ô nhập liệu) vào một Frame phụ gọi là `app_sub`.
- **Conditional Visibility**:
    - Sử dụng hàm `pack_forget()` để xóa Frame khỏi giao diện khi `USE_BOOTLOADER = ON`.
    - Sử dụng hàm `pack(fill="x")` để hiển thị lại Frame khi `USE_BOOTLOADER = OFF`.
- **Trạng thái khởi tạo**: Tự động kiểm tra và thiết lập trạng thái ẩn/hiện ngay khi vừa mở tab.

---

## Hướng dẫn sử dụng sau khi sửa:

Để chạy công cụ Generate CMake:
```powershell
python Tools\Generate_CMake\GUI_Generate\GUI_Generate.py
```

Để chạy công cụ Serial Log:
```powershell
python Tools\Serial_Log\Serial_Log_GUI.py
```

> [!TIP]
> Luôn sử dụng lệnh `python` trên Windows để đảm bảo tính tương thích tốt nhất với các thư viện đã cài đặt.
