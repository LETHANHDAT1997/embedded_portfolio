/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file            : usb_host.c
  * @version         : v1.0_Cube
  * @brief           : This file implements the USB Host
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "usb_host.h"
#include "usbh_core.h"
#include "usbh_msc.h"

/**
 * @brief  This function is executed in case of error occurrence.
 * @param  None
 */
extern void BSP_Error_Handler(void);

/* USB Host core handle declaration */
USBH_HandleTypeDef hUsbHostFS;
ApplicationTypeDef Appli_state = APPLICATION_IDLE;

/*
 * User callback configuration
 */
__weak void USBH_USR_Config_CallBack(void)
{

}

/*
 * User callback disconnect
 */
__weak void USBH_USR_Disconnect_CallBack(void)
{

}

/*
 * User callback active class
 */
__weak void USBH_USR_Class_Active_CallBack(void)
{

}

/*
 * User callback connect
 */
__weak void USBH_USR_Connect_CallBack(void)
{

}

/*
 * User callback disconnect
 */
__weak void USBH_USR_IDLE_CallBack(void)
{

}

/*
 * user callback definition
 */
static void USBH_UserProcess  (USBH_HandleTypeDef *phost, uint8_t id)
{
    UNUSED(phost);
    switch(id)
    {
        case HOST_USER_SELECT_CONFIGURATION:
        Appli_state = APPLICATION_CONFIG;
        USBH_USR_Config_CallBack();
        break;

        case HOST_USER_DISCONNECTION:
        Appli_state = APPLICATION_DISCONNECT;
        USBH_USR_Disconnect_CallBack();
        break;

        case HOST_USER_CLASS_ACTIVE:
        Appli_state = APPLICATION_READY;
        USBH_USR_Class_Active_CallBack();
        break;

        case HOST_USER_CONNECTION:
        Appli_state = APPLICATION_START;
        USBH_USR_Connect_CallBack();
        break;

        default:
        Appli_state = APPLICATION_IDLE;
        USBH_USR_IDLE_CallBack();
        break;
    }
}

/**
  * Init USB host library, add supported class and start the library
  * @retval None
  */
bool BSP_USB_HOST_Init(void)
{

  /* Init host Library, add supported class and start the library. */
  if (USBH_Init(&hUsbHostFS, USBH_UserProcess, HOST_FS) != USBH_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  /* Add Supported Class */
  if (USBH_RegisterClass(&hUsbHostFS, USBH_MSC_CLASS) != USBH_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  /* Start Host Process */
  if (USBH_Start(&hUsbHostFS) != USBH_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  return true;

}

/*
 * Background task
 */
void BSP_USB_HOST_Process(void)
{
  /* USB Host Background task */
  USBH_Process(&hUsbHostFS);
}



