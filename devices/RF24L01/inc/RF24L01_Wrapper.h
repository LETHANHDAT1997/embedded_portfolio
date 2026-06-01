#ifndef RF24L01_WRAPPER_H
#define RF24L01_WRAPPER_H

#ifdef STM32F446xx
#include "platform_support.h"

/* External SPI handle - should be defined in main.c */
extern SPI_HandleTypeDef hspi1;                    // Change to match your SPI instance (hspi1, hspi2, etc.)
#define POINTER_TO_SPI_HANDLE_NRF24L01P    &hspi1  ///< Pointer to the SPI handle

/* External GPIO Port and Pin definitions - should be defined in main.h or here */
#define NRF24L01P_CS_PORT    SPI1_GPIO_PORT_CS
#define NRF24L01P_CS_PIN     SPI1_PIN_CS
#define NRF24L01P_CE_PORT    SPI1_GPIO_PORT_CE
#define NRF24L01P_CE_PIN     SPI1_PIN_CE
#define NRF24L01P_IRQ_PORT   SPI1_GPIO_PORT_IRQ
#define NRF24L01P_IRQ_PIN    SPI1_PIN_IRQ
#define NRF24L01P_IRQ_ENABLE                 1         ///< Enable IRQ (1 to enable, 0 to disable)
#define NRF24L01P_DEFAULT_STATIC_PAYLOAD_BYTES 8       ///< Default static payload length (1-32 bytes)

/* Error Codes */
typedef enum {
    NRF24L01P_OK = 0,           ///< Operation successful
    NRF24L01P_ERR_INVALID_PARAM, ///< Invalid parameter
    NRF24L01P_ERR_SPI,          ///< SPI communication error
    NRF24L01P_ERR_NO_DATA       ///< No data in RX FIFO
} nrf24l01p_status_t;

nrf24l01p_status_t nrf24l01p_spi_init(void);
void nrf24l01p_spi_deinit(void);
void RF24L01_DelayUs(uint32_t us);
void cs_low(void);
void cs_high(void);
void ce_high(void);
void ce_low(void);
nrf24l01p_status_t spi_transfer(uint8_t *tx_buf, uint8_t *rx_buf, uint16_t len);
nrf24l01p_status_t read_register(uint8_t reg, uint8_t *value);
nrf24l01p_status_t write_register(uint8_t reg, uint8_t value);

#endif // STM32F446xx

#endif // RF24L01_WRAPPER_H
