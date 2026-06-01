#ifndef HMC5883L_H
#define HMC5883L_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "hmc5883l_Warpper.h"

// Thanh ghi của HMC5883L
#define HMC5883L_REG_CONFIG_A 0x00
#define HMC5883L_REG_CONFIG_B 0x01
#define HMC5883L_REG_MODE     0x02
#define HMC5883L_REG_OUT_X_M  0x03
#define HMC5883L_REG_OUT_X_L  0x04
#define HMC5883L_REG_OUT_Z_M  0x05
#define HMC5883L_REG_OUT_Z_L  0x06
#define HMC5883L_REG_OUT_Y_M  0x07
#define HMC5883L_REG_OUT_Y_L  0x08
#define HMC5883L_REG_STATUS   0x09
#define HMC5883L_REG_IDENT_A  0x0A
#define HMC5883L_REG_IDENT_B  0x0B
#define HMC5883L_REG_IDENT_C  0x0C

// Cấu hình cho thanh ghi CONFIG_A (0x00)
#define HMC5883L_AVG_1          (0x00 << 5) // 1 mẫu trung bình
#define HMC5883L_AVG_2          (0x01 << 5) // 2 mẫu
#define HMC5883L_AVG_4          (0x02 << 5) // 4 mẫu
#define HMC5883L_AVG_8          (0x03 << 5) // 8 mẫu
#define HMC5883L_ODR_0_75HZ     (0x00 << 2) // 0.75 Hz
#define HMC5883L_ODR_1_5HZ      (0x01 << 2) // 1.5 Hz
#define HMC5883L_ODR_3HZ        (0x02 << 2) // 3 Hz
#define HMC5883L_ODR_7_5HZ      (0x03 << 2) // 7.5 Hz
#define HMC5883L_ODR_15HZ       (0x04 << 2) // 15 Hz
#define HMC5883L_ODR_30HZ       (0x05 << 2) // 30 Hz
#define HMC5883L_ODR_75HZ       (0x06 << 2) // 75 Hz
#define HMC5883L_MODE_NORMAL    (0x00)      // Đo bình thường
#define HMC5883L_MODE_POS_BIAS  (0x01)      // Positive bias
#define HMC5883L_MODE_NEG_BIAS  (0x02)      // Negative bias

// Cấu hình gain cho HMC5883L (thanh ghi CONFIG_B)
#define HMC5883L_GAIN_0_88G     0x00  // Gain 0.88 Gauss, 1370 LSB/Gauss
#define HMC5883L_GAIN_1_3G      0x20  // Gain 1.3 Gauss, 1090 LSB/Gauss
#define HMC5883L_GAIN_1_9G      0x40  // Gain 1.9 Gauss, 820 LSB/Gauss
#define HMC5883L_GAIN_2_5G      0x60  // Gain 2.5 Gauss, 660 LSB/Gauss
#define HMC5883L_GAIN_4_0G      0x80  // Gain 4.0 Gauss, 440 LSB/Gauss
#define HMC5883L_GAIN_4_7G      0xA0  // Gain 4.7 Gauss, 390 LSB/Gauss
#define HMC5883L_GAIN_5_6G      0xC0  // Gain 5.6 Gauss, 330 LSB/Gauss
#define HMC5883L_GAIN_8_1G      0xE0  // Gain 8.1 Gauss, 230 LSB/Gauss

// Cấu hình chế độ đo cho thanh ghi MODE (0x02)
#define HMC5883L_MODE_CONTINUOUS 0x00
#define HMC5883L_MODE_SINGLE     0x01
#define HMC5883L_MODE_IDLE       0x02

// Độ nhạy tương ứng (LSB/Gauss)
#define HMC5883L_SENSITIVITY_0_88G  1370.0f
#define HMC5883L_SENSITIVITY_1_3G   1090.0f
#define HMC5883L_SENSITIVITY_1_9G   820.0f
#define HMC5883L_SENSITIVITY_2_5G   660.0f
#define HMC5883L_SENSITIVITY_4_0G   440.0f
#define HMC5883L_SENSITIVITY_4_7G   390.0f
#define HMC5883L_SENSITIVITY_5_6G   330.0f
#define HMC5883L_SENSITIVITY_8_1G   230.0f

// Cấu hình mặc định
#define HMC5883L_DEFAULT_GAIN           HMC5883L_GAIN_1_3G
#define HMC5883L_DEFAULT_SENSITIVITY    HMC5883L_SENSITIVITY_1_3G
#define HMC5883L_DEFAULT_MODE           HMC5883L_MODE_CONTINUOUS

// Cấu trúc cấu hình cho HMC5883L
typedef struct _HMC5883L_Config
{
    uint8_t avg_of_reg_a;   // Số mẫu trung bình (AVG_1, AVG_2, AVG_4, AVG_8)
    uint8_t odr_of_reg_a;   // Tốc độ dữ liệu đầu ra (ODR_0_75HZ, ..., ODR_75HZ)
    uint8_t mode_of_reg_a;  // Chế độ đo cho CONFIG_A (NORMAL, POS_BIAS, NEG_BIAS)
    uint8_t mode;           // Chế độ đo cho MODE (CONTINUOUS, SINGLE, IDLE)

    uint8_t gain;           // Gain (GAIN_0_88G, ..., GAIN_8_1G)
    float sensitivity;      // Độ nhạy tương ứng với gain (LSB/Gauss)
} HMC5883L_Config;

// Cấu trúc thông tin cảm biến HMC5883L
extern HMC5883LInfor   HMC5883LDefaultInfor;
extern HMC5883L_Config HMC5883LDefaultConfig;

// Khởi tạo cảm biến HMC5883L
bool HMC5883L_Init(HMC5883LInfor *hmc, HMC5883L_Config* config);
// Đọc dữ liệu từ cảm biến
bool HMC5883L_GetData(HMC5883LInfor *hmc, HMC5883L_Config* config);
// Calib 
void HMC5883L_Calibrate(HMC5883LInfor *hmc, HMC5883L_Config* config);

#endif