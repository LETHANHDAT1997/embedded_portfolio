#ifndef CALCULATE_ELAPSED_TIME_H
#define CALCULATE_ELAPSED_TIME_H

#include <time.h>

// Đơn vị thời gian
typedef enum _time_unit
{
    TIME_SECONDS,      // Giây
    TIME_MILLISECONDS, // Mili giây
    TIME_MICROSECONDS, // Micro giây
    TIME_NANOSECONDS   // Nano giây
} TimeUnit;

// Cấu trúc lưu trữ trạng thái thời gian
typedef struct _elapsed_time
{
    struct timespec last_time; // Thời điểm lần gọi trước
} ElapsedTime;

// Khởi tạo trạng thái thời gian
void ElapsedTime_Init(ElapsedTime* timer);

// Tính khoảng thời gian trôi qua theo đơn vị được chọn
double ElapsedTime_Calculate(ElapsedTime* timer, TimeUnit unit);
// Lấy thời gian hiện tại
double ElapsedTime_Now(void);

#endif // CALCULATE_ELAPSED_TIME_H