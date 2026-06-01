#include "RF24L01.h"

#ifdef STM32F446xx

#if NRF24L01P_IRQ_ENABLE == 1
static void nrf24l01p_callback(void);
#endif

/* Initialize SPI and GPIO */
nrf24l01p_status_t nrf24l01p_spi_init(void) 
{
    // Note: SPI and GPIO are already initialized by HAL_SPI_MspInit() and MX_GPIO_Init()
    // This function just sets initial states
    
    cs_high();     // CS high by default
    ce_low();      // CE low by default
    RF24L01_DelayUs(1000); // Ensure stable initial state (1 ms)

    // printf("SPI initialized successfully\n");
    return NRF24L01P_OK;
}

/* Deinitialize SPI and GPIO */
void nrf24l01p_spi_deinit(void) 
{
    // Note: In STM32 HAL, deinitialization is typically handled by HAL_SPI_DeInit()
    // called from the main application if needed
    ce_low();
    cs_high();
}

/* Private Functions */
void RF24L01_DelayUs(uint32_t us) 
{
    if (us > 0) 
    {
        // Use HAL delay or DWT cycle counter for microsecond delays
        // This is a simple implementation using HAL_Delay for milliseconds
        // For precise microsecond delays, implement DWT-based delay or use TIM
        if (us >= 1000) 
        {
            HAL_Delay(us / 1000);
            us = us % 1000;
        }
        
        // For sub-millisecond delays, use busy-wait with SystemCoreClock
        // This is approximate and depends on optimization level
        uint32_t cycles = (SystemCoreClock / 1000000) * us / 3;
        for (uint32_t i = 0; i < cycles; i++) 
        {
            __NOP();
        }
    }
}

void cs_low(void) 
{
    HAL_GPIO_WritePin(NRF24L01P_CS_PORT, NRF24L01P_CS_PIN, GPIO_PIN_RESET);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void cs_high(void) 
{
    HAL_GPIO_WritePin(NRF24L01P_CS_PORT, NRF24L01P_CS_PIN, GPIO_PIN_SET);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void ce_high(void) 
{
    HAL_GPIO_WritePin(NRF24L01P_CE_PORT, NRF24L01P_CE_PIN, GPIO_PIN_SET);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void ce_low(void) 
{
    HAL_GPIO_WritePin(NRF24L01P_CE_PORT, NRF24L01P_CE_PIN, GPIO_PIN_RESET);
    RF24L01_DelayUs(50); // Increased delay for stability
}

nrf24l01p_status_t spi_transfer(uint8_t *tx_buf, uint8_t *rx_buf, uint16_t len) 
{
    if (tx_buf == NULL || rx_buf == NULL || len == 0) 
    {
        //// printf("Invalid parameters in spi_transfer\n");
        return NRF24L01P_ERR_INVALID_PARAM;
    }

    cs_low();
    HAL_StatusTypeDef result = HAL_SPI_TransmitReceive(POINTER_TO_SPI_HANDLE_NRF24L01P, tx_buf, rx_buf, len, HAL_MAX_DELAY);
    cs_high();

    if (result != HAL_OK) 
    {
        //// printf("SPI transfer failed\n");
        return NRF24L01P_ERR_SPI;
    }
    return NRF24L01P_OK;
}

nrf24l01p_status_t read_register(uint8_t reg, uint8_t *value) 
{
    if (value == NULL) 
    {
        //// printf("Invalid pointer in read_register\n");
        return NRF24L01P_ERR_INVALID_PARAM;
    }

    uint8_t tx_buf[2] = {NRF24L01P_CMD_R_REGISTER | (reg & 0x1F), 0xFF};
    uint8_t rx_buf[2];

    nrf24l01p_status_t status = spi_transfer(tx_buf, rx_buf, 2);

    if (status != NRF24L01P_OK) 
    {
        //// printf("SPI read failed for register 0x%02X\n", reg);
        return status;
    }

    *value = rx_buf[1];
    return NRF24L01P_OK;
}

nrf24l01p_status_t write_register(uint8_t reg, uint8_t value) 
{
    uint8_t tx_buf[2] = {NRF24L01P_CMD_W_REGISTER | (reg & 0x1F), value};
    uint8_t rx_buf[2];

    nrf24l01p_status_t status = spi_transfer(tx_buf, rx_buf, 2);

    if (status != NRF24L01P_OK) 
    {
        //// printf("SPI write failed for register 0x%02X\n", reg);
        return status;
    }

    /* 
        Nếu là thanh ghi STATUS hoặc FIFO_STATUS, không cần so sánh giá trị vì các thanh ghi này thể tự động cập nhật lại giá trị 
        + NRF24L01P_REG_STATUS: Các bit RX_DR, TX_DS, MAX_RT bị clear tự động khi ghi vào
        + NRF24L01P_REG_FIFO_STATUS: Các bit TX_EMPTY, RX_EMPTY cũng tự động cập nhật khi ghi vào
        Do đó, chỉ cần đọc lại để xác nhận ghi thành công, không cần so sánh giá trị cứng.
        Việc này giúp tránh lỗi khi ghi vào các thanh ghi này, vì chúng có thể tự động thay đổi giá trị ngay sau khi ghi.
        Nếu cần so sánh giá trị cứng, có thể bỏ qua phần này.
    */
    if (reg == NRF24L01P_REG_STATUS || reg == NRF24L01P_REG_FIFO_STATUS) 
    {
        uint8_t read_back = 0;
        if (read_register(reg, &read_back) != NRF24L01P_OK) 
        {   
//          // printf("Lỗi SPI khi đọc lại STATUS/FIFO_STATUS\n");
            return NRF24L01P_ERR_SPI;
        }
//       // printf("Đã ghi reg 0x%02X, đọc lại=0x%02X (không so sánh cứng)\n", reg, read_back);
        return NRF24L01P_OK;
    }

    // Với các thanh ghi khác phải kiểm tra giá trị chính xác
    uint8_t read_back = 0;
    if (read_register(reg, &read_back) != NRF24L01P_OK || read_back != value) 
    {
//      // printf("Ghi reg 0x%02X thất bại, expected=0x%02X, got=0x%02X\n", reg, value, read_back);
        return NRF24L01P_ERR_SPI;
    }

    return NRF24L01P_OK;
}

#if NRF24L01P_IRQ_ENABLE == 1

    /* IRQ Callback Function */
    rftransmissionlistener_irq_callback_t rftransmissionlistener_callback = NULL;

    /* Initialize IRQ for RF24L01 */
    nrf24l01p_status_t nrf24l01p_irq_init(rftransmissionlistener_irq_callback_t function_callback) 
    {
        if(function_callback == NULL) 
        {
            return NRF24L01P_ERR_INVALID_PARAM;
        }
        rftransmissionlistener_callback = function_callback;
        
        // Đăng ký EXTI handler với BSP GPIO callback system
        // Khi IRQ pin của nRF24L01+ kéo LOW, BSP sẽ tự động gọi nrf24l01p_callback()
        BSP_GPIO_SetCallback(nrf24l01p_callback, NRF24L01P_IRQ_PIN);
        
        return NRF24L01P_OK;
    }

    static void nrf24l01p_callback(void) 
    {

        uint8_t rx_payload[NRF24L01P_DEFAULT_STATIC_PAYLOAD_BYTES];
        nrf24l01p_status_t status = nrf24l01p_rx_irq(rx_payload);
        if (status == NRF24L01P_OK) 
        {
            // printf("Received data: ");
            for (int i = 0; i < NRF24L01P_DEFAULT_STATIC_PAYLOAD_BYTES; i++)
            {
                // printf("%02X ", rx_payload[i]);
            }
            // printf("\n");
            // Call the user-defined callback function with the received payload
            if (rftransmissionlistener_callback != NULL)
            {
                rftransmissionlistener_callback(rx_payload);
            }
            else 
            {
                // printf("No callback function set\n");
            }
        } 
        else 
        {
            // printf("Failed to receive data\n");
        }
        
    }
#endif  // NRF24L01P_IRQ_ENABLE == 1

#endif // STM32F446xx
