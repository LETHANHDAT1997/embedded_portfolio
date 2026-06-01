#include "weact_stm32446.h"
#include "string.h"

/* UART config */
UART_HandleTypeDef  huart1;
DMA_HandleTypeDef   hdma_usart1_rx;
DMA_HandleTypeDef   hdma_usart1_tx;
volatile USART1_Callback_t g_USART1_Callback = NULL;
volatile char  rx_buffer[STM32_PORT_MICRORL_RX_BUFFER_SIZE];
volatile bool  is_USART1_tx_ready = true;

/* Override lại hàm write để sử dụng printf */
int _write(int file, char *ptr, int len)
{
    UNUSED(file);
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval True/False
  */
bool BSP_USART1_Init(void)
{
  huart1.Instance           = USART1_NAME_INSTANCE;
  huart1.Init.BaudRate      = USART1_BAUDRATE;
  huart1.Init.WordLength    = USART1_WORDLENGTH;
  huart1.Init.StopBits      = USART1_STOPBITS;
  huart1.Init.Parity        = USART1_PARITY;
  huart1.Init.Mode          = USART1_MODE;
  huart1.Init.HwFlowCtl     = USART1_HWCONTROL;
  huart1.Init.OverSampling  = USART1_OVERSAMPLING;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    return false;
  }
  /* Restart DMA reception */
  HAL_UART_Receive_DMA(&USART1_HANDLE, rx_buffer, STM32_PORT_MICRORL_RX_BUFFER_SIZE);
  return true;

}

/**
  * @brief UART MSP Initialization
  * This function configures the hardware resources used in this example
  * @param huart: UART handle pointer
  * @retval None
  */
void HAL_UART_MspInit(UART_HandleTypeDef* huart)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(huart->Instance==USART1_NAME_INSTANCE)
  {
    /* Peripheral clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_USART1_GPIO_ENABLE();
    __HAL_DMA_USART1_GPIO_ENABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin         = USART1_TX_PIN;
    GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull        = GPIO_NOPULL;
    GPIO_InitStruct.Speed       = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate   = GPIO_AF7_USART1;
    HAL_GPIO_Init(USART1_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin         = USART1_RX_PIN;
    GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull        = GPIO_NOPULL;
    GPIO_InitStruct.Speed       = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate   = GPIO_AF7_USART1;
    HAL_GPIO_Init(USART1_RX_PORT, &GPIO_InitStruct);

    /* USART1 DMA Init */
    /* USART1_RX Init */
    hdma_usart1_rx.Instance                 = USART1_RX_DMA_STREAM;
    hdma_usart1_rx.Init.Channel             = USART1_RX_DMA_CHANNEL;
    hdma_usart1_rx.Init.Direction           = USART1_RX_DIRECTION;
    hdma_usart1_rx.Init.PeriphInc           = USART1_RX_PERIPH_INC;
    hdma_usart1_rx.Init.MemInc              = USART1_RX_MEM_INC;
    hdma_usart1_rx.Init.PeriphDataAlignment = USART1_RX_PERIPH_DATA_ALIGN;
    hdma_usart1_rx.Init.MemDataAlignment    = USART1_RX_MEM_DATA_ALIGN;
    hdma_usart1_rx.Init.Mode                = USART1_RX_MODE;
    hdma_usart1_rx.Init.Priority            = USART1_RX_PRIORITY;
    hdma_usart1_rx.Init.FIFOMode            = USART1_RX_FIFO_MODE;
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
    {
        // Do nothing
    }

    __HAL_LINKDMA(huart,hdmarx,hdma_usart1_rx);

    /* USART1_TX Init */
    hdma_usart1_tx.Instance                 = USART1_TX_DMA_STREAM;
    hdma_usart1_tx.Init.Channel             = USART1_TX_DMA_CHANNEL;
    hdma_usart1_tx.Init.Direction           = USART1_TX_DIRECTION;
    hdma_usart1_tx.Init.PeriphInc           = USART1_TX_PERIPH_INC;
    hdma_usart1_tx.Init.MemInc              = USART1_TX_MEM_INC;
    hdma_usart1_tx.Init.PeriphDataAlignment = USART1_TX_PERIPH_DATA_ALIGN;
    hdma_usart1_tx.Init.MemDataAlignment    = USART1_TX_MEM_DATA_ALIGN;
    hdma_usart1_tx.Init.Mode                = USART1_TX_MODE;
    hdma_usart1_tx.Init.Priority            = USART1_TX_PRIORITY;
    hdma_usart1_tx.Init.FIFOMode            = USART1_TX_FIFO_MODE;
    if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK)
    {
      // Do nothing
    }

    __HAL_LINKDMA(huart,hdmatx,hdma_usart1_tx);

    /* USART1_IRQn interrupt configuration */
    HAL_NVIC_SetPriority(USART1_IRQn, PRIORITY_USART1_IRQ, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);

    /* DMA2_Stream6_IRQn interrupt configuration (TX) */
    HAL_NVIC_SetPriority(USART1_TX_DMA_IRQn, PRIORITY_USART1_TX_DMA_IRQ, 0);
    HAL_NVIC_EnableIRQ(USART1_TX_DMA_IRQn);

    /* DMA2_Stream7_IRQn interrupt configuration (RX) */
    /* Đặt RX mức thấp hơn TX 1 chút (số lớn hơn là ưu tiên thấp hơn) */
    HAL_NVIC_SetPriority(USART1_RX_DMA_IRQn, PRIORITY_USART1_RX_DMA_IRQ, 0);
    HAL_NVIC_EnableIRQ(USART1_RX_DMA_IRQn);
  }

}

/**
  * @brief UART MSP De-Initialization
  * This function freeze the hardware resources used in this example
  * @param huart: UART handle pointer
  * @retval None
  */
void HAL_UART_MspDeInit(UART_HandleTypeDef* huart)
{
  if(huart->Instance==USART1_NAME_INSTANCE)
  {
    /* Peripheral clock disable */
    __HAL_RCC_USART1_GPIO_DISABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(USART1_TX_PORT, USART1_TX_PIN);
    HAL_GPIO_DeInit(USART1_RX_PORT, USART1_RX_PIN);

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(huart->hdmarx);
    HAL_DMA_DeInit(huart->hdmatx);

    /* USART1 interrupt DeInit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
    HAL_NVIC_DisableIRQ(USART1_TX_DMA_IRQn);
    HAL_NVIC_DisableIRQ(USART1_RX_DMA_IRQn);
  }

}

/**
 * @brief Helper function to print directly to UART using DMA (non-blocking)
 * @param str: String to print
 */
void BSP_UART_Print(const char* str) 
{
    if (str == NULL) 
    {
        return;
    }
    uint32_t len = strlen(str);
    
    if (len == 0) 
    {
        return;
    }
    
    HAL_UART_Transmit(&USART1_HANDLE, (uint8_t*)str, len, HAL_MAX_DELAY);
}

/**
 * @brief Register a callback function for USART1 events
 * @param callback: Function pointer to the callback
 */
void BSP_USART1_RegisterCallback(USART1_Callback_t callback)
{
    g_USART1_Callback = callback;
}

/**
 * @brief UART RX Complete Callback
 * @param huart: UART handle pointer
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) 
{
    
    if (huart->Instance == USART1_NAME_INSTANCE) 
    {
        /*
          Only call print if TX/DMA is not busy 
          Feed received character to microrl 
        */
        if (g_USART1_Callback != NULL) 
        {
            g_USART1_Callback(rx_buffer);
            // BSP_LED1_TOGGLE();
        }
        
        /* Restart DMA reception */
        HAL_UART_Receive_DMA(&USART1_HANDLE, rx_buffer, STM32_PORT_MICRORL_RX_BUFFER_SIZE);
    }
}

/**
 * @brief UART TX Complete Callback
 * @param huart: UART handle pointer
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1_NAME_INSTANCE)
    {
        // BSP_LED1_ON();
        is_USART1_tx_ready = true;
    }
}

/**
 * @brief Get the current state of USART1
 * @return HAL_UART_StateTypeDef: Current state of USART1
 */
HAL_UART_StateTypeDef BSP_UART1_GetStateTX(void)
{
    return is_USART1_tx_ready ? HAL_UART_STATE_READY : HAL_UART_STATE_BUSY_TX;
}

/**
 * @brief Set the state of USART1
 * @param state: New state to set for USART1
 */
void BSP_UART1_SetStateTX(HAL_UART_StateTypeDef state)
{
    if (state == HAL_UART_STATE_READY) 
    {
        is_USART1_tx_ready = true;
    } 
    else if (state == HAL_UART_STATE_BUSY_TX) 
    {
        is_USART1_tx_ready = false;
    }
}