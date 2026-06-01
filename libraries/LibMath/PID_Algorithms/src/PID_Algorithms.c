#include "PID_Algorithms.h"

// ----- Hàm tính PID với chống windup -----
void PID_Calculate(PID_Controller* pid, PID_Input in, PID_Output* out) 
{
    if (in.dt <= 0.0) in.dt = 0.001;

    float error = in.setpoint - in.measurement;
    // Kiểm tra ngưỡng sai số để reset tích phân
    if (ABS(error) > pid->error_threshold) 
    {
        pid->I_part = 0.0f;
    }

    // Kiểm tra ngưỡng deadband
    if (ABS(error) < pid->deadband_threshold) 
    {
        printf("Deadband threshold\n");
        return;
    }

    // Tính toán các thành phần PID
    float P_part = pid->Kp * error;
    float D_part = -pid->Kd * (in.measurement - pid->prev_measurement) / in.dt;
    float tentative_output = P_part + D_part;
    
    float total_output = tentative_output + pid->I_part;

    if (total_output > pid->output_limit) 
    {
        total_output = pid->output_limit;
        if (error > 0) 
        {
            pid->I_part -= (total_output - pid->output_limit);
        }
    } 
    else if (total_output < -pid->output_limit) 
    {
        total_output = -pid->output_limit;
        if (error < 0) 
        {
            pid->I_part -= (total_output + pid->output_limit);
        }
    } 
    else 
    {
        pid->I_part += pid->Ki * error * in.dt;
        if (pid->I_part > pid->integral_limit) pid->I_part = pid->integral_limit;
        else if (pid->I_part < -pid->integral_limit) pid->I_part = -pid->integral_limit;
    }

    out->output = total_output;
    pid->prev_measurement = in.measurement;
}

// ----- Hàm Auto-tuning sử dụng Relay Feedback -----
void AutoTune_PID(PID_Controller* pid, PID_Input* in, AutoTune* tune, double current_time)
{
    if (!tune->tuning_active) return;

    float error = in->setpoint - in->measurement;

    float relay_output;
    if (error > tune->hysteresis) 
    {
        relay_output = tune->relay_amplitude;
    } 
    else if (error < -tune->hysteresis) 
    {
        relay_output = -tune->relay_amplitude;
    } 
    else 
    {
        relay_output = 0.0f;
    }

    if (relay_output > tune->max_output) tune->max_output = relay_output;
    if (relay_output < tune->min_output) tune->min_output = relay_output;

    if ((tune->last_error > 0 && error <= 0) || (tune->last_error < 0 && error >= 0)) 
    {
        if (tune->last_time > 0) 
        {
            float period = (float)(current_time - tune->last_time);
            tune->sum_periods += period;
            tune->crossing_count++;
        }
        tune->last_time = current_time;
    }

    if (tune->crossing_count >= 6) 
    {
        tune->Tcr = tune->sum_periods / 3.0f;
        tune->Kcr = 4.0f * tune->relay_amplitude / (M_PI * (tune->max_output - tune->min_output));

        pid->Kp = 0.6f * tune->Kcr;
        pid->Ki = 2.0f * pid->Kp / tune->Tcr;
        pid->Kd = pid->Kp * tune->Tcr / 8.0f;

        tune->tuning_active = false;
        tune->crossing_count = 0;
        tune->sum_periods = 0.0f;
        tune->max_output = -tune->relay_amplitude;
        tune->min_output = tune->relay_amplitude;
    }

    in->measurement = relay_output;
    tune->last_error = error;
}
