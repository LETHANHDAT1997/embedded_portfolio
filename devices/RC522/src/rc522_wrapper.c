/**
 * @file RC522_Wrapper.c
 * @brief STM32 HAL wrapper implementation for RC522 RFID reader library
 * @details This file ONLY contains hardware-specific implementations
 *          It does NOT call any RC522 high-level functions
 */

#include "rc522_wrapper.h"
#include "system_log.h"  // For logging macros

/* Sample hardware context for RC522 */
RC522_STM32_Context_t rfid_context_sample = { 
                                                .hspi       = POINTER_TO_SPI_HANDLE_RC522,
                                                .csPort     = SPI1_GPIO_PORT_CS,    // Cổng GPIO cho CS (thay đổi theo phần cứng)
                                                .csPin      = SPI1_PIN_CS,          // Pin GPIO cho CS (thay đổi theo phần cứng)
                                                .rstPort    = SPI1_GPIO_PORT_CE,    // Cổng GPIO cho RST (thay đổi theo phần cứng)
                                                .rstPin     = SPI1_PIN_CE           // Pin GPIO cho RST (thay đổi theo phần cứng)
                                            };
/* ============================================================================
 * STATIC VARIABLES
 * ============================================================================ */

// Static hardware context pointer (used by callback functions)
static RC522_STM32_Context_t *g_stm32Context = NULL;

/* ============================================================================
 * HARDWARE ABSTRACTION LAYER IMPLEMENTATIONS
 * ============================================================================ */

void RC522_Wrapper_ReadReg(uint8_t reg, uint8_t *value) 
{
    if (!g_stm32Context) return;

    // SPI read address format: MSB = 1, bits[6:1] = address, LSB = 0
    uint8_t addr = ((reg << 1) & 0x7E) | 0x80;

    // Chip select low
    HAL_GPIO_WritePin(g_stm32Context->csPort, g_stm32Context->csPin, GPIO_PIN_RESET);

    // Transmit address, receive data
    HAL_SPI_Transmit(g_stm32Context->hspi, &addr, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(g_stm32Context->hspi, value, 1, HAL_MAX_DELAY);

    // Chip select high
    HAL_GPIO_WritePin(g_stm32Context->csPort, g_stm32Context->csPin, GPIO_PIN_SET);

    RC522_Wrapper_Delay(1);  // Brief delay for stability
    
    //LOG_DEBUG("ReadReg: 0x%02X -> 0x%02X", reg, *value);
}

void RC522_Wrapper_WriteReg(uint8_t reg, uint8_t value) 
{
    if (!g_stm32Context) return;

    // SPI write address format: MSB = 0, bits[6:1] = address, LSB = 0
    uint8_t addr = (reg << 1) & 0x7E;

    // Chip select low
    HAL_GPIO_WritePin(g_stm32Context->csPort, g_stm32Context->csPin, GPIO_PIN_RESET);

    // Transmit address and data
    HAL_SPI_Transmit(g_stm32Context->hspi, &addr, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(g_stm32Context->hspi, &value, 1, HAL_MAX_DELAY);

    // Chip select high
    HAL_GPIO_WritePin(g_stm32Context->csPort, g_stm32Context->csPin, GPIO_PIN_SET);

    RC522_Wrapper_Delay(1);  // Brief delay for stability
    
    //LOG_DEBUG("WriteReg: 0x%02X = 0x%02X", reg, value);
}

void RC522_Wrapper_Delay(uint32_t ms) 
{
    HAL_Delay(ms);
}

uint32_t RC522_Wrapper_GetTick(void) 
{
    return HAL_GetTick();
}

/* ============================================================================
 * HARDWARE INITIALIZATION
 * ============================================================================ */

uint8_t RC522_Wrapper_HardwareInit(RC522_Handle_t *handle, RC522_STM32_Context_t *stm32Context) 
{
    if (!handle || !stm32Context) 
    {
        return STATUS_ERROR;
    }

    // Store hardware context globally for callbacks
    g_stm32Context = stm32Context;

    //LOG_DEBUG("RC522 Hardware Init started");

    // Hardware reset via GPIO
    HAL_GPIO_WritePin(stm32Context->rstPort, stm32Context->rstPin, GPIO_PIN_RESET);
    RC522_Wrapper_Delay(50);
    HAL_GPIO_WritePin(stm32Context->rstPort, stm32Context->rstPin, GPIO_PIN_SET);
    RC522_Wrapper_Delay(50);

    // Initialize RC522 handle with callback functions
    handle->readReg   = RC522_Wrapper_ReadReg;
    handle->writeReg  = RC522_Wrapper_WriteReg;
    handle->delay     = RC522_Wrapper_Delay;
    handle->getTick   = RC522_Wrapper_GetTick;
    handle->hwContext = stm32Context;

    //LOG_DEBUG("RC522 Hardware Init complete");
    return STATUS_OK;
}