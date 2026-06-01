#include "RF24L01.h"

#ifdef RASPBERRY_PI_ZERO_2W

/* Global SPI handle */
int nrf24l01p_spi_handle = -1;

/* Initialize SPI and GPIO */
nrf24l01p_status_t nrf24l01p_spi_init(void) 
{
    if (gpioInitialise() < 0) 
    {
        // printf("GPIO initialization failed");
        return NRF24L01P_ERR_SPI;
    }

    // Initialize GPIO for CS and CE
    if  (
            gpioSetMode(NRF24L01P_SPI_CS_GPIO, PI_OUTPUT)   != 0 ||
            gpioSetMode(NRF24L01P_CE_GPIO, PI_OUTPUT)       != 0
        ) 
    {
        // printf("Failed to set GPIO mode for CS=%d or CE=%d\n", NRF24L01P_SPI_CS_GPIO, NRF24L01P_CE_GPIO);
        gpioTerminate();
        return NRF24L01P_ERR_SPI;
    }
    cs_high();     // CS high by default
    ce_low();      // CE low by default
    RF24L01_DelayUs(1000); // Ensure stable initial state (1 ms)

    // Initialize SPI
    nrf24l01p_spi_handle = spiOpen(NRF24L01P_SPI_CHANNEL, NRF24L01P_SPI_SPEED, 0);
    if (nrf24l01p_spi_handle < 0) 
    {
        // printf("SPI open failed: %d\n", nrf24l01p_spi_handle);
        gpioTerminate();
        return NRF24L01P_ERR_SPI;
    }

    // printf("SPI initialized successfully\n");
    return NRF24L01P_OK;
}

/* Deinitialize SPI and GPIO */
void nrf24l01p_spi_deinit(void) 
{
    if (nrf24l01p_spi_handle >= 0) 
    {
        spiClose(nrf24l01p_spi_handle);
        nrf24l01p_spi_handle = -1;
    }
    gpioTerminate();
}

/* Private Functions */
void RF24L01_DelayUs(uint32_t us) 
{
    if (us > 0) 
    {
        Delay_Time_Us(us);
    }
}

void cs_low(void) 
{
    gpioWrite(NRF24L01P_SPI_CS_GPIO, PI_LOW);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void cs_high(void) 
{
    gpioWrite(NRF24L01P_SPI_CS_GPIO, PI_HIGH);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void ce_high(void) 
{
    gpioWrite(NRF24L01P_CE_GPIO, PI_HIGH);
    RF24L01_DelayUs(50); // Increased delay for stability
}

void ce_low(void) 
{
    gpioWrite(NRF24L01P_CE_GPIO, PI_LOW);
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
    int result = spiXfer(nrf24l01p_spi_handle, (char *)tx_buf, (char *)rx_buf, len);
    cs_high();

    if (result != len) 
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
        // Thiết lập callback cho ngắt (cả rising và falling edge)
        int status = gpioSetAlertFunc(NRF24L01P_IRQ_GPIO, nrf24l01p_callback);
        if (status < 0) 
        {
            return NRF24L01P_ERR_SPI;
        }
        return NRF24L01P_OK;
    }

    /* 
        Callback function for RF24L01 
        Depending on the library system, there will be different types of callback functions.
    */
    static void nrf24l01p_callback(int gpio, int level, uint32_t tick) 
    {
        if (gpio == NRF24L01P_IRQ_GPIO && level == 0) 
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
    }
#endif

#endif // RASPBERRY_PI_ZERO_2W

