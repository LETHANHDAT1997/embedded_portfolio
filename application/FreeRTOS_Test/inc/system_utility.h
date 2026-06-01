#ifndef __SYSTEM_UTILITY_H
#define __SYSTEM_UTILITY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define SYSTEM_MANAGER_QUEUE_SIZE   16

/* Enum state */
typedef enum 
{
    SYSTEM_QUEUE_VALUE_DEFAULT = 0,
    SYSTEM_QUEUE_VALUE_LED_ON,
    SYSTEM_QUEUE_VALUE_LED_OFF,
    SYSTEM_QUEUE_VALUE_SDCARD_INSERT,
    SYSTEM_QUEUE_VALUE_SDCARD_REMOVE,
    SYSTEM_QUEUE_VALUE_SDCARD_OPENDIR,
    SYSTEM_QUEUE_VALUE_SDCARD_MAKEDIR,
    SYSTEM_QUEUE_VALUE_SDCARD_REMOVEDIR,
    SYSTEM_QUEUE_VALUE_SDCARD_MAKEFILE,
    SYSTEM_QUEUE_VALUE_SDCARD_LISTDIRRESOURCES,
    SYSTEM_QUEUE_VALUE_SDCARD_DELETEFILE,
    SYSTEM_QUEUE_VALUE_DEVICE_I2C_SCAN,
    SYSTEM_QUEUE_VALUE_DEVICE_I2C_MPU6050_INIT,
    SYSTEM_QUEUE_VALUE_DEVICE_I2C_MPU6050_TEST,
    SYSTEM_QUEUE_VALUE_DEVICE_I2C_QMC5883L_INIT,
    SYSTEM_QUEUE_VALUE_DEVICE_I2C_QMC5883L_TEST,
    SYSTEM_QUEUE_ALGORITHM_MADGWICKAHRS,
    SYSTEM_QUEUE_RFID_CHECK_CARD,
    SYSTEM_QUEUE_LOOP_EXIT
} SystemQUEUEState_e;

typedef void (*CallBackFunction_t)(SystemQUEUEState_e event);

/* Enum state */
typedef enum 
{
    SYSTEM_DEVICE_SDCARD_SUCCESS_STATE = 0,
    SYSTEM_DEVICE_SDCARD_FAILED_STATE,
    SYSTEM_DEVICE_SDCARD_INSERT_STATE,
    SYSTEM_DEVICE_SDCARD_REMOVE_STATE,
    SYSTEM_DEVICE_SDCARD_TOTAL_STATES
} SystemSDCARDState_e;

/**
 * @brief System Manager Queue Init.
 */
void System_Utility_Queue_Init(void);

/**
 * @brief System Manager Queue Read.
 */
SystemQUEUEState_e System_Utility_Queue_Read(void);

/**
 *  @brief  Quét các thiết bị I2C
 */
void System_Utility_I2C_Scan_Test(void);

/**
 *  @brief  Init cho MPU6050
 */
bool System_Utility_I2C_MPU6050_Init(void);

/**
 *  @brief  Test cho mpu6050
 */
void System_Utility_I2C_MPU6050_Test(void);

/**
 *  @brief  Init cho QMC5883L
 */
bool System_Utility_I2C_QMC5883L_Init(void);

/**
 *  @brief  Test cho QMC5883L
 */
void System_Utility_I2C_QMC5883L_Test(void);

/**
 * @brief System Manager Queue Read.
 */
void System_Utility_Get_PathOpenDir(char* PathToOpenDir);

/**
 *  @brief  Kiểm tra giá trị exit loop
 */
bool System_Utility_IsExitLoop(void);

/**
 *  @brief  Set giá trị exit loop
 */
void System_Utility_SetValueExitLoop(bool setvalue);

/**
 *  @brief  Callback for System Manager
 */
void System_Utility_Callback(void);

/**
 * @brief System Manager SDCARD GetState.
 */
SystemSDCARDState_e System_Utility_SDCARD_GetState(void);

/**
 * @brief System Manager SDCARD SetState.
 */
void System_Utility_SDCARD_SetState(SystemSDCARDState_e state);

/**
 * @brief System Manager SDCARD Init.
 */
SystemSDCARDState_e System_Utility_SDCARD_Init(void);

/**
 * @brief  Set Callback for System Manager when using FreeRTOS
 */
bool System_Utility_Set_Callback_OS(void);

/**
 * @brief  Set Callback for System Manager from Application.
 */
void System_Utility_Set_CallBack_From_App(CallBackFunction_t nCallBackFunction);

#ifdef __cplusplus
}
#endif

#endif // __SYSTEM_UTILITY_H
