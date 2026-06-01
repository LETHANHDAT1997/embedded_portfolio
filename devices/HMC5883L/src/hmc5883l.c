#include "hmc5883l.h"
#include <unistd.h> // Để sử dụng sleep
#include <math.h>

#define CALIBRATION_LOOPS   1000 // 1000 lần lặp x 10ms = 10 giây
#define OVERFLOW_THRESHOLD  32767 // của 32767 (giới hạn 16-bit)

// Cấu hình mặc định cho HMC5883LInfor
HMC5883LInfor HMC5883LDefaultInfor = 
{
    .handle_hi2c    = NULL,
    .mag_x          = 0.0f,
    .mag_y          = 0.0f,
    .mag_z          = 0.0f,
    .offset_x       = 0.0f,
    .offset_y       = 0.0f,
    .offset_z       = 0.0f,
    .scale_x        = 1.0f,
    .scale_y        = 1.0f,
    .scale_z        = 1.0f
};

// Cấu hình mặc định cho HMC5883L
HMC5883L_Config HMC5883LDefaultConfig = 
{
    .avg_of_reg_a   = HMC5883L_AVG_8,               // AVG_8
    .odr_of_reg_a   = HMC5883L_ODR_15HZ,            // ODR_0_75HZ
    .mode_of_reg_a  = HMC5883L_MODE_NORMAL,         // NORMAL
    .gain           = HMC5883L_DEFAULT_GAIN,        // GAIN_1_3G
    .sensitivity    = HMC5883L_DEFAULT_SENSITIVITY, // 109
    .mode           = HMC5883L_MODE_CONTINUOUS
};

// Khởi tạo cảm biến
bool HMC5883L_Init(HMC5883LInfor *hmc, HMC5883L_Config* config) 
{

    if(HMC5883L_I2C_Init(hmc) == false)
    {
        // printf("Không thể khởi tạo spi cho HCM5883L\n");
        return false;
    }

    // Cấu hình thanh ghi CONFIG_A (avg, odr, mode_a)
    uint8_t config_of_reg_a = config->avg_of_reg_a | config->odr_of_reg_a | config->mode_of_reg_a;
    if (HMC5883L_WriteRegister(hmc, HMC5883L_REG_CONFIG_A, config_of_reg_a) == false) 
    {
        return false;
    }
    // Cấu hình mức độ lợi thanh ghi CONFIG_B
    if (HMC5883L_WriteRegister(hmc, HMC5883L_REG_CONFIG_B, config->gain) == false) 
    {
        return false;
    }
    // Chế độ liên tục thanh ghi REG_MODE
    if (HMC5883L_WriteRegister(hmc, HMC5883L_REG_MODE, config->mode) == false) 
    {
        return false;
    }
    
    return true;
}

// Hiệu chỉnh cảm biến
void HMC5883L_Calibrate(HMC5883LInfor *hmc, HMC5883L_Config* config) 
{
    float mag_x_min = 32767.0f, mag_x_max = -32768.0f;
    float mag_y_min = 32767.0f, mag_y_max = -32768.0f;
    float mag_z_min = 32767.0f, mag_z_max = -32768.0f;
    
    // printf("Xoay cảm biến trong 10 giây để hiệu chỉnh...\n");
    for (uint32_t i = 0; i < CALIBRATION_LOOPS; i++)
    {
        HMC5883L_GetData(hmc,config);
        mag_x_min = (hmc->mag_x < mag_x_min) ? hmc->mag_x : mag_x_min;
        mag_x_max = (hmc->mag_x > mag_x_max) ? hmc->mag_x : mag_x_max;
        mag_y_min = (hmc->mag_y < mag_y_min) ? hmc->mag_y : mag_y_min;
        mag_y_max = (hmc->mag_y > mag_y_max) ? hmc->mag_y : mag_y_max;
        mag_z_min = (hmc->mag_z < mag_z_min) ? hmc->mag_z : mag_z_min;
        mag_z_max = (hmc->mag_z > mag_z_max) ? hmc->mag_z : mag_z_max;
        HMC5883L_DelayUs(10000); // Đợi 10ms
    }
    
    hmc->offset_x   = (mag_x_max + mag_x_min) / 2.0f;
    hmc->offset_y   = (mag_y_max + mag_y_min) / 2.0f;
    hmc->offset_z   = (mag_z_max + mag_z_min) / 2.0f;
    hmc->scale_x    = (mag_x_max - mag_x_min) / 2.0f;
    hmc->scale_y    = (mag_y_max - mag_y_min) / 2.0f;
    hmc->scale_z    = (mag_z_max - mag_z_min) / 2.0f;
    float avg_scale = (hmc->scale_x + hmc->scale_y + hmc->scale_z) / 3.0f;
    hmc->scale_x    = avg_scale / hmc->scale_x;
    hmc->scale_y    = avg_scale / hmc->scale_y;
    hmc->scale_z    = avg_scale / hmc->scale_z;
}

// Đọc dữ liệu từ cảm biến
bool HMC5883L_GetData(HMC5883LInfor *hmc, HMC5883L_Config* config) 
{
    uint8_t status;
    // Kiểm tra trạng thái
    if (!HMC5883L_ReadRegister(hmc, HMC5883L_REG_STATUS, &status, 1)) 
    {
        // printf("Lỗi đọc thanh ghi trạng thái\n");
        return false;
    }

    // Kiểm tra dữ liệu sẵn sàng (bit 0)
    if (status & 0x01) 
    {
        uint8_t rawData[6];
        if (HMC5883L_ReadRegister(hmc, HMC5883L_REG_OUT_X_M, rawData, 6) != true)
        {
            return false;
        }
        
        // // Kiểm tra bão hòa
        // if (abs(raw_x) > OVERFLOW_THRESHOLD || abs(raw_y) > OVERFLOW_THRESHOLD || abs(raw_z) > OVERFLOW_THRESHOLD) 
        // {
        //     // printf("Dữ liệu bão hòa: X=%d, Y=%d, Z=%d\n", raw_x, raw_y, raw_z);
        //     return false;
        // }

        // Chuyển đổi sang Gauss (gain = 1090 LSB/Gauss)
        hmc->mag_x = ((int16_t)((rawData[0] << 8) | rawData[1]) / config->sensitivity - hmc->offset_x) * hmc->scale_x;
        hmc->mag_z = ((int16_t)((rawData[2] << 8) | rawData[3]) / config->sensitivity - hmc->offset_z) * hmc->scale_z;
        hmc->mag_y = ((int16_t)((rawData[4] << 8) | rawData[5]) / config->sensitivity - hmc->offset_y) * hmc->scale_y;

        // printf("Calibrated X: %.4f, Y: %.4f, Z: %.4f (Gauss)\n", hmc->mag_x, hmc->mag_y, hmc->mag_z);

        // // Xử lý giá trị âm
        // if (hmc->mag_x > 32767) hmc->mag_x -= 65536;
        // if (hmc->mag_y > 32767) hmc->mag_y -= 65536;
        // if (hmc->mag_z > 32767) hmc->mag_z -= 65536;
    }
    else 
    {
        // printf("Dữ liệu chưa sẵn sàng\n");
        return false;
    }
    return true;
}

