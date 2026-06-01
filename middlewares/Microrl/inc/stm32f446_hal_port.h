
#ifndef __STM32F446_HAL_PORT_H
#define __STM32F446_HAL_PORT_H
#include "microrl.h"
#include "platform_support.h"

#define MAX_FUNCTION_CALLBACK_SUPPORT   20
#define MAX_CMD_LENGTH_SUPPORT          15

/* Định nghĩa con trỏ hàm cho callback */
typedef void (*Microrl_Callback_t)(const char* const *nastringinfor, unsigned int  nuiCodeValue);

/* Cấu trúc sữ liệu callback */
typedef struct __stm32f446_hal_port_callback
{
    char maNameCMD[MAX_CMD_LENGTH_SUPPORT];
    Microrl_Callback_t mpFunction;
} stm32f446_hal_port_callback;

/* Khai báo các hàm porting */
int    print(microrl_t* mrl, const char* str);
char   get_char(void);
int    execute(microrl_t* mrl, int argc, const char* const *argv);
char** complete(microrl_t* mrl, int argc, const char* const *argv);
void   sigint(microrl_t* mrl);

int    print_impl_dma(microrl_t* mrl, const char *str);
void   stm32_port_microrl_dma_init(microrl_t *mrl);
void   stm32_port_microrl_set_callback(void);

/* Callback Function */
void Microrl_Set_CallBack(stm32f446_hal_port_callback nStructFunctionCallback);

#endif
