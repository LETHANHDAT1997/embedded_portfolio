#ifndef _MPU6050_H_
#define _MPU6050_H_
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "mpu6050_Warpper.h"

/*
    Đối với Raspberry nhớ enable I2C bằng lệnh sudo raspi-config
    Sau đó vào sudo nano /boot/firmware/config.txt -> thêm dòng dtparam=i2c_baudrate=400000
 */

#define MPU6050_BYPASS_MPU6050  true

// Thanh ghi của MPU6050
#define MPU6050_RA_USER_CTRL    0x6A    // Thanh ghi User Control
#define MPU6050_RA_INT_PIN_CFG  0x37    // Thanh ghi Interrupt Pin Config
#define MPU6050_RA_PWR_MGMT_1   0x6B    // Thanh ghi Power Management 1
#define MPU6050_SMPRT_DIV       0x19    // Thanh ghi Sample Rate Divider
#define MPU6050_WHO_AM_I        0x75    // Thanh ghi Who Am I
#define MPU6050_CONFIG          0x1A    // Thanh ghi Configuration (DLPF)
#define MPU6050_GYRO_CONFIG     0x1B    // Thanh ghi Gyroscope Configuration
#define MPU6050_ACCEL_CONFIG    0x1C    // Thanh ghi Accelerometer Configuration
#define MPU6050_INT_ENABLE      0x38    // Thanh ghi Interrupt Enable
#define MPU6050_INT_STATUS      0x3A    // Thanh ghi Interrupt Status
#define MPU6050_ACCEL_XOUT_H    0x3B    // Thanh ghi Accelerometer X High
#define MPU6050_ACCEL_XOUT_L    0x3C    // Thanh ghi Accelerometer X Low
#define MPU6050_GYRO_XOUT_H     0x43    // Thanh ghi Gyroscope X High
#define MPU6050_PWR_MGMT_1      0x6B    //most important

#define MPU6050_INT_PORT        GPIOB
#define MPU6050_INT_PIN         GPIO_PIN_5

// Cấu hình DLPF (Digital Low Pass Filter, thanh ghi CONFIG)
#define MPU6050_DLPF_CFG_0      (0x00)  // 260 Hz (Acc), 256 Hz (Gyro)
#define MPU6050_DLPF_CFG_1      (0x01)  // 184 Hz (Acc), 188 Hz (Gyro)
#define MPU6050_DLPF_CFG_2      (0x02)  // 94 Hz (Acc), 98 Hz (Gyro)
#define MPU6050_DLPF_CFG_3      (0x03)  // 44 Hz (Acc), 42 Hz (Gyro)
#define MPU6050_DLPF_CFG_4      (0x04)  // 21 Hz (Acc), 20 Hz (Gyro)
#define MPU6050_DLPF_CFG_5      (0x05)  // 10 Hz (Acc), 10 Hz (Gyro)
#define MPU6050_DLPF_CFG_6      (0x06)  // 5 Hz (Acc), 5 Hz (Gyro)

// Cấu hình phạm vi con quay hồi chuyển (GYRO_CONFIG)
#define MPU6050_GYRO_FS_250     (0x00 << 3)  // ±250 °/s
#define MPU6050_GYRO_FS_500     (0x01 << 3)  // ±500 °/s
#define MPU6050_GYRO_FS_1000    (0x02 << 3)  // ±1000 °/s
#define MPU6050_GYRO_FS_2000    (0x03 << 3)  // ±2000 °/s

// Độ nhạy con quay hồi chuyển (LSB/(°/s))
#define MPU6050_GYRO_SENS_250   131.0f
#define MPU6050_GYRO_SENS_500   65.5f
#define MPU6050_GYRO_SENS_1000  32.8f
#define MPU6050_GYRO_SENS_2000  16.4f

// Cấu hình phạm vi gia tốc kế (ACCEL_CONFIG)
#define MPU6050_ACCEL_FS_2G     (0x00 << 3)  // ±2g
#define MPU6050_ACCEL_FS_4G     (0x01 << 3)  // ±4g
#define MPU6050_ACCEL_FS_8G     (0x02 << 3)  // ±8g
#define MPU6050_ACCEL_FS_16G    (0x03 << 3)  // ±16g

// Độ nhạy gia tốc kế (LSB/g)
#define MPU6050_ACCEL_SENS_2G   16384.0f
#define MPU6050_ACCEL_SENS_4G   8192.0f
#define MPU6050_ACCEL_SENS_8G   4096.0f
#define MPU6050_ACCEL_SENS_16G  2048.0f

// Cấu hình nguồn (PWR_MGMT_1)
#define MPU6050_CLOCK_INTERNAL  0x00  // Clock nội bộ 8 MHz
#define MPU6050_CLOCK_PLL_XGYRO 0x01  // PLL với X-axis gyro
#define MPU6050_CLOCK_PLL_YGYRO 0x02  // PLL với Y-axis gyro
#define MPU6050_CLOCK_PLL_ZGYRO 0x03  // PLL với Z-axis gyro
#define MPU6050_CLOCK_EXTERNAL  0x04  // Clock ngoài 32.768 kHz
#define MPU6050_CLOCK_STOP      0x07  // Dừng clock

// Cấu hình Sample Rate Divider (SMPRT_DIV)
// Sample Rate = 8 kHz / (1 + SMPRT_DIV)
#define MPU6050_SMPRT_DIV_8000HZ  0x00  // 8000 Hz
#define MPU6050_SMPRT_DIV_4000HZ  0x01  // 4000 Hz
#define MPU6050_SMPRT_DIV_2000HZ  0x03  // 2000 Hz
#define MPU6050_SMPRT_DIV_1000HZ  0x07  // 1000 Hz
#define MPU6050_SMPRT_DIV_500HZ   0x0F  // 500 Hz
#define MPU6050_SMPRT_DIV_200HZ   0x27  // ~200 Hz (8 kHz / 40)
#define MPU6050_SMPRT_DIV_100HZ   0x4F  // ~100 Hz (8 kHz / 80)
#define MPU6050_SMPRT_DIV_50HZ    0x9F  // ~50 Hz (8 kHz / 160)

// Cấu hình bypass (PIN_CFG)
#define MPU6050_BYPASS_ENABLE    0x02 // Bypass I2C để kết nối với cảm biến từ kế

// Cấu hình mặc định
#define MPU6050_DEFAULT_SMPRT_DIV      MPU6050_SMPRT_DIV_1000HZ
#define MPU6050_DEFAULT_DLPF_CFG       MPU6050_DLPF_CFG_0
#define MPU6050_DEFAULT_GYRO_FS        MPU6050_GYRO_FS_250
#define MPU6050_DEFAULT_GYRO_SENS      MPU6050_GYRO_SENS_250
#define MPU6050_DEFAULT_ACCEL_FS       MPU6050_ACCEL_FS_2G
#define MPU6050_DEFAULT_ACCEL_SENS     MPU6050_ACCEL_SENS_2G
#define MPU6050_DEFAULT_CLOCK          MPU6050_CLOCK_INTERNAL

// Cấu trúc cấu hình cho MPU6050
typedef struct _MPU6050_Config
{
    uint8_t smprt_div;      // Tốc độ lấy mẫu (SMPRT_DIV)
    uint8_t dlpf_cfg;       // Cấu hình bộ lọc số (DLPF_CFG)
    uint8_t gyro_fs;        // Phạm vi con quay hồi chuyển (GYRO_CONFIG)
    float gyro_sens;        // Độ nhạy con quay (LSB/(°/s))
    uint8_t accel_fs;       // Phạm vi gia tốc kế (ACCEL_CONFIG)
    float accel_sens;       // Độ nhạy gia tốc (LSB/g)
    uint8_t clock_source;   // Nguồn clock (PWR_MGMT_1)
} MPU6050_Config;

// Cấu hình mặc định cho MPU6050
extern Mpu6050Infor    MPU6050DefaultInfor;
extern MPU6050_Config  MPU6050DefaultConfig;

// Khai báo hàm
bool MPU6050_Init(Mpu6050Infor *mpu6050, MPU6050_Config* config);
bool MPU6050_GetData(Mpu6050Infor* mpu6050, MPU6050_Config* config);
void MPU6050_Close(Mpu6050Infor *mpu6050);

#endif /*_MPU6050_H_*/