#ifndef LIBRARIES_SUPPORT_H
#define LIBRARIES_SUPPORT_H

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_KALMAN_FILTER
    #include "Kalman_Filter_Algorithms.h"
#endif

#ifdef USE_MADGWICK_FILTER
    #include "MadgwickAHRS.h"
#endif

#ifdef USE_PID_CONTROLLER
    #include "PID_Algorithms.h"
#endif

#ifdef USE_MATH_ULTILITY
    #include "Utility_Algorithms.h"
#endif

#ifdef USE_RING_BUFFER
    #include "ring_buffer.h"
#endif

#ifdef USE_ELAPSED_TIME
    #include "calculate_Elapsed_Time.h"
#endif

#ifdef __cplusplus
}
#endif

#endif // LIBRARIES_SUPPORT_H