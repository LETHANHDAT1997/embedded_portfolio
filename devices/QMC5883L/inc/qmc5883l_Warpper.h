#ifndef QMC5883L_WARPPER_H
#define QMC5883L_WARPPER_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define QMC5883L_IS_BYPASS_MPU6050_ENABLE  true

#ifdef RASPBERRY_PI_ZERO_2W
#include <pigpio.h>
// Địa chỉ I2C của MPU6050 (7-bit, không dịch trái)
#define QMC5883L_MPU6050_ADDR            0x68
#define QMC5883L_MPU6050_RA_INT_PIN_CFG  0x37 // Thanh ghi Interrupt Pin Config
#define QMC5883L_MPU6050_BYPASS_ENABLE   0x02 // Bypass I2C để kết nối với cảm biến từ kế

// Cấu trúc thông tin QMC5883L
typedef struct _QMC5883LInfor 
{
    int i2c_handle;         // pigpio I2C handle
    uint8_t rawData[6];     // Raw data buffer
    float heading;          // Calculated heading in degrees
    float compass;          // Raw compass angle
    float mag_x;            // Từ trường trục X (Gauss)
    float mag_y;            // Từ trường trục Y (Gauss)
    float mag_z;            // Từ trường trục Z (Gauss)
    float offset_x;
    float offset_y;
    float offset_z;
    float scale_x;
    float scale_y;
    float scale_z;
} QMC5883LInfor;

// // Cấu hình mặc định cho QMC5883LInfor
// QMC5883LInfor QMC5883LDefaultInfor = 
// {
//     .i2c_handle = -1,
//     .heading    = 0.0f,
//     .compass    = 0.0f,
//     .mag_x      = 0.0f,
//     .mag_y      = 0.0f,
//     .mag_z      = 0.0f,
//     .offset_x   = 0.0f,
//     .offset_y   = 0.0f,
//     .offset_z   = 0.0f,
//     .scale_x    = 1.0f,
//     .scale_y    = 1.0f,
//     .scale_z    = 1.0f
// };

bool QMC5883L_I2C_Init(QMC5883LInfor *qmc) ;
bool QMC5883L_SPI_DeInit(QMC5883LInfor *qmc) ;
bool QMC5883L_WriteRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t value) ;
bool QMC5883L_ReadRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t *data, uint8_t length) ;
#endif // RASPBERRY_PI_ZERO_2W

#ifdef STM32F446xx
#include "platform_support.h"

/* I2C mặc định sử dụng cho QMC5883L */
extern I2C_HandleTypeDef hi2c1;
#define POINTER_TO_I2C_HANDLE_QMC5883L  &hi2c1

// Địa chỉ I2C của MPU6050 (7-bit, không dịch trái)
#define QMC5883L_MPU6050_ADDR            (0x68 << 1)
#define QMC5883L_MPU6050_RA_INT_PIN_CFG  0x37 // Thanh ghi Interrupt Pin Config
#define QMC5883L_MPU6050_BYPASS_ENABLE   0x02 // Bypass I2C để kết nối với cảm biến từ kế


// Cấu trúc thông tin QMC5883L
typedef struct _QMC5883LInfor 
{
    I2C_HandleTypeDef* i2c_handle;       // pigpio I2C handle
    uint8_t rawData[6];                 // Raw data buffer
    float heading;                      // Calculated heading in degrees
    float compass;                      // Raw compass angle
    float mag_x;                        // Từ trường trục X (Gauss)
    float mag_y;                        // Từ trường trục Y (Gauss)
    float mag_z;                        // Từ trường trục Z (Gauss)
    float offset_x;
    float offset_y;
    float offset_z;
    float scale_x;
    float scale_y;
    float scale_z;
} QMC5883LInfor;

bool QMC5883L_I2C_Init(QMC5883LInfor *qmc) ;
bool QMC5883L_SPI_DeInit(QMC5883LInfor *qmc) ;
bool QMC5883L_WriteRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t value) ;
bool QMC5883L_ReadRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t *data, uint8_t length) ;
void QMC5883l_DelayUs(uint32_t us) ;

#endif

#endif