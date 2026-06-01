#include "calculate_Elapsed_Time.h"

#define CALCULATE_TIME_INPUT_SKIP(x)  (void)x

// Khởi tạo trạng thái thời gian
void ElapsedTime_Init(ElapsedTime* timer)
{
    CALCULATE_TIME_INPUT_SKIP(timer);
    return;
}

// Tính khoảng thời gian trôi qua theo đơn vị được chọn
double ElapsedTime_Calculate(ElapsedTime* timer, TimeUnit unit)
{
    CALCULATE_TIME_INPUT_SKIP(timer);
    CALCULATE_TIME_INPUT_SKIP(unit);
    return 0;
}

double ElapsedTime_Now(void)
{
    return 0;
}