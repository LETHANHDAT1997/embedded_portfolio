#ifndef __HMC5883L_WARPPER_H
#define __HMC5883L_WARPPER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#define HMC5883L_IS_BYPASS_MPU6050_ENABLE  false

#ifdef RASPBERRY_PI_ZERO_2W
#include <pigpio.h>

// Địa chỉ I2C của MPU6050 (7-bit, không dịch trái)
#define HMC5883L_MPU6050_ADDR            0x68
#define HMC5883L_MPU6050_RA_INT_PIN_CFG  0x37 // Thanh ghi Interrupt Pin Config
#define HMC5883L_MPU6050_BYPASS_ENABLE   0x02 // Bypass I2C để kết nối với cảm biến từ kế
#define HMC5883L_ADDRESS                 0x1E // Địa chỉ I2C của HMC5883L (7-bit)
#define HMC5883L_I2C_TIMEOUT             100            // Timeout cho I2C (ms)

// Cấu trúc dữ liệu cho cảm biến HMC5883L
typedef struct _HMC5883LInfor
{
    int handle_hi2c;
    float mag_x;
    float mag_y;
    float mag_z;
    float offset_x;
    float offset_y;
    float offset_z;
    float scale_x;
    float scale_y;
    float scale_z;
} HMC5883LInfor;

// // Cấu hình mặc định cho HMC5883LInfor
// HMC5883LInfor HMC5883LDefaultInfor = 
// {
//     .handle_hi2c    = -1,
//     .mag_x          = 0.0f,
//     .mag_y          = 0.0f,
//     .mag_z          = 0.0f,
//     .offset_x       = 0.0f,
//     .offset_y       = 0.0f,
//     .offset_z       = 0.0f,
//     .scale_x        = 1.0f,
//     .scale_y        = 1.0f,
//     .scale_z        = 1.0f
// };

// Cấu hình cho HMC5883L
bool HMC5883L_I2C_Init(HMC5883LInfor *hmc) ;
bool HMC5883L_WriteRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t value) ;
bool HMC5883L_ReadRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t *data, uint8_t length) ;
void HMC5883L_DelayUs(uint32_t us);
#endif

#ifdef STM32F446xx
#include "platform_support.h"
/* I2C mặc định sử dụng cho HMC5883L */
extern I2C_HandleTypeDef hi2c1;
#define POINTER_TO_I2C_HANDLE_HMC5883L  &hi2c1

// Địa chỉ I2C của MPU6050 (7-bit, không dịch trái)
#define HMC5883L_MPU6050_ADDR            (0x68 << 1)
#define HMC5883L_MPU6050_RA_INT_PIN_CFG  0x37           // Thanh ghi Interrupt Pin Config
#define HMC5883L_MPU6050_BYPASS_ENABLE   0x02           // Bypass I2C để kết nối với cảm biến từ kế
#define HMC5883L_ADDRESS                 (0x1E << 1)    // Địa chỉ I2C của HMC5883L (dịch trái 1 bit do HAL dùng 7-bit address)
#define HMC5883L_I2C_TIMEOUT             100            // Timeout cho I2C (ms)

// Cấu trúc dữ liệu cho cảm biến HMC5883L
typedef struct _HMC5883LInfor
{
    I2C_HandleTypeDef* handle_hi2c;
    float mag_x;
    float mag_y;
    float mag_z;
    float offset_x;
    float offset_y;
    float offset_z;
    float scale_x;
    float scale_y;
    float scale_z;
} HMC5883LInfor;

// // Cấu hình mặc định cho HMC5883LInfor
// HMC5883LInfor HMC5883LDefaultInfor = 
// {
//     .handle_hi2c    = NULL,
//     .mag_x          = 0.0f,
//     .mag_y          = 0.0f,
//     .mag_z          = 0.0f,
//     .offset_x       = 0.0f,
//     .offset_y       = 0.0f,
//     .offset_z       = 0.0f,
//     .scale_x        = 1.0f,
//     .scale_y        = 1.0f,
//     .scale_z        = 1.0f
// };

// Cấu hình cho HMC5883L
bool HMC5883L_I2C_Init(HMC5883LInfor *hmc) ;
bool HMC5883L_WriteRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t value) ;
bool HMC5883L_ReadRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t *data, uint8_t length) ;
void HMC5883L_DelayUs(uint32_t us);
void HMC5883L_Close(HMC5883LInfor *hmc) ;

#endif


#ifdef __cplusplus
}
#endif

#endif // HMC5883L_WARPPER_H