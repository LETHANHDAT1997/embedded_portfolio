#ifndef __SYSTEM_MANAGER_H
#define __SYSTEM_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "platform_support.h"

/* Macros */ 
#define SYSTEM_INIT_SUCCESS         0
#define SYSTEM_INIT_ERROR           1

/* Enum state */
typedef enum 
{
    SYSTEM_INIT_SUCCESS_STATE = 0,
    SYSTEM_INIT_CLOCK_ERROR,
    SYSTEM_INIT_GPIO_ERROR,
    SYSTEM_INIT_USART_ERROR,
    SYSTEM_INIT_LOG_ERROR,
    SYSTEM_INIT_I2C_ERROR,
    SYSTEM_INIT_I2C_DEVICE_ERROR,
    SYSTEM_INIT_SPI_ERROR,
    SYSTEM_INIT_SPI_DEVICE_ERROR,
    SYSTEM_INIT_SD_ERROR,
    SYSTEM_INIT_USB_HOST_ERROR,
    SYSTEM_INIT_TIM3_ERROR,
    SYSTEM_INIT_TIM14_ERROR,
    SYSTEM_INIT_INVALID_ERROR,
    SYSTEM_INIT_INVALID_TOTAL_STATES
} SystemInitState_e;

/**
 * @brief Initializes the system.
 * @return SYSTEM_INIT_SUCCESS on success, SYSTEM_INIT_ERROR on failure.
 */
SystemInitState_e System_Manager_Init(void);

/**
 * @brief Deinitializes the system.
 * @return None.
 */
void System_Manager_DeInit(void);

#ifdef __cplusplus
}
#endif

#endif // SYSTEM_INIT_H