#ifndef MadgwickAHRS_h
#define MadgwickAHRS_h

#include <math.h>

/* Structure declaration */
typedef struct 
{
    float beta;              // algorithm gain
    float q0;
    float q1;
    float q2;
    float q3;                // quaternion of sensor frame relative to auxiliary frame
    float invSampleFreq;
    float roll;
    float pitch;
    float yaw;
    char anglesComputed;
} Madgwick;

/* Function declarations */

void  Madgwick_init(Madgwick *filter);
void  Madgwick_begin(Madgwick *filter, float sampleFrequency);
void  Madgwick_update(Madgwick *filter, float gx, float gy, float gz, float ax, float ay, float az, float mx, float my, float mz);
void  Madgwick_updateIMU(Madgwick *filter, float gx, float gy, float gz, float ax, float ay, float az);
float Madgwick_getRoll(Madgwick *filter);
float Madgwick_getPitch(Madgwick *filter);
float Madgwick_getYaw(Madgwick *filter);
float Madgwick_getRollRadians(Madgwick *filter);
float Madgwick_getPitchRadians(Madgwick *filter);
float Madgwick_getYawRadians(Madgwick *filter);

#endif