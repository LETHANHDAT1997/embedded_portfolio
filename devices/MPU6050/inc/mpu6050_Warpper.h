#ifndef MPU6050_WARPPER_H
#define MPU6050_WARPPER_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RASPBERRY_PI_ZERO_2W
#include <pigpio.h>
#include <unistd.h>

#define MPU6050_ADDR            0x68    // thư viện sẽ tự dịch bit sang trái
#define MPU6050_I2C_TIMEOUT     100     // Timeout cho I2C (ms)  

// Cấu trúc dữ liệu cho MPU6050
typedef struct _mpu6050 
{
    int i2c_handle;       // pigpio I2C handle
    float acc_x;        // Gia tốc trục X (g)
    float acc_y;        // Gia tốc trục Y (g)
    float acc_z;        // Gia tốc trục Z (g)
    float temperature;  // Nhiệt độ (°C)
    float gyro_x;       // Tốc độ góc trục X (°/s)
    float gyro_y;       // Tốc độ góc trục Y (°/s)
    float gyro_z;       // Tốc độ góc trục Z (°/s)
} Mpu6050Infor;

// // Cấu hình mặc định cho MPU6050
// Mpu6050Infor MPU6050DefaultInfor = 
// {
//     .i2c_handle     = -1,  // Chưa mở kênh I2C
//     .acc_x          = 0.0f,
//     .acc_y          = 0.0f,
//     .acc_z          = 0.0f,
//     .temperature    = 0.0f,
//     .gyro_x         = 0.0f,
//     .gyro_y         = 0.0f,
//     .gyro_z         = 0.0f
// };

bool MPU6050_I2C_Init(Mpu6050Infor *mpu6050) ;
bool MPU6050_Writebyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t val) ;
bool MPU6050_Readbyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t* data) ;
bool MPU6050_Readbytes(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t len, uint8_t* data) ;

#endif

#ifdef STM32F446xx
#include "platform_support.h"

#define MPU6050_ADDR            (0x68 << 1)    // STM32 HAL requires address shifted left
#define MPU6050_I2C_TIMEOUT     100     // Timeout cho I2C (ms)

/* I2C mặc định sử dụng cho MPU6050 */
extern I2C_HandleTypeDef hi2c1;
#define POINTER_TO_I2C_HANDLE_MPU6050  &hi2c1

// Cấu trúc dữ liệu cho MPU6050
typedef struct _mpu6050 
{
    I2C_HandleTypeDef *i2c_handle; // STM32 HAL I2C handle
    float acc_x;        // Gia tốc trục X (g)
    float acc_y;        // Gia tốc trục Y (g)
    float acc_z;        // Gia tốc trục Z (g)
    float temperature;  // Nhiệt độ (°C)
    float gyro_x;       // Tốc độ góc trục X (°/s)
    float gyro_y;       // Tốc độ góc trục Y (°/s)
    float gyro_z;       // Tốc độ góc trục Z (°/s)
} Mpu6050Infor;

// // Cấu hình mặc định cho MPU6050
// Mpu6050Infor MPU6050DefaultInfor = 
// {
//     .i2c_handle     = NULL,  // Chưa mở kênh I2C
//     .acc_x          = 0.0f,
//     .acc_y          = 0.0f,
//     .acc_z          = 0.0f,
//     .temperature    = 0.0f,
//     .gyro_x         = 0.0f,
//     .gyro_y         = 0.0f,
//     .gyro_z         = 0.0f
// };

void MPU6050_DelayUs(uint32_t us) ;
bool MPU6050_I2C_Init(Mpu6050Infor *mpu6050) ;
bool MPU6050_Writebyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t val) ;
bool MPU6050_Readbyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t* data) ;
bool MPU6050_Readbytes(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t len, uint8_t* data) ;
void MPU6050_Close(Mpu6050Infor *mpu6050) ;


#endif

#ifdef __cplusplus
}
#endif

#endif // MPU6050_WARPPER_H