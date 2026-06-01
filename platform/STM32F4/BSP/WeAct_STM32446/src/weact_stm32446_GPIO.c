#include "weact_stm32446.h"

static GPIO_Callback_Struct_t g_gpio_callback[BSP_GPIO_MAX_INTERRUPT_NUMBER]={0};
/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
bool BSP_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  BUTTON_GPIO_CLK_ENABLE();
  SD_DETECT_GPIO_CLK_ENABLE();
  LED1_GPIO_CLK_ENABLE();

  /*Configure GPIO pin : PB2 */
  GPIO_InitStruct.Pin   = LED1_GPIO_PIN;
  GPIO_InitStruct.Mode  = LED1_GPIO_MODE;
  GPIO_InitStruct.Pull  = LED1_GPIO_PULL;
  HAL_GPIO_Init(LED1_GPIO_PORT, &GPIO_InitStruct);
  HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_GPIO_PIN, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA2 */
  GPIO_InitStruct.Pin   = SPI1_PIN_IRQ;
  GPIO_InitStruct.Mode  = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  HAL_GPIO_Init(SPI1_GPIO_PORT_IRQ, &GPIO_InitStruct);

  /*Configure GPIO pins : PA3 */
  GPIO_InitStruct.Pin   = SPI1_PIN_CE;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(SPI1_GPIO_PORT_CE, &GPIO_InitStruct);

  /*Configure GPIO pins : PA4 */
  GPIO_InitStruct.Pin   = SPI1_PIN_CS;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(SPI1_GPIO_PORT_CS, &GPIO_InitStruct);


#ifndef USE_BUTTON_DETECT_IT
  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin   = BUTTON_GPIO_PIN;
  GPIO_InitStruct.Mode  = BUTTON_GPIO_MODE;
  GPIO_InitStruct.Pull  = BUTTON_GPIO_PULL;
  GPIO_InitStruct.Speed = BUTTON_GPIO_SPEED;
  HAL_GPIO_Init(BUTTON_GPIO_PORT, &GPIO_InitStruct);
#else
  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin   = BUTTON_GPIO_PIN;
  GPIO_InitStruct.Mode  = BUTTON_GPIO_MODE;
  GPIO_InitStruct.Pull  = BUTTON_GPIO_PULL;
  GPIO_InitStruct.Speed = BUTTON_GPIO_SPEED;
  HAL_GPIO_Init(BUTTON_GPIO_PORT, &GPIO_InitStruct);
  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(BUTTON_EXTI_IRQn, 0x0F, 0);
  HAL_NVIC_EnableIRQ(BUTTON_EXTI_IRQn);
#endif

#ifndef USE_SD_DETECT_IT
  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin       = SD_DETECT_PIN;
  GPIO_InitStruct.Mode      = SD_DETECT_GPIO_MODE;
  GPIO_InitStruct.Pull      = SD_DETECT_GPIO_PULL;
  GPIO_InitStruct.Speed     = SD_DETECT_GPIO_SPEED;
  HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &GPIO_InitStruct);
#else
  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin   = SD_DETECT_PIN;
  GPIO_InitStruct.Pull  = SD_DETECT_GPIO_PULL;
  GPIO_InitStruct.Speed = SD_DETECT_GPIO_SPEED;
  GPIO_InitStruct.Mode  = SD_DETECT_GPIO_MODE;
  HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority((IRQn_Type)(SD_DETECT_EXTI_IRQn), 0x0F, 0x00);
  HAL_NVIC_EnableIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));
#endif

  return true;
}

/**
 * @brief Set GPIO callback function
 * @param callback Pointer to the callback function
 * @retval None
 */
void BSP_GPIO_SetCallback(GPIO_Callback_t callback, uint16_t GPIO_Pin)
{
  g_gpio_callback[GPIO_Pin].gpio_callback = callback;
  g_gpio_callback[GPIO_Pin].GPIO_Pin = GPIO_Pin;
}

/**
  * @brief  EXTI line detection callbacks.
  * @param  GPIO_Pin Specifies the pins connected EXTI line
  * @retval None
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  for(uint8_t i = 0; i < BSP_GPIO_MAX_INTERRUPT_NUMBER; i++)
  {
    if((GPIO_Pin == g_gpio_callback[i].GPIO_Pin) && (g_gpio_callback[i].gpio_callback != NULL))
    {
      g_gpio_callback[i].gpio_callback();
      break;
    }
  }
}
