#include "Utility_Algorithms.h"

/*
    Phương trình của bộ lọc bù như sau:
    θtotal =α⋅(θgyro + Δt⋅ω)+(1−α)⋅θacc
    Trong đó:
        θgyro   : là góc ước tính từ cảm biến con quay hồi chuyển.
        ω       : là vận tốc góc (gyroscope).
        𝜃acc    : là góc ước tính từ cảm biến gia tốc.
        𝛼       : là hệ số lọc.
 */
float Complementary_Algorihms(float Alpha, float VariableTotal, float VariableGyro, float VariableAcc, float dt)
{
    return (float)(Alpha * ( VariableTotal  + VariableGyro * dt) + (1 - Alpha) * VariableAcc);
}
