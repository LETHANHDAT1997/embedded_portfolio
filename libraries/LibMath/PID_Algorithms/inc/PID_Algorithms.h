#ifndef PID_ALGORITHMS_H
#define PID_ALGORITHMS_H    
#include <stdio.h>
#include <stdint.h>     
#include <stdbool.h>
#include "define_macro_math.h"

// ----- Cấu trúc đầu vào -----
typedef struct 
{
    float setpoint;     // Giá trị mong muốn (độ)
    float measurement;  // Giá trị đo được từ cảm biến (độ, từ roll/pitch/yaw)
    double dt;          // Khoảng thời gian giữa 2 lần cập nhật (giây)
} PID_Input;

// ----- Cấu trúc đầu ra -----
typedef struct 
{
    float output;       // Giá trị điều khiển đầu ra (đơn vị tương đối)
} PID_Output;

// ----- Cấu trúc PID chính -----
typedef struct 
{
    float Kp;           // Hệ số tỷ lệ (đơn vị tương đối / độ)
    float Ki;           // Hệ số tích phân (đơn vị tương đối / (độ * giây))
    float Kd;           // Hệ số vi phân (đơn vị tương đối * giây / độ)
    float output_limit; // Giới hạn đầu ra (đơn vị tương đối)
    float integral_limit;// Giới hạn tích phân (đơn vị tương đối)
    float error_threshold;// Ngưỡng sai số để reset tích phân (độ)
    float deadband_threshold ;// Ngưỡng deadband (độ)
    float I_part;       // Thành phần tích phân (đơn vị tương đối)
    float prev_measurement;// Giá trị đo trước đó (độ)
} PID_Controller;

// ----- Cấu trúc cho Auto-tuning -----
typedef struct 
{
    float relay_amplitude;// Biên độ tín hiệu relay (đơn vị tương đối)
    float hysteresis;   // Ngưỡng để giảm nhiễu (độ)
    float Kcr;          // Độ lợi tới hạn (vô đơn vị)
    float Tcr;          // Chu kỳ dao động tới hạn (giây)
    bool tuning_active; // Trạng thái Auto-tuning
    double last_time;   // Thời gian lần thay đổi trạng thái cuối (giây)
    float last_error;   // Sai số trước đó (độ)
    int crossing_count; // Đếm số lần cắt qua setpoint
    float sum_periods;  // Tổng chu kỳ dao động (giây)
    float max_output;   // Giá trị đầu ra tối đa trong dao động (đơn vị tương đối)
    float min_output;   // Giá trị đầu ra tối thiểu trong dao động (đơn vị tương đối)
} AutoTune;

void PID_Calculate(PID_Controller* pid, PID_Input in, PID_Output* out) ;
void AutoTune_PID(PID_Controller* pid, PID_Input* in, AutoTune* tune, double current_time) ;
#endif // PID_ALGORITHMS_H