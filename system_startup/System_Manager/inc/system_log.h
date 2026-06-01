#ifndef __SYSTEM_LOG_H
#define __SYSTEM_LOG_H

#ifdef __cplusplus
extern "C" 
{
#endif /* __cplusplus */

#include <string.h>
#include <stdlib.h>
#include "stm32f446_hal_port.h"

/* ===== Mã màu ANSI chuẩn ===== */
#define COLOR_RESET        "\x1B[0m"

// --- Màu cơ bản (Normal) ---
#define COLOR_BLACK        "\x1B[30m"
#define COLOR_RED          "\x1B[31m"
#define COLOR_GREEN        "\x1B[32m"
#define COLOR_YELLOW       "\x1B[33m"
#define COLOR_BLUE         "\x1B[34m"
#define COLOR_MAGENTA      "\x1B[35m"
#define COLOR_CYAN         "\x1B[36m"
#define COLOR_WHITE        "\x1B[37m"

/* --- Màu sáng (Bright) --- */
#define COLOR_BRIGHT_BLACK   "\x1B[90m"  // Xám đậm
#define COLOR_BRIGHT_RED     "\x1B[91m"
#define COLOR_BRIGHT_GREEN   "\x1B[92m"
#define COLOR_BRIGHT_YELLOW  "\x1B[93m"
#define COLOR_BRIGHT_BLUE    "\x1B[94m"
#define COLOR_BRIGHT_MAGENTA "\x1B[95m"
#define COLOR_BRIGHT_CYAN    "\x1B[96m"
#define COLOR_BRIGHT_WHITE   "\x1B[97m"

/* --- Các macro sử dụng cho việc đặt log giao tiếp Serial (UART) --- */
#ifdef SERIAL_LOG
    void system_log_print(const char* prefix_color, const char* level, const char* file, int line, const char* func, const char* format, ...);
    void system_log_print_simple(const char* color, const char* format, ...);
    /* Mã màu cho việc hiển thị thông tin */
    #define LOG_RESET(msg, ...)     system_log_print(COLOR_RESET, "RESET", __FILE__, __LINE__, __func__, msg, ##__VA_ARGS__)
    
    #define LOG_INFOR(msg, ...)     system_log_print(COLOR_BRIGHT_GREEN, "INFOR", __FILE__, __LINE__, __func__, msg, ##__VA_ARGS__)
    
    #define LOG_WARNING(msg, ...)   system_log_print(COLOR_YELLOW, "WARNI", __FILE__, __LINE__, __func__, msg, ##__VA_ARGS__)
    
    #define LOG_ERROR(msg, ...)     system_log_print(COLOR_RED, "ERROR", __FILE__, __LINE__, __func__, msg, ##__VA_ARGS__)
    
    #define LOG_DEBUG(msg, ...)     system_log_print(COLOR_CYAN, "DEBUG", __FILE__, __LINE__, __func__, msg, ##__VA_ARGS__)

    /* Mã màu cho việc hiển thị phân loại dữ liệu ở cứng */
    #define LOG_DIR(msg, ...)       system_log_print_simple(COLOR_BRIGHT_BLUE, msg, ##__VA_ARGS__)
    
    #define LOG_FILE(msg, ...)      system_log_print_simple(COLOR_BRIGHT_MAGENTA, msg, ##__VA_ARGS__)
    
    #define LOG_FILEEX(msg, ...)    system_log_print_simple(COLOR_BRIGHT_MAGENTA, msg, ##__VA_ARGS__)

    /* Log dành riêng báo hiệu cho người xong đã xong một luồng xử lí nào đó bằng cách in ra một dòng mới */
    #define LOG_NEWLINE()           print_impl_dma(NULL, "\r\n");
#else
    #define LOG_RESET(msg, ...)
    #define LOG_INFOR(msg, ...)
    #define LOG_WARNING(msg, ...)
    #define LOG_ERROR(msg, ...)
    #define LOG_DEBUG(msg, ...)
    #define LOG_DIR(msg, ...)
    #define LOG_FILE(msg, ...)
    #define LOG_FILEEX(msg, ...)
    #define LOG_NEWLINE()
#endif /* SERIAL_LOG */

/* Con trỏ hàm của System Log phải tương ứng với Microrl */
typedef stm32f446_hal_port_callback System_Log_CallBack;

/* Kahi báo hàm */
microrlr_t System_Log_Init(void);
microrlr_t System_Log_Polling(void);
microrlr_t System_Log_Set_Prompt(const char* nPromptString);
bool System_Log_Set_CallBack(System_Log_CallBack nStructFunctionCallback);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __SYSTEM_LOG_H */
