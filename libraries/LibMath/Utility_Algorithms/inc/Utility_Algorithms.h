#ifndef UTILITY_ALGORITHMS_H
#define UTILITY_ALGORITHMS_H

#include "math.h"
#include "define_macro_math.h"

// Hệ số lọc cho bộ lọc bù
#define ALPHA 0.98

// Macro chuyển đổi miền giá trị
#define MAP(x,in_min,in_max,out_min,out_max)  (float)( (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min )

float Complementary_Algorihms(float Alpha, float VariableTotal, float VariableGyro, float VariableAcc, float dt);

#endif // UTILITY_ALGORITHMS_H