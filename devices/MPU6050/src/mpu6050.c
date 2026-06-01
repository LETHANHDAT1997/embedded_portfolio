#include "mpu6050.h"
#include <unistd.h>
#include <math.h>

// Cấu hình mặc định cho MPU6050
Mpu6050Infor MPU6050DefaultInfor = 
{
    .i2c_handle     = NULL,  // Chưa mở kênh I2C
    .acc_x          = 0.0f,
    .acc_y          = 0.0f,
    .acc_z          = 0.0f,
    .temperature    = 0.0f,
    .gyro_x         = 0.0f,
    .gyro_y         = 0.0f,
    .gyro_z         = 0.0f
};

// Cấu hình mặc định cho MPU6050
MPU6050_Config MPU6050DefaultConfig = 
{
    .smprt_div      = MPU6050_DEFAULT_SMPRT_DIV,   
    .dlpf_cfg       = MPU6050_DEFAULT_DLPF_CFG,
    .gyro_fs        = MPU6050_DEFAULT_GYRO_FS,
    .gyro_sens      = MPU6050_DEFAULT_GYRO_SENS,
    .accel_fs       = MPU6050_DEFAULT_ACCEL_FS,
    .accel_sens     = MPU6050_DEFAULT_ACCEL_SENS,
    .clock_source   = MPU6050_DEFAULT_CLOCK
};

// Hàm khởi tạo MPU6050
bool MPU6050_Init(Mpu6050Infor *mpu6050, MPU6050_Config* config)
{
    uint8_t check;

    // Khởi tạo I2C
    if( MPU6050_I2C_Init(mpu6050) == false )
    {
        printf("Lỗi khởi tạo I2C cho MPU6050\n");
        return false;
    }
    else
    {
        // printf("Kênh I2C cho MPU6050 đã được mở thành công\n");
    }

    // Kiểm tra xem thiết bị có phải là MPU6050 không
    MPU6050_Readbyte(mpu6050, MPU6050_WHO_AM_I, &check);
    if ( (check<<1)  == MPU6050_ADDR)
    {
        // printf("Tìm thấy MPU6050\n");
    }
    else 
    {
        // printf("Thiết bị không phải là MPU6050 ->0x%02X\r\n",check);
        MPU6050_Close(mpu6050);
        return false;
    }

    // Kiểm tra cấu hình hợp lệ
    bool valid_dlpf     = config->dlpf_cfg <= MPU6050_DLPF_CFG_6 &&
                          config->dlpf_cfg >= MPU6050_DLPF_CFG_0;

    bool valid_smprt_div = config->smprt_div <= MPU6050_SMPRT_DIV_50HZ &&
                          config->smprt_div  >= MPU6050_SMPRT_DIV_8000HZ;

    bool valid_gyro_fs  = config->gyro_fs == MPU6050_GYRO_FS_250 ||
                          config->gyro_fs == MPU6050_GYRO_FS_500 ||
                          config->gyro_fs == MPU6050_GYRO_FS_1000 ||
                          config->gyro_fs == MPU6050_GYRO_FS_2000;

    bool valid_accel_fs = config->accel_fs == MPU6050_ACCEL_FS_2G ||
                          config->accel_fs == MPU6050_ACCEL_FS_4G ||
                          config->accel_fs == MPU6050_ACCEL_FS_8G ||
                          config->accel_fs == MPU6050_ACCEL_FS_16G;

    bool valid_clock    = config->clock_source <= MPU6050_CLOCK_EXTERNAL ||
                          config->clock_source == MPU6050_CLOCK_STOP;

    if (!valid_dlpf || !valid_smprt_div || !valid_gyro_fs || !valid_accel_fs || !valid_clock) 
    {
        // printf("Cấu hình MPU6050 không hợp lệ\n");
        MPU6050_Close(mpu6050);
        return false;
    }

#if defined(MPU6050_BYPASS_MPU6050)
    // Cấu hình bypass để kết nối với cảm biến từ kế
    if (!MPU6050_Writebyte(mpu6050, MPU6050_RA_INT_PIN_CFG, MPU6050_BYPASS_ENABLE)) 
    {
        // printf("Lỗi cấu hình bypass\n");
        MPU6050_Close(mpu6050);
        return false;
    }
    MPU6050_DelayUs(100000); // Đợi 100ms
#endif

    // Cấu hình MPU6050
    if (    !MPU6050_Writebyte(mpu6050, MPU6050_PWR_MGMT_1,      config->clock_source) ||
            !MPU6050_Writebyte(mpu6050, MPU6050_SMPRT_DIV,       config->smprt_div)    ||
            !MPU6050_Writebyte(mpu6050, MPU6050_CONFIG,          config->dlpf_cfg)     ||
            !MPU6050_Writebyte(mpu6050, MPU6050_GYRO_CONFIG,     config->gyro_fs)      ||
            !MPU6050_Writebyte(mpu6050, MPU6050_ACCEL_CONFIG,    config->accel_fs)
        ) 
    {
        // printf("Lỗi cấu hình MPU6050\n");
        MPU6050_Close(mpu6050);
        return false;
    }
    else
    {
        // printf("Cấu hình MPU6050 thành công\n");
        return true;
    }

}

// Lấy dữ liệu từ MPU6050
bool MPU6050_GetData(Mpu6050Infor* mpu6050, MPU6050_Config* config)
{
    uint8_t lnRecData[14];
    int16_t lAccelXRAW  = 0;
    int16_t lAccelYRAW  = 0;
    int16_t lAccelZRAW  = 0;
    int16_t lGyroXRAW   = 0;
    int16_t lGyroYRAW   = 0;
    int16_t lGyroZRAW   = 0;
    
    if( MPU6050_Readbytes(mpu6050, MPU6050_ACCEL_XOUT_H, 14, lnRecData) != false )
    {
        lAccelXRAW  = (lnRecData[0] << 8)   | lnRecData[1];  
        lAccelYRAW  = (lnRecData[2] << 8)   | lnRecData[3];  
        lAccelZRAW  = (lnRecData[4] << 8)   | lnRecData[5];  
        lGyroXRAW   = (lnRecData[8] << 8)   | lnRecData[9];  
        lGyroYRAW   = (lnRecData[10] << 8)  | lnRecData[11];  
        lGyroZRAW   = (lnRecData[12] << 8)  | lnRecData[13];  

        mpu6050->acc_x  = (float)lAccelXRAW / config->accel_sens;
        mpu6050->acc_y  = (float)lAccelYRAW / config->accel_sens;
        mpu6050->acc_z  = (float)lAccelZRAW / config->accel_sens;
        mpu6050->gyro_x = (float)lGyroXRAW  / config->gyro_sens;
        mpu6050->gyro_y = (float)lGyroYRAW  / config->gyro_sens;
        mpu6050->gyro_z = (float)lGyroZRAW  / config->gyro_sens;
        
        return true;
    }
    else
    {
        return false;
    }

}


