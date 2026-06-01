#ifndef RF24L01_WRAPPER_H
#define RF24L01_WRAPPER_H

#ifdef RASPBERRY_PI_ZERO_2W
#include <pigpio.h>

/* Hardware Configuration Macros */
#define NRF24L01P_SPI_CHANNEL                0         ///< SPI channel (0 for SPI0)
#define NRF24L01P_SPI_SPEED                  1000000   ///< SPI speed (250 kHz, reduced further for reliability)
#define NRF24L01P_SPI_CS_GPIO                8         ///< GPIO for Chip Select (GPIO8 for CE0 on SPI0)
#define NRF24L01P_CE_GPIO                    17        ///< GPIO for Chip Enable (GPIO17)
#define NRF24L01P_IRQ_GPIO                   27        ///< GPIO pin for IRQ
#define NRF24L01P_IRQ_ENABLE                 0         ///< Enable IRQ (1 to enable, 0 to disable)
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

#endif // RASPBERRY_PI_ENVIROMENT

#endif // RF24L01_WRAPPER_H
