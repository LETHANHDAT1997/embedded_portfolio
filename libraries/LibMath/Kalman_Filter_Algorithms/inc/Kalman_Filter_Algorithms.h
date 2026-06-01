#ifndef KALMAN_FILTER_ALGORITHMS_H
#define KALMAN_FILTER_ALGORITHMS_H

// Cấu trúc lưu trữ trạng thái của bộ lọc Kalman
typedef struct 
{
    float Q_angle;      // Nhiễu quá trình cho góc
    float Q_bias;       // Nhiễu quá trình cho bias
    float R_measure;    // Nhiễu đo lường
    float angle;        // Góc ước lượng
    float bias;         // Bias ước lượng
    float rate;         // Tốc độ góc sau khi trừ bias
    float P[2][2];      // Ma trận hiệp phương sai
} KalmanFilter;

/*  Hàm khởi tạo */
void Kalman_Init(KalmanFilter* kf, float Q_angle, float Q_bias, float R_measure) ;

/*  Hàm tính toán */
float Kalman_Get_Angle(KalmanFilter* kf, float newAngle, float newRate, float dt) ;


#endif // KALMAN_FILTER_ALGORIHMS_H