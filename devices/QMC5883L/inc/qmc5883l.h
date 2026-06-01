#ifndef __QMC5883L_H
#define __QMC5883L_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "qmc5883l_Warpper.h"

// Địa chỉ I2C và thanh ghi QMC5883L (theo datasheet)
#define QMC5883L_ADDRESS                0x0D // Địa chỉ 7-bit của QMC5883L
#define QMC5883L_REG_DATA_X_L           0x00 // Thanh ghi dữ liệu X thấp
#define QMC5883L_REG_DATA_X_H           0x01 // Thanh ghi dữ liệu X cao
#define QMC5883L_REG_DATA_Y_L           0x02 // Thanh ghi dữ liệu Y thấp
#define QMC5883L_REG_DATA_Y_H           0x03 // Thanh ghi dữ liệu Y cao
#define QMC5883L_REG_DATA_Z_L           0x04 // Thanh ghi dữ liệu Z thấp
#define QMC5883L_REG_DATA_Z_H           0x05 // Thanh ghi dữ liệu Z cao
#define QMC5883L_REG_STATUS             0x06 // Thanh ghi trạng thái
#define QMC5883L_REG_CONFIG_1           0x09 // Thanh ghi cấu hình 1 (OSR, RNG, ODR, MODE)
#define QMC5883L_REG_CONFIG_2           0x0A // Thanh ghi cấu hình 2 (ngắt, reset)
#define QMC5883L_REG_IDENT              0x0D // Thanh ghi định danh
#define QMC5883L_REG_SET_RESET_PERIOD   0x0B // Set/Reset Period Register

// Cấu hình phổ biến cho QMC5883L
#define QMC5883L_MODE_STANDBY       0x00 // Chế độ đo standby
#define QMC5883L_MODE_CONTINUOUS    0x01 // Chế độ đo liên tục
#define QMC5883L_OSR_512            0x00 // Tỷ lệ lấy mẫu 512
#define QMC5883L_OSR_256            0x40 // Tỷ lệ lấy mẫu 256
#define QMC5883L_OSR_128            0x80 // Tỷ lệ lấy mẫu 128
#define QMC5883L_OSR_64             0xC0 // Tỷ lệ lấy mẫu 64
#define QMC5883L_RNG_2G             0x00 // Dải đo ±2 Gauss
#define QMC5883L_RNG_8G             0x20 // Dải đo ±8 Gauss
#define QMC5883L_ODR_10HZ           0x00 // Tốc độ 10Hz
#define QMC5883L_ODR_50HZ           0x04 // Tốc độ 50Hz
#define QMC5883L_ODR_100HZ          0x08 // Tốc độ 100Hz
#define QMC5883L_ODR_200HZ          0x0C // Tốc độ 200Hz

// Cấu hình range (0x0B)
#define QMC5883L_RANGE_2G               0x01
#define QMC5883L_RANGE_8G               0x11
#define QMC5883L_SENSITIVITY_2G         12000.0f
#define QMC5883L_SENSITIVITY_8G         3000.0f
#define QMC5883L_DEFAULT_RESET_CONFIG_2 0x80 // Soft reset value for CONFIG_2 register

// Cấu hình mặc định
#define QMC5883L_DEFAULT_RANGE          QMC5883L_RANGE_2G
#define QMC5883L_DEFAULT_SENSITIVITY    QMC5883L_SENSITIVITY_2G

// Cấu hình cho QMC5883L
typedef struct _QMC5883L_Config
{
    uint8_t mode;   // Chế độ đo: standby hoặc continuous
    uint8_t osr;    // Tỷ lệ lấy mẫu: OSR
    uint8_t rng;    // Dải đo: ±2G hoặc ±8G
    uint8_t odr;    // Tốc độ lấy mẫu (Hz)

    uint8_t gain;  // range đo gain
    float   sensitivity; // Độ nhạy (LSB/Gauss)
} QMC5883L_Config;

// Cấu trúc thông tin cảm biến QMC5883L
extern QMC5883LInfor   QMC5883LDefaultInfor;
extern QMC5883L_Config QMC5883LDefaultConfig;

// Hàm khởi tạo QMC5883L
bool    QMC5883LInit(QMC5883LInfor *qmc, QMC5883L_Config* Config);
bool    QMC5883LGetData(QMC5883LInfor *qmc, QMC5883L_Config* Config);
bool    QMC5883LStandby(QMC5883LInfor *qmc);
bool    QMC5883LReset(QMC5883LInfor *qmc);
float   QMC5883LReadHeading(QMC5883LInfor *qmc, QMC5883L_Config* Config);
void    QMC5883LDenit(QMC5883LInfor *qmc);
void    QMC5883LCalibrate(QMC5883LInfor *hmc,QMC5883L_Config* Config);


#endif