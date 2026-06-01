/**
  ******************************************************************************
  * @file           : dht22_Wrapper.c
  * @brief          : DHT22 hardware wrapper implementation for STM32
  ******************************************************************************
  */

#include "dht22_Wrapper.h"

/* External timer handle (defined in main.c) */
extern TIM_HandleTypeDef htim6;

/**
  * @brief  Configure DHT22 pin as output
  * @retval None
  */
void DHT22_SetPinOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DHT22_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStruct);
}

/**
  * @brief  Configure DHT22 pin as input
  * @retval None
  */
void DHT22_SetPinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DHT22_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStruct);
}

/**
  * @brief  Write state to DHT22 pin
  * @param  state: 0 for LOW, 1 for HIGH
  * @retval None
  */
void DHT22_WritePin(uint8_t state)
{
    HAL_GPIO_WritePin(DHT22_PORT, DHT22_PIN, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
  * @brief  Read state from DHT22 pin
  * @retval Pin state (0 or 1)
  */
uint8_t DHT22_ReadPin(void)
{
    return HAL_GPIO_ReadPin(DHT22_PORT, DHT22_PIN);
}

/**
  * @brief  Microsecond delay using TIM6
  * @param  time: Delay time in microseconds
  * @retval None
  */
void DHT22_Delay_us(uint16_t time)
{
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    while ((__HAL_TIM_GET_COUNTER(&htim6)) < time);
}
