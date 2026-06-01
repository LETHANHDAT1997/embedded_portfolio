/**
 * @file radio_module.c
 * @brief Triển khai lớp trung gian Radio 2.4GHz (nRF24L01+)
 */
#include "radio_module.h"
#include "RF24L01.h"

/* Biến nội bộ - chỉ file này cần biết */
static Radio_Mode_t         s_current_mode;
static bool                 s_initialized = false;
static Radio_RxCallback_t   s_rx_callback = NULL;

/**
 * @brief Callback nội bộ được gọi từ driver khi nhận dữ liệu qua IRQ
 * 
 *        Chuỗi gọi đầy đủ:
 *        Hardware IRQ → HAL_GPIO_EXTI_Callback()
 *            → BSP g_gpio_callback[NRF24L01P_IRQ_PIN]
 *            → nrf24l01p_callback()                     (RF24L01_Wrapper.c)
 *            → rftransmissionlistener_callback()
 *            → Radio_IRQ_InternalCallback()              (hàm này)
 *            → s_rx_callback()                           (hàm của Application)
 */
static void Radio_IRQ_InternalCallback(const uint8_t *rx_payload)
{
    if (s_rx_callback != NULL)
    {
        Radio_Packet_t packet;
        for (uint8_t i = 0; i < RADIO_PAYLOAD_DEFAULT_SIZE; i++)
        {
            packet.data[i] = rx_payload[i];
        }
        packet.length   = RADIO_PAYLOAD_DEFAULT_SIZE;
        packet.is_valid = true;

        s_rx_callback(&packet);
    }
}

/**
 * @brief Hàm khởi tạo module Radio
 * @param mode Chế độ hoạt động: RADIO_MODE_TX hoặc RADIO_MODE_RX
 */
Radio_Status_t Radio_Service_Init(Radio_Mode_t mode)
{
    nrf24l01p_status_t status;

    // Khởi tạo SPI cho nRF24L01+
    status = nrf24l01p_spi_init();
    if (status != NRF24L01P_OK)
    {
        return RADIO_APP_INIT_ERROR;
    }

    // Khởi tạo theo chế độ được chọn
    if (mode == RADIO_MODE_TX)
    {
        status = nrf24l01p_tx_init(&g_nrf24l01p_default_config_tx);
    }
    else
    {
        status = nrf24l01p_rx_init(&g_nrf24l01p_default_config_rx);
    }

    if (status != NRF24L01P_OK)
    {
        return RADIO_APP_INIT_ERROR;
    }

    s_current_mode = mode;
    s_initialized  = true;

    return RADIO_APP_OK;
}

/**
 * @brief Hàm hủy khởi tạo module Radio
 */
Radio_Status_t Radio_Service_Deinit(void)
{
    if (!s_initialized)
    {
        return RADIO_APP_OK;
    }

    nrf24l01p_power_down();
    nrf24l01p_spi_deinit();

    s_initialized  = false;
    s_rx_callback  = NULL;

    return RADIO_APP_OK;
}

/**
 * @brief Gửi dữ liệu qua RF
 * @param data    Con trỏ tới buffer dữ liệu cần gửi
 * @param length  Độ dài dữ liệu (tối đa RADIO_PAYLOAD_DEFAULT_SIZE bytes)
 */
Radio_Status_t Radio_Service_Send(const uint8_t *data, uint8_t length)
{
    if (!s_initialized)
    {
        return RADIO_APP_INIT_ERROR;
    }

    if (data == NULL || length == 0 || length > RADIO_PAYLOAD_DEFAULT_SIZE)
    {
        return RADIO_APP_INVALID_PARAM;
    }

    if (s_current_mode != RADIO_MODE_TX)
    {
        return RADIO_APP_INVALID_PARAM;
    }

    // Chuẩn bị payload với padding zero nếu dữ liệu ngắn hơn payload mặc định
    uint8_t tx_buffer[RADIO_PAYLOAD_DEFAULT_SIZE] = {0};
    for (uint8_t i = 0; i < length; i++)
    {
        tx_buffer[i] = data[i];
    }

    // Gửi dữ liệu qua driver
    nrf24l01p_status_t status = nrf24l01p_tx_transmit(tx_buffer);
    if (status != NRF24L01P_OK)
    {
        return RADIO_APP_SEND_ERROR;
    }

    // Xử lý trạng thái sau khi gửi (clear interrupt flags)
    status = nrf24l01p_tx_irq();
    if (status != NRF24L01P_OK)
    {
        return RADIO_APP_SEND_ERROR;
    }

    return RADIO_APP_OK;
}

/**
 * @brief Nhận dữ liệu từ RF (polling mode)
 * @param packet  Con trỏ tới cấu trúc lưu dữ liệu nhận được
 */
Radio_Status_t Radio_Service_Receive(Radio_Packet_t *packet)
{
    if (!s_initialized)
    {
        return RADIO_APP_INIT_ERROR;
    }

    if (packet == NULL)
    {
        return RADIO_APP_INVALID_PARAM;
    }

    if (s_current_mode != RADIO_MODE_RX)
    {
        return RADIO_APP_INVALID_PARAM;
    }

    // Kiểm tra FIFO có dữ liệu hay không
    uint8_t fifo_status = nrf24l01p_get_fifo_status();
    if (fifo_status & (1 << 0))  // RX_EMPTY bit
    {
        packet->is_valid = false;
        return RADIO_APP_NO_DATA;
    }

    // Đọc dữ liệu từ RX FIFO
    uint8_t rx_buffer[RADIO_PAYLOAD_DEFAULT_SIZE];
    nrf24l01p_status_t status = nrf24l01p_rx_receive(rx_buffer);
    if (status != NRF24L01P_OK)
    {
        packet->is_valid = false;
        return RADIO_APP_RECEIVE_ERROR;
    }

    // Copy dữ liệu sang struct của Application
    for (uint8_t i = 0; i < RADIO_PAYLOAD_DEFAULT_SIZE; i++)
    {
        packet->data[i] = rx_buffer[i];
    }
    packet->length   = RADIO_PAYLOAD_DEFAULT_SIZE;
    packet->is_valid = true;

    return RADIO_APP_OK;
}

/**
 * @brief Đăng ký callback khi nhận dữ liệu qua IRQ
 * @param callback  Hàm callback sẽ được gọi khi có dữ liệu mới
 */
Radio_Status_t Radio_Service_RegisterCallback(Radio_RxCallback_t callback)
{
    if (!s_initialized)
    {
        return RADIO_APP_INIT_ERROR;
    }

    if (callback == NULL)
    {
        return RADIO_APP_INVALID_PARAM;
    }

    s_rx_callback = callback;

    // Đăng ký callback nội bộ với driver nRF24L01+
    // Bên trong nrf24l01p_irq_init, driver sẽ tự gọi BSP_GPIO_SetCallback() 
    // để đăng ký EXTI handler → không cần Service chạm System_Manager
    nrf24l01p_status_t status = nrf24l01p_irq_init(Radio_IRQ_InternalCallback);
    if (status != NRF24L01P_OK)
    {
        s_rx_callback = NULL;
        return RADIO_APP_INIT_ERROR;
    }

    return RADIO_APP_OK;
}
