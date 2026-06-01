#include "Orientation_Sensor.h"
#include "system_log.h"
#include <stdio.h>
#include <unistd.h>

bool Orientation_AHRS_Init(AHRS_System *ahrs, float sample_rate) 
{
    ahrs->initialized = false;
    ahrs->sample_rate = sample_rate;

    // Initialize MPU6050
    if (!MPU6050_Init(&ahrs->mpu6050, &MPU6050DefaultConfig)) 
    {
        LOG_ERROR("MPU6050 initialization failed\n");
        MPU6050_Close(&ahrs->mpu6050);
        return false;
    }
    BSP_Delay(100);

    // Initialize QMC5883L
    if (!QMC5883LInit(&ahrs->qmc5883l, &QMC5883LDefaultConfig)) 
    {
        LOG_ERROR("QMC5883L initialization failed\n");
        QMC5883LDenit(&ahrs->qmc5883l);
        return false;
    }
    BSP_Delay(100);

    // Initialize Madgwick filter
    Madgwick_init(&ahrs->filter);
    Madgwick_begin(&ahrs->filter, sample_rate);
    ahrs->filter.beta = 0.1f;
    
    ahrs->initialized = true;
    return true;
}

bool Orientation_AHRS_Update(AHRS_System *ahrs) 
{
    if (!ahrs->initialized) 
    {
        LOG_ERROR("AHRS system not initialized\n");
        return false;
    }
    
    // Read sensor data
    if (!MPU6050_GetData(&ahrs->mpu6050, &MPU6050DefaultConfig)) 
    {
        LOG_ERROR("Failed to get MPU6050 data\n");
        return false;
    }
    
    if (!QMC5883LGetData(&ahrs->qmc5883l, &QMC5883LDefaultConfig)) 
    {
        LOG_ERROR("Failed to get QMC5883L data\n");
        return false;
    }
    
    // Update filter with 9-axis data
    Madgwick_update (   &ahrs->filter,
                        ahrs->mpu6050.gyro_x, 
                        ahrs->mpu6050.gyro_y, 
                        ahrs->mpu6050.gyro_z,
                        ahrs->mpu6050.acc_x, 
                        ahrs->mpu6050.acc_y, 
                        ahrs->mpu6050.acc_z,
                        ahrs->qmc5883l.mag_x, 
                        ahrs->qmc5883l.mag_y, 
                        ahrs->qmc5883l.mag_z
                    );
    
    return true;
}

void Orientation_AHRS_GetOrientation(AHRS_System *ahrs, AHRS_Orientation *orientation) 
{
    // Get Euler angles
    orientation->roll   = Madgwick_getRoll(&ahrs->filter);
    orientation->pitch  = Madgwick_getPitch(&ahrs->filter);
    orientation->yaw    = Madgwick_getYaw(&ahrs->filter);
    
    // Get angular rates (from gyroscope)
    orientation->roll_rate  = ahrs->mpu6050.gyro_x;
    orientation->pitch_rate = ahrs->mpu6050.gyro_y;
    orientation->yaw_rate   = ahrs->mpu6050.gyro_z;
}

bool Orientation_AHRS_CalibrateMagnetometer(AHRS_System *ahrs) 
{
    if (!ahrs->initialized) 
    {
        return false;
    }
    
    LOG_INFOR("Starting magnetometer calibration...\n");
    LOG_INFOR("Rotate sensor in all directions for 10 seconds\n");
    
    QMC5883LCalibrate(&ahrs->qmc5883l, &QMC5883LDefaultConfig);
    
    LOG_INFOR("Calibration complete!\n");
    LOG_INFOR("Offsets: X=%.2f, Y=%.2f, Z=%.2f\n",
           ahrs->qmc5883l.offset_x,
           ahrs->qmc5883l.offset_y,
           ahrs->qmc5883l.offset_z);
    
    return true;
}

void Orientation_AHRS_Close(AHRS_System *ahrs) 
{
    if (ahrs->initialized) 
    {
        MPU6050_Close(&ahrs->mpu6050);
        QMC5883LDenit(&ahrs->qmc5883l);
        ahrs->initialized = false;
    }
}
