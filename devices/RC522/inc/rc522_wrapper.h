/**
 * @file RC522_Wrapper.h
 * @brief STM32 HAL wrapper for RC522 RFID reader library
 * @details This wrapper provides STM32-specific hardware abstraction for the RC522 library
 *          This is the LOWEST layer - it only provides hardware interface functions
 */

#ifndef RC522_WRAPPER_H
#define RC522_WRAPPER_H

#include <stdio.h>
#include "platform_support.h"

/* ============================================================================
 * STATUS CODES
 * ============================================================================ */

#define STATUS_OK           0x00  // Success
#define STATUS_ERROR        0x01  // Generic error
#define STATUS_TIMEOUT      0x02  // Timeout occurred
#define STATUS_COLLISION    0x03  // Collision detected
#define STATUS_NO_ROOM      0x04  // No room in buffer
#define STATUS_CRC_WRONG    0x05  // CRC check failed
#define STATUS_MIFARE_NACK  0x06  // MIFARE card returned NACK

/* ============================================================================
 * TYPE DEFINITIONS
 * ============================================================================ */

/**
 * @brief Function pointer types for hardware abstraction layer
 */
typedef void (*RC522_ReadRegFunc)(uint8_t reg, uint8_t *value);
typedef void (*RC522_WriteRegFunc)(uint8_t reg, uint8_t value);
typedef void (*RC522_DelayFunc)(uint32_t ms);
typedef uint32_t (*RC522_GetTickFunc)(void);

/**
 * @brief RC522 device handle structure
 * @note This structure must be initialized with platform-specific functions
 */
typedef struct 
{
    RC522_ReadRegFunc   readReg;   // Function to read a register
    RC522_WriteRegFunc  writeReg;  // Function to write a register
    RC522_DelayFunc     delay;     // Function for delays
    RC522_GetTickFunc   getTick;   // Function to get system tick (for timeouts)
    void               *hwContext; // Platform-specific hardware context
} RC522_Handle_t;

/**
 * @brief STM32-specific hardware context for RC522
 */
typedef struct 
{
    SPI_HandleTypeDef *hspi;      // SPI handle for communication
    GPIO_TypeDef      *csPort;    // Chip Select GPIO port
    uint16_t           csPin;     // Chip Select GPIO pin
    GPIO_TypeDef      *rstPort;   // Reset GPIO port
    uint16_t           rstPin;    // Reset GPIO pin
} RC522_STM32_Context_t;

/* ============================================================================
 * GLOBAL VARIABLES
 * ============================================================================ */
extern SPI_HandleTypeDef hspi1;                     // Change to match your SPI instance (hspi1, hspi2, etc.)
#define POINTER_TO_SPI_HANDLE_RC522    &hspi1       ///< Pointer to the SPI handle
extern RC522_STM32_Context_t rfid_context_sample;  // Example context definition (should be defined in rc522_wrapper.c)
/* ============================================================================
 * HARDWARE ABSTRACTION LAYER FUNCTIONS
 * ============================================================================ */

/**
 * @brief Read register via STM32 SPI
 * @param reg Register address
 * @param value Pointer to store register value
 */
void RC522_Wrapper_ReadReg(uint8_t reg, uint8_t *value);

/**
 * @brief Write register via STM32 SPI
 * @param reg Register address
 * @param value Value to write
 */
void RC522_Wrapper_WriteReg(uint8_t reg, uint8_t value);

/**
 * @brief Delay using HAL
 * @param ms Delay in milliseconds
 */
void RC522_Wrapper_Delay(uint32_t ms);

/**
 * @brief Get system tick using HAL
 * @return Current system tick value
 */
uint32_t RC522_Wrapper_GetTick(void);

/**
 * @brief Initialize STM32 hardware for RC522
 * @param handle Pointer to RC522 handle (will be populated with function pointers)
 * @param stm32Context Pointer to STM32-specific hardware context
 * @return STATUS_OK on success, STATUS_ERROR on failure
 * @note This only performs hardware setup (GPIO reset, function pointer assignment)
 */
uint8_t RC522_Wrapper_HardwareInit(RC522_Handle_t *handle, RC522_STM32_Context_t *stm32Context);

#endif /* RC522_WRAPPER_H */