#include "weact_stm32446.h"

SD_HandleTypeDef  uSdHandle;
DMA_HandleTypeDef hdma_sdio_rx;
DMA_HandleTypeDef hdma_sdio_tx;

/**
  * @brief  Initializes the SD card device.
  * @retval SD status
  */
uint8_t BSP_SD_Init(void)
{ 
  uint8_t sd_state = MSD_OK;
  
  /* uSD device interface configuration */
  uSdHandle.Instance                 = SDIO;
  uSdHandle.Init.ClockEdge           = SDIO_CLOCK_EDGE_RISING;
  uSdHandle.Init.ClockBypass         = SDIO_CLOCK_BYPASS_DISABLE;
  uSdHandle.Init.ClockPowerSave      = SDIO_CLOCK_POWER_SAVE_DISABLE;
  uSdHandle.Init.BusWide             = SDIO_BUS_WIDE_1B;                  // Phải cấu hình 1B trước
  uSdHandle.Init.HardwareFlowControl = SDIO_HARDWARE_FLOW_CONTROL_ENABLE;
  uSdHandle.Init.ClockDiv            = SDIO_TRANSFER_CLK_DIV;

  /* Denit trước khi Init */
  BSP_SD_DeInit();

  /* HAL SD initialization */
  if(HAL_SD_Init(&uSdHandle) != HAL_OK)
  {
    sd_state = MSD_ERROR;
  }
  
  /* Configure SD Bus width */
  if(sd_state == MSD_OK)
  {
    /* Enable wide operation */
    if(HAL_SD_ConfigWideBusOperation(&uSdHandle, SD_BUSWIDE) != HAL_OK)
    {
      sd_state = MSD_ERROR;
    }
    else
    {
      sd_state = MSD_OK;
    }
  }
  
  return  sd_state;
}

/**
  * @brief  DeInitializes the SD card device.
  * @retval SD status
  */
uint8_t BSP_SD_DeInit(void)
{ 
  uint8_t sd_state = MSD_OK;

  uSdHandle.Instance = SDIO;
  
  if(HAL_SD_DeInit(&uSdHandle) != HAL_OK)
  {
    sd_state = MSD_ERROR;
  }

  __HAL_RCC_SDMMC1_FORCE_RESET();
  HAL_Delay(10);
  __HAL_RCC_SDMMC1_RELEASE_RESET();
  HAL_Delay(10);

  return  sd_state;
}

/**
  * @brief  Initializes the SD Detect pin MSP.
  * @param  hsd: SD handle
  * @param  Params : pointer on additional configuration parameters, can be NULL.
  * @retval None
  */
/**
    void BSP_SD_Detect_MspInit(void)
    {
        GPIO_InitTypeDef  gpio_init_structure;

        SD_DETECT_GPIO_CLK_ENABLE();

        gpio_init_structure.Pin       = SD_DETECT_PIN;
        gpio_init_structure.Mode      = GPIO_MODE_INPUT;
        gpio_init_structure.Pull      = GPIO_PULLUP;
        gpio_init_structure.Speed     = GPIO_SPEED_HIGH;
        HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &gpio_init_structure);
    }
*/

/**
  * @brief  Configures Interrupt mode for SD detection pin.
  * @retval Returns MSD_OK
  */

/**
    uint8_t BSP_SD_ITConfig(void)
    {  
        GPIO_InitTypeDef gpio_init_structure;

        gpio_init_structure.Pin = SD_DETECT_PIN;
        gpio_init_structure.Pull = GPIO_PULLUP;
        gpio_init_structure.Speed = GPIO_SPEED_FAST;
        gpio_init_structure.Mode = GPIO_MODE_IT_RISING_FALLING;
        HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &gpio_init_structure);

        HAL_NVIC_SetPriority((IRQn_Type)(SD_DETECT_EXTI_IRQn), 0x0F, 0x00);
        HAL_NVIC_EnableIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));

        return MSD_OK;
    }
 */

/**
  * @brief  Reads block(s) from a specified address in an SD card, in polling mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  ReadAddr: Address from where data is to be read
  * @param  NumOfBlocks: Number of SD blocks to read
  * @param  Timeout: Timeout for read operation
  * @retval SD status
  */
uint8_t BSP_SD_ReadBlocks(uint32_t *pData, uint32_t ReadAddr, uint32_t NumOfBlocks, uint32_t Timeout)
{
  if(HAL_SD_ReadBlocks(&uSdHandle, (uint8_t *)pData, ReadAddr, NumOfBlocks, Timeout) != HAL_OK)
  {
    return MSD_ERROR;
  }
  else
  {
    return MSD_OK;
  }
}

/**
  * @brief  Writes block(s) to a specified address in an SD card, in polling mode. 
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  WriteAddr: Address from where data is to be written
  * @param  NumOfBlocks: Number of SD blocks to write
  * @param  Timeout: Timeout for write operation
  * @retval SD status
  */
uint8_t BSP_SD_WriteBlocks(uint32_t *pData, uint32_t WriteAddr, uint32_t NumOfBlocks, uint32_t Timeout)
{
  if(HAL_SD_WriteBlocks(&uSdHandle, (uint8_t *)pData, WriteAddr, NumOfBlocks, Timeout) != HAL_OK)
  {
    return MSD_ERROR;
  }
  else
  {
    return MSD_OK;
  }
}

/**
  * @brief  Reads block(s) from a specified address in an SD card, in DMA mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  ReadAddr: Address from where data is to be read
  * @param  NumOfBlocks: Number of SD blocks to read 
  * @retval SD status
  */
uint8_t BSP_SD_ReadBlocks_DMA(uint32_t *pData, uint32_t ReadAddr, uint32_t NumOfBlocks)
{  
  /* Read block(s) in DMA transfer mode */
  if(HAL_SD_ReadBlocks_DMA(&uSdHandle, (uint8_t *)pData, ReadAddr, NumOfBlocks) != HAL_OK)
  {
    return MSD_ERROR;
  }
  else
  {
    return MSD_OK;
  }
}

/**
  * @brief  Writes block(s) to a specified address in an SD card, in DMA mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  WriteAddr: Address from where data is to be written
  * @param  NumOfBlocks: Number of SD blocks to write 
  * @retval SD status
  */
uint8_t BSP_SD_WriteBlocks_DMA(uint32_t *pData, uint32_t WriteAddr, uint32_t NumOfBlocks)
{ 
  /* Write block(s) in DMA transfer mode */
  if(HAL_SD_WriteBlocks_DMA(&uSdHandle, (uint8_t *)pData, WriteAddr, NumOfBlocks) != HAL_OK)
  {
    return MSD_ERROR;
  }
  else
  {
    return MSD_OK;
  }
}

/**
  * @brief  Erases the specified memory area of the given SD card. 
  * @param  StartAddr: Start byte address
  * @param  EndAddr: End byte address
  * @retval SD status
  */
uint8_t BSP_SD_Erase(uint32_t StartAddr, uint32_t EndAddr)
{
  if(HAL_SD_Erase(&uSdHandle, StartAddr, EndAddr) != HAL_OK)
  {
    return MSD_ERROR;
  }
  else
  {
    return MSD_OK;
  }
}

/**
  * @brief  Initializes the SD MSP.
  * @param  hsd: SD handle
  * @param  Params : pointer on additional configuration parameters, can be NULL.
  * @retval None
  */
void HAL_SD_MspInit(SD_HandleTypeDef *hsd)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hsd->Instance==SDIO)
  {

    /* Enable SDIO clock */
    __HAL_RCC_SDIO_CLK_ENABLE();

    /* Enable GPIOs clock */
    SD_GPIO_CLK_ENABLE();

    /**SDIO GPIO Configuration
      PC8      ------> SDIO_D0
      PC9      ------> SDIO_D1
      PC10     ------> SDIO_D2
      PC11     ------> SDIO_D3
      PC12     ------> SDIO_CK
      PD2      ------> SDIO_CMD
    */

    /* Common GPIO configuration */
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_SDIO;
    
    /* GPIOC configuration */
    GPIO_InitStruct.Pin = SD_GPIO_PIN_D0;
    HAL_GPIO_Init(SD_GPIO_PORT_D0, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SD_GPIO_PIN_D1;
    HAL_GPIO_Init(SD_GPIO_PORT_D1, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SD_GPIO_PIN_D2;
    HAL_GPIO_Init(SD_GPIO_PORT_D2, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SD_GPIO_PIN_D3;
    HAL_GPIO_Init(SD_GPIO_PORT_D3, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SD_GPIO_PIN_CK;
    HAL_GPIO_Init(SD_GPIO_PORT_CK, &GPIO_InitStruct);

    /* GPIOD configuration */
    GPIO_InitStruct.Pin = SD_GPIO_PIN_CMD;
    HAL_GPIO_Init(SD_GPIO_PORT_CMD, &GPIO_InitStruct);

    /* NVIC configuration for SDIO interrupts */
    HAL_NVIC_SetPriority(SDIO_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(SDIO_IRQn);
    
    /* Enable DMA2 clocks */
    SD_DMAx_CLK_ENABLE();

    /* Configure DMA Rx parameters */
    hdma_sdio_rx.Init.Channel             = SD_DMAx_Rx_CHANNEL;
    hdma_sdio_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_sdio_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_sdio_rx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_sdio_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
    hdma_sdio_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_WORD;
    hdma_sdio_rx.Init.Mode                = DMA_PFCTRL;
    hdma_sdio_rx.Init.Priority            = DMA_PRIORITY_VERY_HIGH;
    hdma_sdio_rx.Init.FIFOMode            = DMA_FIFOMODE_ENABLE;
    hdma_sdio_rx.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL;
    hdma_sdio_rx.Init.MemBurst            = DMA_MBURST_INC4;
    hdma_sdio_rx.Init.PeriphBurst         = DMA_PBURST_INC4;
    hdma_sdio_rx.Instance                 = SD_DMAx_Rx_STREAM;
    
    /* Associate the DMA handle */
    __HAL_LINKDMA(hsd, hdmarx, hdma_sdio_rx);
    
    /* Deinitialize the stream for new transfer */
    HAL_DMA_DeInit(&hdma_sdio_rx);
    
    /* Configure the DMA stream */
    HAL_DMA_Init(&hdma_sdio_rx);
    
    /* Configure DMA Tx parameters */
    hdma_sdio_tx.Init.Channel             = SD_DMAx_Tx_CHANNEL;
    hdma_sdio_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;
    hdma_sdio_tx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_sdio_tx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_sdio_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
    hdma_sdio_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_WORD;
    hdma_sdio_tx.Init.Mode                = DMA_PFCTRL;
    hdma_sdio_tx.Init.Priority            = DMA_PRIORITY_VERY_HIGH;
    hdma_sdio_tx.Init.FIFOMode            = DMA_FIFOMODE_ENABLE;
    hdma_sdio_tx.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL;
    hdma_sdio_tx.Init.MemBurst            = DMA_MBURST_INC4;
    hdma_sdio_tx.Init.PeriphBurst         = DMA_PBURST_INC4;
    hdma_sdio_tx.Instance                 = SD_DMAx_Tx_STREAM;
    
    /* Associate the DMA handle */
    __HAL_LINKDMA(hsd, hdmatx, hdma_sdio_tx);
    
    /* Deinitialize the stream for new transfer */
    HAL_DMA_DeInit(&hdma_sdio_tx);
    
    /* Configure the DMA stream */
    HAL_DMA_Init(&hdma_sdio_tx); 
    
    /* NVIC configuration for DMA transfer complete interrupt */
    HAL_NVIC_SetPriority(SD_DMAx_Rx_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(SD_DMAx_Rx_IRQn);
    
    /* NVIC configuration for DMA transfer complete interrupt */
    HAL_NVIC_SetPriority(SD_DMAx_Tx_IRQn, 0x0F, 0);
    HAL_NVIC_EnableIRQ(SD_DMAx_Tx_IRQn);
  }

}

/**
  * @brief  DeInitializes the SD MSP.
  * @param  hsd: SD handle
  * @param  Params : pointer on additional configuration parameters, can be NULL.
  * @retval None
  */
void HAL_SD_MspDeInit(SD_HandleTypeDef *hsd)
{
  if(hsd->Instance==SDIO)
  {
    __HAL_RCC_SDIO_CLK_DISABLE();

    /**SDIO GPIO Configuration
    PC8      ------> SDIO_D0
    PC9      ------> SDIO_D1
    PC10     ------> SDIO_D2
    PC11     ------> SDIO_D3
    PC12     ------> SDIO_CK
    PD2      ------> SDIO_CMD
    */

    HAL_GPIO_DeInit(SD_GPIO_PORT_D0, SD_GPIO_PIN_D0);
    HAL_GPIO_DeInit(SD_GPIO_PORT_D1, SD_GPIO_PIN_D1);
    HAL_GPIO_DeInit(SD_GPIO_PORT_D2, SD_GPIO_PIN_D2);
    HAL_GPIO_DeInit(SD_GPIO_PORT_D3, SD_GPIO_PIN_D3);
    HAL_GPIO_DeInit(SD_GPIO_PORT_CK, SD_GPIO_PIN_CK);
    HAL_GPIO_DeInit(SD_GPIO_PORT_CMD, GPIO_PIN_2);

    /* SDIO DMA DeInit */
    HAL_DMA_DeInit(hsd->hdmarx);
    HAL_DMA_DeInit(hsd->hdmatx);

    /* SDIO interrupt DeInit */
    HAL_NVIC_DisableIRQ(SDIO_IRQn);
  }
}

/**
 * @brief  Detects if SD card is correctly plugged in the memory slot or not.
 * @retval Returns if SD is detected or not
 */
uint8_t BSP_SD_IsDetected(void)
{
  __IO uint8_t status = SD_PRESENT;
  
  /* Check SD card detect pin */
  if (HAL_GPIO_ReadPin(SD_DETECT_GPIO_PORT, SD_DETECT_PIN) == GPIO_PIN_SET)
  {
    status = SD_NOT_PRESENT;
  }

  return status;
}

/**
  * @brief  Gets the current SD card data status.
  * @retval Data transfer state.
  *          This value can be one of the following values:
  *            @arg  SD_TRANSFER_OK: No data transfer is acting
  *            @arg  SD_TRANSFER_BUSY: Data transfer is acting
  */
uint8_t BSP_SD_GetCardState(void)
{
  return((HAL_SD_GetCardState(&uSdHandle) == HAL_SD_CARD_TRANSFER ) ? SD_TRANSFER_OK : SD_TRANSFER_BUSY);
}
  
/**
  * @brief  Get SD information about specific SD card.
  * @param  CardInfo: Pointer to HAL_SD_CardInfoTypedef structure
  */
void BSP_SD_GetCardInfo(HAL_SD_CardInfoTypeDef *CardInfo)
{
  /* Get SD card Information */
  HAL_SD_GetCardInfo(&uSdHandle, CardInfo);
}

/**
  * @brief BSP SD Abort callback
  * @retval None
  * @note empty (up to the user to fill it in or to remove it if useless)
  */
__weak void BSP_SD_AbortCallback(void)
{

}

/**
  * @brief BSP SD Error callback
  * @retval None
  * @note empty (up to the user to fill it in or to remove it if useless)
  */
__weak void BSP_SD_ErrorCallback(void)
{

}

/**
  * @brief BSP Tx Transfer completed callback
  * @retval None
  * @note empty (up to the user to fill it in or to remove it if useless)
  */
__weak void BSP_SD_WriteCpltCallback(void)
{

}

/**
  * @brief BSP Rx Transfer completed callback
  * @retval None
  * @note empty (up to the user to fill it in or to remove it if useless)
  */
__weak void BSP_SD_ReadCpltCallback(void)
{

}

/**
  * @brief SD Abort callbacks
  * @param hsd: SD handle
  */
void HAL_SD_AbortCallback(SD_HandleTypeDef *hsd)
{
  UNUSED(hsd);
}

/**
  * @brief SD Error callbacks
  * @param hsd: SD handle
  */
void HAL_SD_ErrorCallback(SD_HandleTypeDef *hsd)
{
  UNUSED(hsd);
  BSP_SD_ErrorCallback();
  BSP_SD_HardwareRecover();
}

/**
  * @brief Tx Transfer completed callbacks
  * @param hsd: SD handle
  */
void HAL_SD_TxCpltCallback(SD_HandleTypeDef *hsd)
{
  UNUSED(hsd);
  BSP_SD_WriteCpltCallback();
}

/**
  * @brief Rx Transfer completed callbacks
  * @param hsd: SD handle
  */
void HAL_SD_RxCpltCallback(SD_HandleTypeDef *hsd)
{
  UNUSED(hsd);
  BSP_SD_ReadCpltCallback();
}


/* Force abort ongoing transfers and reinit SDIO/DMA */
void BSP_SD_HardwareRecover(void)
{
  /* 1) Try graceful abort */
  HAL_SD_Abort(&uSdHandle);

  /* 2) Abort DMA streams if still linked (safe-guard) */
  if (uSdHandle.hdmarx != NULL) 
  {
    HAL_DMA_Abort(uSdHandle.hdmarx);
  }
  if (uSdHandle.hdmatx != NULL) 
  {
    HAL_DMA_Abort(uSdHandle.hdmatx);
  }

  /* Clear all SDMMC error flags */
  __HAL_SD_CLEAR_FLAG(&uSdHandle, SDMMC_STATIC_FLAGS);

  /* Re-link DMA parent if lost (HAL bug prevention) */
  if (uSdHandle.hdmarx) 
  {
    uSdHandle.hdmarx->Parent = &uSdHandle;
  }

  if (uSdHandle.hdmatx)
  {
    uSdHandle.hdmatx->Parent = &uSdHandle;
  }

  /* Reassert 4-bit mode to resync with card */
  HAL_SD_ConfigWideBusOperation(&uSdHandle, SD_BUSWIDE);

  /* 3) Deinit HAL SD */
  // HAL_SD_DeInit(&uSdHandle);

  /* 4) Reset SDMMC peripheral clock to clear registers */
  // __HAL_RCC_SDMMC1_FORCE_RESET();
  // HAL_Delay(10);
  // __HAL_RCC_SDMMC1_RELEASE_RESET();
  // HAL_Delay(20);

  /* 5) Re-init HAL SD (this will call MSP Init and re-enable DMA/IRQ) */
  // if (HAL_SD_Init(&uSdHandle) != HAL_OK) 
  // {
  //   /* Failed to init - leave Stat as STA_NOINIT */
  //   return;
  // }

  /* 6) restore bus width if used */
  // HAL_SD_ConfigWideBusOperation(&uSdHandle, SD_BUSWIDE); /* or SD_BUSWIDE define you use */

  /* 7) small settle delay */
  // HAL_Delay(50);
}

