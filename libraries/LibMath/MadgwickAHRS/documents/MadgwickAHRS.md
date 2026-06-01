Đây là mã nguồn gốc của bộ lọc **MadgwickAHRS** (Attitude and Heading Reference System), một giải thuật phổ biến để hợp nhất dữ liệu từ **gyro, accel, và magnetometer** thành góc nghiêng (roll–pitch–yaw).
Dưới đây là phần **giải thích chi tiết từng hàm** trong file `MadgwickAHRS.c`:

---

### 🧩 1. `void Madgwick_init(Madgwick *filter)`

**Chức năng:**
Khởi tạo cấu trúc `filter` với giá trị mặc định ban đầu.

**Ý nghĩa các trường:**

* `beta`: hằng số tỷ lệ của bộ lọc (hệ số hội tụ, càng lớn càng nhạy nhưng nhiễu hơn).
* `q0–q3`: giá trị quaternion ban đầu, (1,0,0,0) nghĩa là không xoay.
* `invSampleFreq`: nghịch đảo tần số lấy mẫu, mặc định 1/512 Hz.
* `anglesComputed`: cờ cho biết đã tính góc roll–pitch–yaw hay chưa.

---

### 🧩 2. `void Madgwick_begin(Madgwick *filter, float sampleFrequency)`

**Chức năng:**
Cập nhật tần số lấy mẫu của cảm biến (ví dụ 100Hz, 200Hz...).
Hàm này chỉ thay `invSampleFreq = 1 / sampleFrequency`.

---

### 🧭 3. `void Madgwick_update(...)`

**Đây là lõi của giải thuật Madgwick AHRS (dùng cả gia tốc + từ kế + gyro).**

**Tham số:**

* `gx, gy, gz`: tốc độ quay từ con quay (độ/giây)
* `ax, ay, az`: gia tốc từ accelerometer
* `mx, my, mz`: từ trường từ magnetometer

**Quy trình:**

1. **Kiểm tra từ kế:** nếu `mx = my = mz = 0` thì từ kế hỏng, fallback sang `Madgwick_updateIMU`.
2. **Chuyển gyro sang rad/s:** nhân với π/180.
3. **Tính đạo hàm quaternion từ gyro:**
   [
   \dot{q} = 0.5 * q \otimes \omega
   ]
   (phép nhân quaternion với vận tốc góc)
4. **Chuẩn hóa gia tốc và từ trường.**
5. **Tính hướng từ trường Trái Đất** (`hx, hy, _2bx, _2bz`).
6. **Tính gradient descent step (`s0..s3`):** hiệu chỉnh quaternion dựa trên sai lệch giữa đo thực tế và dự đoán từ quaternion hiện tại.
7. **Chuẩn hóa vector gradient.**
8. **Hiệu chỉnh quaternion theo sai số:**
   [
   qDot -= \beta * s
   ]
9. **Tích phân theo thời gian mẫu → cập nhật quaternion.**
10. **Chuẩn hóa lại quaternion (độ dài = 1).**

Kết quả: quaternion mới biểu diễn tư thế (orientation) hiện tại.

---

### 🌀 4. `void Madgwick_updateIMU(...)`

**Tương tự như trên nhưng không dùng magnetometer.**

Dành cho hệ thống **IMU 6 trục (gyro + accel)**.
Giải thuật đơn giản hơn, chỉ dựa trên gia tốc để ước lượng hướng trọng lực → hiệu chỉnh drift gyro.

Cấu trúc:

1. Chuyển gyro sang rad/s
2. Tính `qDot` từ gyro
3. Chuẩn hóa accelerometer
4. Tính gradient descent dựa trên sai lệch trọng lực
5. Áp dụng phản hồi β
6. Cập nhật quaternion
7. Chuẩn hóa kết quả

---

### ⚙️ 5. `static float invSqrt(float x)`

**Tính 1/√x bằng thuật toán “Fast Inverse Square Root” nổi tiếng của Quake III.**

* Dùng trick bit-level (`0x5f3759df`) để ước lượng ban đầu.
* Sau đó lặp Newton-Raphson hai lần để cải thiện độ chính xác.

**Mục đích:**
Tăng tốc độ chuẩn hóa vector trong vi điều khiển, nhanh hơn `1.0f / sqrtf(x)` rất nhiều.

---

### 🎯 6. `static void computeAngles(Madgwick *filter)`

**Tính toán góc Roll–Pitch–Yaw từ quaternion:**

Công thức:

```c
roll  = atan2(q0*q1 + q2*q3, 0.5 - q1² - q2²)
pitch = asin(-2*(q1*q3 - q0*q2))
yaw   = atan2(q1*q2 + q0*q3, 0.5 - q2² - q3²)
```

* Roll → xoay quanh trục X
* Pitch → quanh trục Y
* Yaw → quanh trục Z
* Lưu vào struct và đánh dấu `anglesComputed = 1`.

---

### 🧮 7. `Madgwick_getRoll / getPitch / getYaw`

**Trả về góc theo độ.**

* Nếu góc chưa được tính → gọi `computeAngles`.
* Nhân thêm `57.29578f` (rad → deg).
* `getYaw` cộng thêm 180° để luôn dương (0–360°).

---

### 🧮 8. `Madgwick_getRollRadians / getPitchRadians / getYawRadians`

**Tương tự như trên**, nhưng giữ đơn vị **radian**.

---

### 🧱 Tổng quan hoạt động:

Mỗi chu kỳ lấy mẫu (ví dụ 100Hz):

```c
Madgwick_update(&filter, gx, gy, gz, ax, ay, az, mx, my, mz);
float roll = Madgwick_getRoll(&filter);
float pitch = Madgwick_getPitch(&filter);
float yaw = Madgwick_getYaw(&filter);
```

