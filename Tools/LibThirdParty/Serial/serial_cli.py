import json
import serial
import serial.tools.list_ports
import sys
import threading
import os
import codecs

CONFIG_FILE = "config.json"

def read_config(filename):
    """Đọc file cấu hình JSON."""
    try:
        with open(filename, 'r', encoding='utf-8') as f:
            return json.load(f)
    except FileNotFoundError:
        print(f"Lỗi: Không tìm thấy file cấu hình '{filename}'.")
        sys.exit(1)
    except json.JSONDecodeError:
        print(f"Lỗi: Định dạng file '{filename}' không hợp lệ. Vui lòng kiểm tra lại cấu trúc JSON.")
        sys.exit(1)

def receive_data(ser, display_mode='auto'):
    """Luồng (Thread) nhận dữ liệu từ cổng Serial và in ra màn hình."""
    # Khởi tạo bộ giải mã UTF-8 tăng trưởng
    # 'replace' cho chế độ chuỗi để thay thế các byte thực sự lỗi
    # 'strict' cho chế độ tự động để phát hiện dữ liệu nhị phân thực sự
    errors = 'replace' if display_mode == 'string' else 'strict'
    decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)
    
    while True:
        try:
            # Sử dụng read(1) làm lệnh chặn (blocking read) để không tốn CPU (tránh busy-wait).
            # Lệnh này sẽ chờ cho đến khi có ít nhất 1 byte được nhận hoặc hết timeout.
            data = ser.read(1)
            if not data:
                continue  # Hết timeout mà không có dữ liệu, tiếp tục chờ
            
            # Nếu có thêm dữ liệu đang đợi trong bộ đệm, đọc hết một lượt để xử lý nhanh
            if ser.in_waiting > 0:
                data += ser.read(ser.in_waiting)
                
            if display_mode == 'hex':
                print(f"{data.hex(' ')} ", end='', flush=True)
            else:
                try:
                    # Sử dụng incremental decoder để ghép nối các mảnh UTF-8 bị chia cắt qua các gói
                    text = decoder.decode(data)
                    if text:
                        print(text, end='', flush=True)
                except UnicodeDecodeError:
                    # Nếu thực sự xảy ra lỗi giải mã ở chế độ 'auto', in dữ liệu thô dạng hex
                    # Đồng thời reset bộ giải mã để tiếp tục xử lý các gói sau
                    decoder.reset()
                    print(f"\n[Raw Data]: {data.hex(' ')}")
        except serial.SerialException as e:
            print(f"\n[Serial Error]: Mất kết nối hoặc có lỗi khi nhận: {e}")
            break
        except Exception as e:
            print(f"\n[Error]: Lỗi không mong đợi trong quá trình nhận: {e}")
            break

def main():
    # Lấy đường dẫn tuyệt đối của thư mục chứa script để đọc đúng file config
    script_dir = os.path.dirname(os.path.abspath(__file__))
    config_path = os.path.join(script_dir, CONFIG_FILE)
    
    print(f"Đang đọc cấu hình từ: {config_path} ...")
    config = read_config(config_path)
    
    # Quét các thiết bị Serial khả dụng
    ports = serial.tools.list_ports.comports()
    available_ports = [p.device for p in ports]
    
    print("\nCác thiết bị Serial khả dụng:")
    if not available_ports:
        print(" (Không tìm thấy thiết bị nào)")
    else:
        for p in ports:
            print(f" - {p.device}: {p.description}")
            
    port = input("\nNhập tên port mong muốn (VD: COM1): ").strip()
    
    if not port or port not in available_ports:
        print("\n[Cảnh báo]: Bạn chưa nhập tên port hoặc port không tồn tại. Đang dừng chương trình an toàn...")
        sys.exit(1)
        
    print("\nChọn định dạng hiển thị dữ liệu nhận:")
    print(" 1. Chuỗi (Luôn giải mã thành chuỗi, bỏ qua lỗi)")
    print(" 2. Hex (Luôn hiển thị dạng Hex)")
    print(" 3. Tự động (Thử giải mã chuỗi, in Hex nếu có lỗi) [Mặc định]")
    mode_input = input("Lựa chọn của bạn (1/2/3): ").strip()
    
    if mode_input == '1':
        display_mode = 'string'
    elif mode_input == '2':
        display_mode = 'hex'
    else:
        display_mode = 'auto'
        
    # Đọc tham số, sử dụng giá trị mặc định nếu không có trong file JSON
    baudrate = config.get('baudrate', 115200)
    bytesize = config.get('bytesize', 8)
    parity = config.get('parity', 'N')
    stopbits = config.get('stopbits', 1)
    timeout = config.get('timeout', 1)
    
    print(f"Đang cố gắng kết nối tới {port} với tốc độ {baudrate} baud...")
    
    try:
        ser = serial.Serial(
            port=port,
            baudrate=baudrate,
            bytesize=bytesize,
            parity=parity,
            stopbits=stopbits,
            timeout=timeout
        )
        print("Kết nối thành công!\n" + "-"*40)
        print("Gõ tin nhắn và nhấn Enter để gửi. Nhấn Ctrl+C để thoát.")
        print("-" * 40)
        
        # Khởi chạy luồng chạy ngầm để liên tục nhận dữ liệu
        rx_thread = threading.Thread(target=receive_data, args=(ser, display_mode), daemon=True)
        rx_thread.start()
        
        # Luồng chính để nhập và gửi dữ liệu đi
        while True:
            try:
                user_input = input()
                # Có thể tùy chỉnh '\r\n', '\n' hoặc '\r' tùy vào thiết bị nhận
                payload = user_input + "\r\n" 
                ser.write(payload.encode('utf-8'))
            except KeyboardInterrupt:
                print("\nĐang thoát chương trình...")
                break
                
    except serial.SerialException as e:
        print(f"\nLỗi: Không thể kết nối tới {port}. Xin hãy đảm bảo thiết bị đang kết nối và chưa bị phần mềm khác chiếm giữ.\nChi tiết: {e}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nĐang thoát chương trình...")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()
            print("Đã đóng kết nối cổng Serial.")

if __name__ == "__main__":
    main()
