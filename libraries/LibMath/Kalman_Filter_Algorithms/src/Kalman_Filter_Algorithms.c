#include "Kalman_Filter_Algorithms.h"

// Khởi tạo bộ lọc Kalman
void Kalman_Init(KalmanFilter* kf, float Q_angle, float Q_bias, float R_measure) 
{
    kf->Q_angle = Q_angle;      // Gán nhiễu quá trình cho góc
    kf->Q_bias = Q_bias;        // Gán nhiễu quá trình cho bias
    kf->R_measure = R_measure;  // Gán nhiễu đo lường
    kf->angle = 0.0f;           // Đặt lại góc ban đầu
    kf->bias = 0.0f;            // Đặt lại bias ban đầu
    kf->rate = 0.0f;            // Đặt lại tốc độ ban đầu
    kf->P[0][0] = 0.0f;         // Khởi tạo ma trận hiệp phương sai
    kf->P[0][1] = 0.0f;
    kf->P[1][0] = 0.0f;
    kf->P[1][1] = 0.0f;
}

// Cập nhật bộ lọc Kalman với phép đo mới
float Kalman_Get_Angle(KalmanFilter* kf, float newAngle, float newRate, float dt) 
{
    // Bước 1: Dự đoán trạng thái
    kf->rate = newRate - kf->bias;          // Tính tốc độ góc đã hiệu chỉnh bias
    kf->angle += dt * kf->rate;             // Dự đoán góc mới

    // Bước 2: Cập nhật ma trận hiệp phương sai (Project error covariance ahead)
    kf->P[0][0] += dt * (dt * kf->P[1][1] - kf->P[0][1] - kf->P[1][0] + kf->Q_angle);
    kf->P[0][1] -= dt * kf->P[1][1];
    kf->P[1][0] -= dt * kf->P[1][1];
    kf->P[1][1] += kf->Q_bias * dt;

    // Bước 3: Tính toán gain Kalman
    float S = kf->P[0][0] + kf->R_measure;  // Tổng sai số ước lượng
    float K[2];                             // Gain Kalman (2x1 vector)
    K[0] = kf->P[0][0] / S;                 // Gain cho góc
    K[1] = kf->P[1][0] / S;                 // Gain cho bias

    // Bước 4: Cập nhật ước lượng với phép đo
    float y = newAngle - kf->angle;         // Sai số giữa phép đo và dự đoán
    kf->angle += K[0] * y;                  // Cập nhật góc
    kf->bias += K[1] * y;                   // Cập nhật bias

    // Bước 5: Cập nhật ma trận hiệp phương sai (Update error covariance)
    float P00_temp = kf->P[0][0];
    float P01_temp = kf->P[0][1];
    kf->P[0][0] -= K[0] * P00_temp;
    kf->P[0][1] -= K[0] * P01_temp;
    kf->P[1][0] -= K[1] * P00_temp;
    kf->P[1][1] -= K[1] * P01_temp;

    return kf->angle;                       // Trả về góc ước lượng
}
