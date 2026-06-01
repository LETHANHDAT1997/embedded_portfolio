#ifndef ORIENTATION_SENSOR_H
#define ORIENTATION_SENSOR_H
#ifdef __cplusplus
 extern "C" {
#endif
#include "devices_support.h"
#include "libraries_support.h"
#include <stdbool.h>

typedef struct 
{
    Mpu6050Infor  mpu6050;
    QMC5883LInfor qmc5883l;
    Madgwick filter;
    float sample_rate;
    bool initialized;
} AHRS_System;

typedef struct 
{
    float roll;
    float pitch;
    float yaw;
    float roll_rate;
    float pitch_rate;
    float yaw_rate;
} AHRS_Orientation;

// Initialize the complete AHRS system
bool Orientation_AHRS_Init(AHRS_System *ahrs, float sample_rate);

// Update the AHRS with new sensor data
bool Orientation_AHRS_Update(AHRS_System *ahrs);

// Get current orientation
void Orientation_AHRS_GetOrientation(AHRS_System *ahrs, AHRS_Orientation *orientation);

// Calibrate magnetometer
bool Orientation_AHRS_CalibrateMagnetometer(AHRS_System *ahrs);

// Close and cleanup
void Orientation_AHRS_Close(AHRS_System *ahrs);

#ifdef __cplusplus
}
#endif
#endif /* ORIENTATION_SENSOR_H */


