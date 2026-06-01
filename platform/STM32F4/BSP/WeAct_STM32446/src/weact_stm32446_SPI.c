#include "weact_stm32446.h"

SPI_HandleTypeDef hspi1;

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
bool BSP_SPI1_Init(void)
{
  hspi1.Instance                = SPI1_INSTANCE;
  hspi1.Init.Mode               = SPI1_MODE;
  hspi1.Init.Direction          = SPI1_DIRECTION;
  hspi1.Init.DataSize           = SPI1_DATASIZE;
  hspi1.Init.CLKPolarity        = SPI1_CLKPOLARITY;
  hspi1.Init.CLKPhase           = SPI1_CLKPHASE;
  hspi1.Init.NSS                = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler  = SPI1_BAUDRATEPRESCALER;
  hspi1.Init.FirstBit           = SPI1_FIRSTBIT;
  hspi1.Init.TIMode             = SPI1_TIMODE;
  hspi1.Init.CRCCalculation     = SPI1_CRCCALCULATION;
  hspi1.Init.CRCPolynomial      = SPI1_CRCPOLYNOMIAL;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    // BSP_Error_Handler();
    return false;
  }

  return true;

}

/**
  * @brief SPI MSP Initialization
  * This function configures the hardware resources used in this example
  * @param hspi: SPI handle pointer
  * @retval None
  */
void HAL_SPI_MspInit(SPI_HandleTypeDef* hspi)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hspi->Instance==SPI1_INSTANCE)
  {
    /* Peripheral clock enable */
    __HAL_RCC_SPI1_CLK_ENABLE();

    SPI1_GPIO_CLK_ENABLE();
    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    GPIO_InitStruct.Pin = SPI1_PIN_SCK;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(SPI1_GPIO_PORT_SCK, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SPI1_PIN_MISO;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(SPI1_GPIO_PORT_MISO, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SPI1_PIN_MOSI;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(SPI1_GPIO_PORT_MOSI, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SPI1_PIN_SCK;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(SPI1_GPIO_PORT_SCK, &GPIO_InitStruct);

    /* SPI1 interrupt Init */
    HAL_NVIC_SetPriority(SPI1_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(SPI1_IRQn);
  }

}

/**
  * @brief SPI MSP De-Initialization
  * This function freeze the hardware resources used in this example
  * @param hspi: SPI handle pointer
  * @retval None
  */
void HAL_SPI_MspDeInit(SPI_HandleTypeDef* hspi)
{
  if(hspi->Instance==SPI1_INSTANCE)
  {
    /* Peripheral clock disable */
    __HAL_RCC_SPI1_CLK_DISABLE();

    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    HAL_GPIO_DeInit(SPI1_GPIO_PORT_SCK,  SPI1_PIN_SCK);
    HAL_GPIO_DeInit(SPI1_GPIO_PORT_MISO, SPI1_PIN_MISO);
    HAL_GPIO_DeInit(SPI1_GPIO_PORT_MOSI, SPI1_PIN_MOSI);

    /* SPI1 interrupt DeInit */
    HAL_NVIC_DisableIRQ(SPI1_IRQn);
  }

}