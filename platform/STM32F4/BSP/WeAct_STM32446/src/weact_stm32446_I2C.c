#include "weact_stm32446.h"

I2C_HandleTypeDef hi2c1;

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
bool BSP_I2C1_Init(void)
{
  hi2c1.Instance              = I2C1_INSTANCE;
  hi2c1.Init.ClockSpeed       = I2C1_CLOCK_SPEED;
  hi2c1.Init.DutyCycle        = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1      = 0;
  hi2c1.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2      = 0;
  hi2c1.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }
  
  return true;

}

/**
  * @brief I2C MSP Initialization
  * This function configures the hardware resources used in this example
  * @param hi2c: I2C handle pointer
  * @retval None
  */
void HAL_I2C_MspInit(I2C_HandleTypeDef* hi2c)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hi2c->Instance==I2C1)
  {
    I2C1_GPIO_CLK_ENABLE();

    /** I2C1 GPIO Configuration
        PB6     ------> I2C1_SCL
        PB7     ------> I2C1_SDA
    */
    GPIO_InitStruct.Pin       = I2C1_PIN_SCL;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(I2C1_GPIO_PORT_SCL, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = I2C1_PIN_SDA;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(I2C1_GPIO_PORT_SDA, &GPIO_InitStruct);

    /* Peripheral clock enable */
    __HAL_RCC_I2C1_CLK_ENABLE();

    /* I2C1 interrupt Init */
    HAL_NVIC_SetPriority(I2C1_EV_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(I2C1_EV_IRQn);
    HAL_NVIC_SetPriority(I2C1_ER_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(I2C1_ER_IRQn);
  }

}

/**
  * @brief I2C MSP De-Initialization
  * This function freeze the hardware resources used in this example
  * @param hi2c: I2C handle pointer
  * @retval None
  */
void HAL_I2C_MspDeInit(I2C_HandleTypeDef* hi2c)
{
  if(hi2c->Instance==I2C1)
  {
    /* Peripheral clock disable */
    __HAL_RCC_I2C1_CLK_DISABLE();

    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    HAL_GPIO_DeInit(I2C1_GPIO_PORT_SCL, I2C1_PIN_SCL);

    HAL_GPIO_DeInit(I2C1_GPIO_PORT_SDA, I2C1_PIN_SDA);

    /* I2C1 interrupt DeInit */
    HAL_NVIC_DisableIRQ(I2C1_EV_IRQn);
    HAL_NVIC_DisableIRQ(I2C1_ER_IRQn);
  }

}

/**
  * @brief  Check if I2C device is ready
  * @param  addr: I2C device address
  * @retval true if device is ready, else false
  */
bool BSP_I2C_Check_Device_ID(uint8_t addr)
{
  uint8_t devAddr       = addr << 1;

  // Kiểm tra thiết bị có tồn tại
  if (HAL_I2C_IsDeviceReady(&hi2c1, devAddr, 2, 10) == HAL_OK)
  {
      // printf("\r\n[+] Found device at 0x%02X\r\n", addr);
      // lFoundDevices = addr;
      return true;
  }
  return false;

}