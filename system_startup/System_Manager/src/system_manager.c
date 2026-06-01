#include <string.h>
#include <stdio.h>
#include "stdint.h"
#include "system_manager.h"
#include "system_log.h"
#include "ring_buffer.h"

/**
 * @brief Initializes the system.
 * @param config Pointer to the system configuration structure.
 * @return SYSTEM_INIT_SUCCESS on success, SYSTEM_INIT_ERROR on failure.
 */
SystemInitState_e System_Manager_Init(void) 
{

    if( BSP_SystemClock_Config() == false ) 
    {
        BSP_Error_Handler();
    }

    if( BSP_GPIO_Init() == false ) 
    {
        BSP_Error_Handler();
    }

    if( BSP_USART1_Init() == false ) 
    {
        return SYSTEM_INIT_USART_ERROR;
    }
    else
    {
        if( System_Log_Init() != microrlOK )
        {
            LOG_ERROR("System Log Initialization Failed!");
            BSP_Delay(1000);
            return SYSTEM_INIT_LOG_ERROR;
        }
        else
        {
            LOG_INFOR("\r\nSystem Init!");
            BSP_Delay(50);
            LOG_INFOR("SystemClock Initialization Successful!");
            BSP_Delay(50);
            LOG_INFOR("GPIO Initialization Successful!");
        }

    }

    if( BSP_I2C1_Init() == false ) 
    {
        LOG_ERROR("I2C1 Initialization Failed!");
        BSP_Delay(1000);
        return SYSTEM_INIT_I2C_ERROR;
    }
    else
    {

    }

    if( BSP_SPI1_Init() == false )
    {
        LOG_ERROR("SPI1 Initialization Failed!");
        BSP_Delay(1000);
        return SYSTEM_INIT_SPI_ERROR;
    }
    else
    {
        BSP_Delay(50);
        LOG_INFOR("SPI1 Initialization Successful!");
    }

    if( BSP_USB_HOST_Init() == false ) 
    {
        LOG_ERROR("USB HOST Initialization Failed!");
        BSP_Delay(1000);
        return SYSTEM_INIT_USB_HOST_ERROR;
    }
    else
    {
        BSP_Delay(50);
        LOG_INFOR("USB HOST Initialization Successful!");
    }

    // if(BSP_TIM3_Init() == false)
    // {
    //     LOG_ERROR("TIM3 Initialization Failed!");
    //     BSP_Delay(1000);
    //     return SYSTEM_INIT_TIM3_ERROR;
    // }
    // else
    // {
    //     BSP_Delay(50);
    //     LOG_INFOR("TIM3 Initialization Successful!");
    // }

    if(BSP_TIM14_Init() == false)
    {
        LOG_ERROR("TIM14 Initialization Failed!");
        BSP_Delay(1000);
        return SYSTEM_INIT_TIM14_ERROR;
    }
    else
    {
        BSP_Delay(50);
        LOG_INFOR("TIM14 Initialization Successful!");
        /* Register TIM14 callback (safe because callback is static in this translation unit) */
        BSP_TIM14_SetCallback(BSP_IWDT_Feed);
    }

    BSP_IWDT_Init();
    LOG_INFOR("IWDG started");
    BSP_Delay(50);

    return SYSTEM_INIT_SUCCESS_STATE;
}

/**
 * @brief Deinitializes the system.
 * @return SYSTEM_INIT_SUCCESS on success, SYSTEM_INIT_ERROR on failure.
 */
void System_Manager_DeInit(void) 
{

}

