#include "weact_stm32446.h"

static IWDG_HandleTypeDef hiwdg;

void BSP_IWDT_Init(void)
{
    hiwdg.Instance          = IWDG;
    hiwdg.Init.Prescaler    = BSP_IWDT_PRESCALER;
    hiwdg.Init.Reload       = BSP_IWDT_RELOAD;
    if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
    {
        BSP_Error_Handler();
    }
}

void BSP_IWDT_Feed(void)
{
    HAL_IWDG_Refresh(&hiwdg);
}