# Issue: Mất màu sắc (Color Output) khi bắt log bằng Python `subprocess`

## 1. Mô tả vấn đề
Khi gọi script build (CMake, GCC, Ninja...) từ giao diện Python (GUI) bằng thư viện `subprocess.Popen` và sử dụng tham số `stdout=subprocess.PIPE` (kèm `stderr=subprocess.STDOUT`), log in ra trên terminal bị mất hoàn toàn định dạng màu sắc. Ví dụ: các thông báo `error` không còn hiển thị màu đỏ, cảnh báo `warning` không còn màu vàng. Điều này gây khó khăn trong việc tìm và đọc lỗi trong quá trình build.

## 2. Nguyên nhân (Root Cause)
Các trình biên dịch (GCC, Clang) và công cụ build (CMake, Ninja) có cơ chế thông minh để tự động nhận diện xem chúng có đang được gắn vào một màn hình Terminal thật (TTY/Console) hay không:
- Nếu đang in trực tiếp ra Terminal: Chúng sẽ chèn thêm các mã màu ANSI (ANSI escape codes) vào log.
- Nếu bị đẩy qua ống dẫn (Pipe) hoặc ghi ra File: Khi dùng `subprocess.PIPE` trong Python, các công cụ này nhận diện rằng đầu ra (stdout/stderr) đang bị "hút" vào một ống dẫn chứ không phải Terminal. Để tránh việc các chuỗi ký tự màu ANSI làm rác dữ liệu text, chúng đã **tự động vô hiệu hóa chế độ in màu**.

## 3. Cách giải quyết (Solution)
Để khôi phục màu sắc và vẫn hiển thị log theo thời gian thực (real-time), ta chỉ cần **không sử dụng** `stdout=subprocess.PIPE`. Khi không có cờ này, tiến trình con (subprocess) sẽ kế thừa trực tiếp màn hình Terminal hiện tại của Python, từ đó nhận diện đúng là TTY và bật lại màu sắc.

### Code cũ (bị mất màu do dùng PIPE)
```python
self.build_process = subprocess.Popen(
    [script_path], 
    cwd=root_dir, 
    stdout=subprocess.PIPE, 
    stderr=subprocess.STDOUT, 
    text=True, 
    bufsize=1
)
# Đọc và in log thủ công -> text thuần túy, không màu
for line in self.build_process.stdout:
    print(line, end='', flush=True)

self.build_process.wait()
```

### Code mới (đã sửa, giữ nguyên màu sắc)
```python
# Bỏ hoàn toàn việc pipe stdout/stderr để CMake/GCC giao tiếp thẳng với Terminal
self.build_process = subprocess.Popen(
    [script_path], 
    cwd=root_dir
)

# Chờ tiến trình chạy xong, log sẽ tự động nhả ra Terminal (có màu)
self.build_process.wait()
```

**Kết quả:**
Các trình biên dịch sẽ tự in log của chúng ra màn hình console của giao diện Python với đầy đủ màu sắc, đồng thời tốc độ in cũng mượt mà theo đúng thời gian thực.
