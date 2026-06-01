#include "weact_stm32446.h"

/* TIM Handle */
DMA_HandleTypeDef hdma_tim3_ch4_up;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim14;
volatile TIM14_Callback_t g_TIM14_Callback = NULL;

/* DMA transfer complete callback:
   Called after last DMA transfer (at start of last period).
   Enable TIM update IT to catch the overflow after last period and stop.
*/
void HAL_DMA_TxCpltCallback(DMA_HandleTypeDef *hdma)
{
    if (hdma == TIM3_HANDLE.hdma[TIM_DMA_ID_UPDATE])
    {
      // Do nothing
    }
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIME14_NAME_INSTANCE)
    {
      if (g_TIM14_Callback != NULL)
      {
          g_TIM14_Callback();
      }
    }
    else if (htim->Instance == TIM3_INSTANCE)
    {
      // Do nothing
    }
#ifdef USE_FREERTOS
    else if (htim->Instance == TIME13_NAME_INSTANCE)
    {
      HAL_IncTick();
    }
#endif
}

/**
  * @brief TIM_PWM MSP Post Initialization
  * @param htim: TIM handle pointer
  * @retval None
  */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef* htim)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(htim->Instance==TIM3_INSTANCE)
  {
    TIM3_RCC_CLK_ENABLE();

    /**TIM3 GPIO Configuration
    PA6     ------> TIM3_CH1
    PB0     ------> TIM3_CH3
    PB1     ------> TIM3_CH4
    PC7     ------> TIM3_CH2
    */
    GPIO_InitStruct.Pin       = TIM3_CH1_PIN;
    GPIO_InitStruct.Mode      = TIM3_CH1_MODE;
    GPIO_InitStruct.Pull      = TIM3_CH1_FULL;
    GPIO_InitStruct.Speed     = TIM3_CH1_SPEED;
    GPIO_InitStruct.Alternate = TIM3_CH1_ALTERNATE;
    HAL_GPIO_Init(TIM3_CH1_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = TIM3_CH2_PIN;
    GPIO_InitStruct.Mode      = TIM3_CH2_MODE;
    GPIO_InitStruct.Pull      = TIM3_CH2_FULL;
    GPIO_InitStruct.Speed     = TIM3_CH2_SPEED;
    GPIO_InitStruct.Alternate = TIM3_CH2_ALTERNATE;
    HAL_GPIO_Init(TIM3_CH2_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = TIM3_CH3_PIN;
    GPIO_InitStruct.Mode      = TIM3_CH3_MODE;
    GPIO_InitStruct.Pull      = TIM3_CH3_FULL;
    GPIO_InitStruct.Speed     = TIM3_CH3_SPEED;
    GPIO_InitStruct.Alternate = TIM3_CH3_ALTERNATE;
    HAL_GPIO_Init(TIM3_CH3_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = TIM3_CH4_PIN;
    GPIO_InitStruct.Mode      = TIM3_CH4_MODE;
    GPIO_InitStruct.Pull      = TIM3_CH4_FULL;
    GPIO_InitStruct.Speed     = TIM3_CH4_SPEED;
    GPIO_InitStruct.Alternate = TIM3_CH4_ALTERNATE;
    HAL_GPIO_Init(TIM3_CH4_PORT, &GPIO_InitStruct);

  }

}

/**
  * @brief TIM3 Initialization Function
  * @param true if success, false otherwise
  * @ 
  */
bool BSP_TIM3_Init(void)
{

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  TIM3_HANDLE.Instance                = TIM3_INSTANCE;
  TIM3_HANDLE.Init.Prescaler          = TIM3_PRESCALER - 1;
  TIM3_HANDLE.Init.CounterMode        = TIM3_COUNTERMODE;
  TIM3_HANDLE.Init.Period             = TIM3_PERIOD - 1;
  TIM3_HANDLE.Init.ClockDivision      = TIM3_CLOCKDIVISION;
  TIM3_HANDLE.Init.AutoReloadPreload  = TIM3_AUTORELOADPRELOAD;
  if (HAL_TIM_Base_Init(&TIM3_HANDLE) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  sClockSourceConfig.ClockSource = TIM3_CLOCKSOURCE;
  if (HAL_TIM_ConfigClockSource(&TIM3_HANDLE, &sClockSourceConfig) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }
  if (HAL_TIM_PWM_Init(&TIM3_HANDLE) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  sMasterConfig.MasterOutputTrigger = TIM3_MASTEROUTPUTTRIGGER;
  sMasterConfig.MasterSlaveMode     = TIM3_MASTERSLAVEMODE;
  if (HAL_TIMEx_MasterConfigSynchronization(&TIM3_HANDLE, &sMasterConfig) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  sConfigOC.OCMode      = TIM3_OCMODE;
  sConfigOC.Pulse       = TIM3_PULSE;
  sConfigOC.OCPolarity  = TIM3_OCPOLARITY;
  sConfigOC.OCFastMode  = TIM3_OCFASTMODE;
  if (HAL_TIM_PWM_ConfigChannel(&TIM3_HANDLE, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }
  if (HAL_TIM_PWM_ConfigChannel(&TIM3_HANDLE, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }
  if (HAL_TIM_PWM_ConfigChannel(&TIM3_HANDLE, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }
  if (HAL_TIM_PWM_ConfigChannel(&TIM3_HANDLE, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  HAL_TIM_MspPostInit(&TIM3_HANDLE);
  return true;
}

/**
  * @brief TIM14 Initialization Function
  * @param None
  * @retval true if success, false otherwise
  */
bool BSP_TIM14_Init(void)
{
  htim14.Instance               = TIME14_NAME_INSTANCE;
  htim14.Init.Prescaler         = TIME14_PRESCALER;
  htim14.Init.CounterMode       = TIM_COUNTERMODE_UP;
  htim14.Init.Period            = TIME14_PERIOD;
  htim14.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
  htim14.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim14) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  if (HAL_TIM_Base_Start_IT(&htim14) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  return true;
}

/**
 * @brief  Set TIM14 periodic callback
 * @param  ntim14cb  Function to call from TIM14 callback context (void(void))
 */
void BSP_TIM14_SetCallback(TIM14_Callback_t ntim14cb)
{
    g_TIM14_Callback = ntim14cb;
}

/**
  * @brief TIM_Base MSP Initialization
  * @param htim_base: TIM_Base handle pointer
  * @retval None
  */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* htim_base)
{
  if(htim_base->Instance==TIME14_NAME_INSTANCE)
  {
    /* Peripheral clock enable */
    __HAL_RCC_TIM14_CLK_ENABLE();

    /* TIM14 interrupt Init */
    HAL_NVIC_SetPriority(TIME14_IRQ, PRIORITY_TIM14_IRQ, 0);
    HAL_NVIC_EnableIRQ(TIME14_IRQ);
  }
  else if(htim_base->Instance==TIM3_INSTANCE)
  {
    __HAL_RCC_TIM3_CLK_ENABLE();

    TIM3_DMA_HANDLE.Instance                 = TIM3_DMA_INSTANCE;
    TIM3_DMA_HANDLE.Init.Channel             = TIM3_DMA_CHANNEL;
    TIM3_DMA_HANDLE.Init.Direction           = TIM3_DMA_DIRECTION;
    TIM3_DMA_HANDLE.Init.PeriphInc           = TIM3_DMA_PERIPHINC;
    TIM3_DMA_HANDLE.Init.MemInc              = TIM3_DMA_MEMINC;
    TIM3_DMA_HANDLE.Init.PeriphDataAlignment = TIM3_DMA_PERIPHDATAALIGNMENT;
    TIM3_DMA_HANDLE.Init.MemDataAlignment    = TIM3_DMA_MEMDATAALIGNMENT;
    TIM3_DMA_HANDLE.Init.Mode                = TIM3_DMA_MODE;
    TIM3_DMA_HANDLE.Init.Priority            = TIM3_DMA_PRIORITY;
    TIM3_DMA_HANDLE.Init.FIFOMode            = TIM3_DMA_FIFOMODE;
    if (HAL_DMA_Init(&TIM3_DMA_HANDLE) != HAL_OK)
    {
      // BSP_Error_Handler();
    }

    // __HAL_LINKDMA(htim_base,hdma[TIM_DMA_ID_CC4],TIM3_DMA_HANDLE);
    __HAL_LINKDMA(htim_base,hdma[TIM_DMA_ID_UPDATE],TIM3_DMA_HANDLE);

    // Register DMA callbacks after init
    if (HAL_DMA_RegisterCallback(&TIM3_DMA_HANDLE, HAL_DMA_XFER_CPLT_CB_ID, HAL_DMA_TxCpltCallback) != HAL_OK)
    {
        // BSP_Error_Handler();
    }

    HAL_NVIC_SetPriority(TIM3_IRQn, PRIORITY_TIM3_IRQ, 0);
    HAL_NVIC_EnableIRQ(TIM3_IRQn);
  }
}

/**
  * @brief TIM_Base MSP De-Initialization
  * This function freeze the hardware resources used in this example
  * @param htim_base: TIM_Base handle pointer
  * @retval None
  */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef* htim_base)
{
  if(htim_base->Instance==TIME14_NAME_INSTANCE)
  {
    /* Peripheral clock disable */
    __HAL_RCC_TIM14_CLK_DISABLE();

    /* TIM14 interrupt DeInit */
    HAL_NVIC_DisableIRQ(TIME14_IRQ);
  }
  else if(htim_base->Instance==TIM3_INSTANCE)
  {
    /* Peripheral clock disable */
    __HAL_RCC_TIM3_CLK_DISABLE();
    /* TIM3 DMA DeInit */
    // HAL_DMA_DeInit(htim_base->hdma[TIM_DMA_ID_CC4]);
    HAL_DMA_DeInit(htim_base->hdma[TIM_DMA_ID_UPDATE]);
    /* TIM3 interrupt DeInit */
    HAL_NVIC_DisableIRQ(TIM3_IRQn);
  }
}

