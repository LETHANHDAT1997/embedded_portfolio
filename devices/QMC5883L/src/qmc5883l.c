#include "qmc5883l.h"
#include <unistd.h>
#include <math.h>

#define CALIBRATION_LOOPS 1000 // 1000 lần lặp x 10ms = 10 giây
#define ABS(x)      ((x) > 0 ? (x) : -(x))
#define RAD_TO_DEG  (180.0 / M_PI)
#define DEG_TO_RAD  (M_PI / 180.0)

// Cấu hình mặc định cho QMC5883LInfor
QMC5883LInfor QMC5883LDefaultInfor = 
{
    .i2c_handle = NULL,
    .heading    = 0.0f,
    .compass    = 0.0f,
    .mag_x      = 0.0f,
    .mag_y      = 0.0f,
    .mag_z      = 0.0f,
    .offset_x   = 0.0f,
    .offset_y   = 0.0f,
    .offset_z   = 0.0f,
    .scale_x    = 1.0f,
    .scale_y    = 1.0f,
    .scale_z    = 1.0f
};

// Cấu hình mặc định cho QMC5883L
QMC5883L_Config QMC5883LDefaultConfig = 
{
    // COnfig registers 1
    .mode           = QMC5883L_MODE_CONTINUOUS,
    .osr            = QMC5883L_OSR_512,
    .rng            = QMC5883L_RNG_8G,
    .odr            = QMC5883L_ODR_50HZ,
    // COnfig Set/Reset Period Register
    .gain           = QMC5883L_DEFAULT_RANGE,
    .sensitivity    = QMC5883L_DEFAULT_SENSITIVITY
};

//###############################################################################################################
bool QMC5883LInit(QMC5883LInfor *qmc, QMC5883L_Config* Config) 
{
    // Initialize pigpio
    if (QMC5883L_I2C_Init(qmc) == false) 
    {
        // fprintf(stderr, "QMC5883L SPI initialization failed\n");
        return false;
    }

    // Set default control register 
    uint8_t config_reg_1 = (uint8_t)(Config->osr | Config->rng | Config->odr | Config->mode); 

    // Write to control register QMC5883L_REG_SET_RESET_PERIOD (set register)
    if (QMC5883L_WriteRegister(qmc, QMC5883L_REG_SET_RESET_PERIOD, Config->gain) == false) 
    {
        // fprintf(stderr, "Failed to write to set register\n");
        return false;
    }

    // Write to control register QMC5883L_REG_CONFIG_1 (mode and data rate)
    if (QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_1, config_reg_1) == false) 
    {
        // fprintf(stderr, "Failed to write to control register\n");
        return false;
    }

    // Initialize calibration offsets
    qmc->offset_x = 0;
    qmc->offset_y = 0;

    return true;
}

//###############################################################################################################
static bool QMC5883LRead(QMC5883LInfor *qmc, QMC5883L_Config* Config) 
{
    uint8_t status;

    // Read status register (QMC5883L_REG_STATUS) to check data ready
    if (QMC5883L_ReadRegister(qmc, QMC5883L_REG_STATUS, &status, 1) == false) 
    {
        // fprintf(stderr, "Failed to read status register\n");
        return false;
    }

    // Kiểm tra bão hòa (bit 2), bit DOV bằng 1 nếu cường độ từ trường trên bất kỳ trục nào vượt quá phạm vi đo, dữ liệu lúc này không đáng tin cậy
    // if (status & 0x04) 
    // {
    //     printf("Cảm biến bão hòa\n");
    //     // Thực hiện soft reset bằng CONTROL_2 (0x0A)
    //     QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_2, 0x80);
    //     QMC5883l_DelayUs(10000);
    //     // Cấu hình lại CONTROL_1
    //     uint8_t config_reg_1 = (uint8_t)(Config->osr | Config->rng | Config->odr | Config->mode);
    //     QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_1, config_reg_1);
    //     QMC5883l_DelayUs(10000);

    //     // Đọc lại status để clear flag
    //     QMC5883L_ReadRegister(qmc, QMC5883L_REG_STATUS, &status, 1);
    //     if (status & 0x04) 
    //     {
    //         printf("Cảm biến vẫn bão hòa sau reset, bỏ qua vòng này\n");
    //         return false;
    //     }
    // }

    /*  Data ready */
    if (status & 0x01) 
    { 
        // Read 6 bytes of data (X, Y, Z) from register QMC5883L_REG_DATA_X_L
        if (QMC5883L_ReadRegister(qmc, QMC5883L_REG_DATA_X_L, (uint8_t *)qmc->rawData, 6) == false) 
        {
            // fprintf(stderr, "Failed to read data registers\n");
            return false;
        }

        /*  Nếu Config->sensitivity là số nguyên, thì phép chia này là integer division, kết quả sẽ bị làm tròn xuống.
            Khi đó, nếu rawData nằm trong khoảng nhỏ (ví dụ ±2000) và Config->sensitivity = 12000, thì (int16_t_value / 12000) = 0
            và toàn bộ biểu thức sau đó đều bằng 0.Vì vậy phải ép kiểu sang float để phép chia được thực hiện dưới dạng số thực.
        */
        // qmc->mag_x = ((int16_t)((rawData[1] << 8) | rawData[0]) / Config->sensitivity - qmc->offset_x) * qmc->scale_x;
        qmc->mag_x = (((float)((int16_t)((qmc->rawData[1] << 8) | qmc->rawData[0])) / Config->sensitivity) - qmc->offset_x) * qmc->scale_x;
        // qmc->mag_y = ((int16_t)((rawData[3] << 8) | rawData[2]) / Config->sensitivity - qmc->offset_y) * qmc->scale_y;
        qmc->mag_y = (((float)((int16_t)((qmc->rawData[3] << 8) | qmc->rawData[2])) / Config->sensitivity) - qmc->offset_y) * qmc->scale_y;
        // qmc->mag_z = ((int16_t)((rawData[5] << 8) | rawData[4]) / Config->sensitivity - qmc->offset_z) * qmc->scale_z;
        qmc->mag_z = (((float)((int16_t)((qmc->rawData[5] << 8) | qmc->rawData[4])) / Config->sensitivity) - qmc->offset_z) * qmc->scale_z;

        // Apply calibration offsets
        float x_calibrated = qmc->mag_x - qmc->offset_x;
        float y_calibrated = qmc->mag_y - qmc->offset_y;

        // Calculate compass angle (in degrees)
        qmc->compass = atan2f(y_calibrated, x_calibrated) * RAD_TO_DEG;

        // Adjust heading to 0-360 degrees
        if (qmc->compass >= 0) 
        {
            qmc->heading = qmc->compass;
        } 
        else 
        {
            qmc->heading = 360.0 + qmc->compass;
        }
        
        // Print raw values for debugging
        // printf("Raw X: %.2f, Y: %.2f, Z: %.2f\n", qmc->mag_x, qmc->mag_y, qmc->mag_z);

        return true;
    }

    return false;
}

//###############################################################################################################
float QMC5883LReadHeading(QMC5883LInfor *qmc, QMC5883L_Config* Config) 
{
    if (QMC5883LRead(qmc,Config) == true) 
    {
        return qmc->heading;
    }
    return 0.0f; // Return 0 on failure
}

//###############################################################################################################
bool QMC5883LStandby(QMC5883LInfor *qmc) 
{
    // Write 0x00 to control register QMC5883L_REG_CONFIG_1 (standby mode)
    if (QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_1, QMC5883L_MODE_STANDBY) == false) 
    {
        // fprintf(stderr, "Failed to set standby mode\n");
        return false;
    }
    return true;
}

//###############################################################################################################
bool QMC5883LReset(QMC5883LInfor *qmc) 
{
    // Write 0x80 to register QMC5883L_REG_CONFIG_2 (soft reset)
    if (QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_2, QMC5883L_DEFAULT_RESET_CONFIG_2) == false) 
    {
        // fprintf(stderr, "Failed to reset QMC5883L\n");
        return false;
    }
    return true;
}

//###############################################################################################################
void QMC5883LDenit(QMC5883LInfor *qmc) 
{
    QMC5883L_SPI_DeInit(qmc);
}

//###############################################################################################################
void QMC5883LCalibrate(QMC5883LInfor *hmc,QMC5883L_Config* Config) 
{
    float mag_x_min = 32767.0f, mag_x_max = -32768.0f;
    float mag_y_min = 32767.0f, mag_y_max = -32768.0f;
    float mag_z_min = 32767.0f, mag_z_max = -32768.0f;
    
    // printf("Xoay cảm biến trong 10 giây để hiệu chỉnh...\n");
    for (uint32_t i = 0; i < CALIBRATION_LOOPS; i++)
    {
        QMC5883LGetData(hmc,Config);
        mag_x_min = (hmc->mag_x < mag_x_min) ? hmc->mag_x : mag_x_min;
        mag_x_max = (hmc->mag_x > mag_x_max) ? hmc->mag_x : mag_x_max;
        mag_y_min = (hmc->mag_y < mag_y_min) ? hmc->mag_y : mag_y_min;
        mag_y_max = (hmc->mag_y > mag_y_max) ? hmc->mag_y : mag_y_max;
        mag_z_min = (hmc->mag_z < mag_z_min) ? hmc->mag_z : mag_z_min;
        mag_z_max = (hmc->mag_z > mag_z_max) ? hmc->mag_z : mag_z_max;
        QMC5883l_DelayUs(10000);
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

//###############################################################################################################
bool QMC5883LGetData(QMC5883LInfor *qmc, QMC5883L_Config* Config) 
{
    uint8_t status;

    // Kiểm tra trạng thái
    if (!QMC5883L_ReadRegister(qmc, QMC5883L_REG_STATUS, &status, 1)) 
    {
        printf("Status register read error\n");
        return false;
    }

    // Kiểm tra bão hòa (bit 2), bit DOV bằng 1 nếu cường độ từ trường trên bất kỳ trục nào vượt quá phạm vi đo, dữ liệu lúc này không đáng tin cậy
    // if (status & 0x04) 
    // {
    //     printf("Cảm biến bão hòa\n");
    //     // Thực hiện soft reset bằng CONTROL_2 (0x0A)
    //     QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_2, 0x80);
    //     QMC5883l_DelayUs(10000);
    //     // Cấu hình lại CONTROL_1
    //     uint8_t config_reg_1 = (uint8_t)(Config->osr | Config->rng | Config->odr | Config->mode);
    //     QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_1, config_reg_1);
    //     QMC5883l_DelayUs(10000);

    //     // Đọc lại status để clear flag
    //     QMC5883L_ReadRegister(qmc, QMC5883L_REG_STATUS, &status, 1);
    //     if (status & 0x04) 
    //     {
    //         printf("Cảm biến vẫn bão hòa sau reset, bỏ qua vòng này\n");
    //         return false;
    //     }
    // }

    // Kiểm tra dữ liệu sẵn sàng (bit 0)
    if (status & 0x01) 
    {
        uint8_t rawData[6];
        if (!QMC5883L_ReadRegister(qmc, QMC5883L_REG_DATA_X_L, rawData, 6)) 
        {
            printf("Error reading magnetic field data\n");
            return false;
        }
        // printf("Raw data: X=%02X%02X Y=%02X%02X Z=%02X%02X\n", 
        //        rawData[1], rawData[0], rawData[3], rawData[2], rawData[5], rawData[4]);

        /*  Nếu Config->sensitivity là số nguyên, thì phép chia này là integer division, kết quả sẽ bị làm tròn xuống.
            Khi đó, nếu rawData nằm trong khoảng nhỏ (ví dụ ±2000) và Config->sensitivity = 12000, thì (int16_t_value / 12000) = 0
            và toàn bộ biểu thức sau đó đều bằng 0.Vì vậy phải ép kiểu sang float để phép chia được thực hiện dưới dạng số thực.
        */
        // qmc->mag_x = ((int16_t)((rawData[1] << 8) | rawData[0]) / Config->sensitivity - qmc->offset_x) * qmc->scale_x;
        qmc->mag_x = (((float)((int16_t)((rawData[1] << 8) | rawData[0])) / Config->sensitivity) - qmc->offset_x) * qmc->scale_x;
        // qmc->mag_y = ((int16_t)((rawData[3] << 8) | rawData[2]) / Config->sensitivity - qmc->offset_y) * qmc->scale_y;
        qmc->mag_y = (((float)((int16_t)((rawData[3] << 8) | rawData[2])) / Config->sensitivity) - qmc->offset_y) * qmc->scale_y;
        // qmc->mag_z = ((int16_t)((rawData[5] << 8) | rawData[4]) / Config->sensitivity - qmc->offset_z) * qmc->scale_z;
        qmc->mag_z = (((float)((int16_t)((rawData[5] << 8) | rawData[4])) / Config->sensitivity) - qmc->offset_z) * qmc->scale_z;
        // printf("Corrected data: X=%.2f Y=%.2f Z=%.2f\n", qmc->mag_x, qmc->mag_y, qmc->mag_z);
        return true;
    }
    // printf("Dữ liệu chưa sẵn sàng\n");
    return false;
}
