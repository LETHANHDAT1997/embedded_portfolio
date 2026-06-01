/**
 * @file RC522.h
 * @brief Hardware-independent MFRC522 RFID reader driver
 * @details This library provides core functionality for the MFRC522 RFID reader.
 *          It is designed to be portable across different microcontroller platforms.
 */

#ifndef RC522_H
#define RC522_H

#include <stdint.h>
#include "rc522_wrapper.h"  // For RC522_Handle_t and status codes

/* ============================================================================
 * REGISTER DEFINITIONS
 * ============================================================================ */

// Command and control registers
#define PCD_CommandReg      0x01  // Starts and stops command execution
#define PCD_ComIEnReg       0x02  // Enable/disable interrupt request control bits
#define PCD_DivIEnReg       0x03  // Enable/disable interrupt request control bits
#define PCD_ComIrqReg       0x04  // Interrupt request bits
#define PCD_DivIrqReg       0x05  // Interrupt request bits
#define PCD_ErrorReg        0x06  // Error bits showing the error status
#define PCD_Status1Reg      0x07  // Communication status bits
#define PCD_Status2Reg      0x08  // Receiver and transmitter status bits
#define PCD_FIFODataReg     0x09  // Input/output of 64 byte FIFO buffer
#define PCD_FIFOLevelReg    0x0A  // Number of bytes stored in FIFO buffer
#define PCD_WaterLevelReg   0x0B  // Level for FIFO underflow/overflow warning
#define PCD_ControlReg      0x0C  // Miscellaneous control registers
#define PCD_BitFramingReg   0x0D  // Adjustments for bit-oriented frames

// Configuration registers
#define PCD_CollReg         0x0E  // Bit position of first bit-collision detected
#define PCD_ModeReg         0x11  // Defines general modes for transmitting/receiving
#define PCD_TxModeReg       0x12  // Defines transmission data rate and framing
#define PCD_RxModeReg       0x13  // Defines reception data rate and framing
#define PCD_TxControlReg    0x14  // Controls logical behavior of antenna driver pins
#define PCD_TxAutoReg       0x15  // Controls transmit modulation settings
#define PCD_TxSelReg        0x16  // Selects internal sources for antenna driver
#define PCD_RxSelReg        0x17  // Selects internal receiver settings
#define PCD_RxThresholdReg  0x18  // Selects thresholds for bit decoder
#define PCD_DemodReg        0x19  // Defines demodulator settings
#define PCD_MfTxReg         0x1C  // Controls some MIFARE communication transmit parameters
#define PCD_MfRxReg         0x1D  // Controls some MIFARE communication receive parameters
#define PCD_SerialSpeedReg  0x1F  // Selects speed of serial UART interface

// RF configuration registers
#define PCD_CRCResultRegH   0x21  // Shows MSB of CRC calculation
#define PCD_CRCResultRegL   0x22  // Shows LSB of CRC calculation
#define PCD_ModWidthReg     0x24  // Controls ModWidth setting
#define PCD_RFCfgReg        0x26  // Configures receiver gain
#define PCD_GsNReg          0x27  // Selects conductance of antenna driver pins
#define PCD_CWGsPReg        0x28  // Defines conductance of p-driver during no modulation
#define PCD_ModGsPReg       0x29  // Defines conductance of p-driver during modulation

// Timer registers
#define PCD_TModeReg        0x2A  // Defines timer settings
#define PCD_TPrescalerReg   0x2B  // Defines timer prescaler
#define PCD_TReloadRegH     0x2C  // Defines 16-bit timer reload value (high)
#define PCD_TReloadRegL     0x2D  // Defines 16-bit timer reload value (low)
#define PCD_TCounterValRegH 0x2E  // Shows 16-bit timer value (high)
#define PCD_TCounterValRegL 0x2F  // Shows 16-bit timer value (low)

// Test registers
#define PCD_TestSel1Reg     0x31  // General test signal configuration
#define PCD_TestSel2Reg     0x32  // General test signal configuration
#define PCD_TestPinEnReg    0x33  // Enables pin output driver on pins D1-D7
#define PCD_TestPinValueReg 0x34  // Defines values for D1-D7 when used as I/O bus
#define PCD_TestBusReg      0x35  // Shows state of internal test bus
#define PCD_AutoTestReg     0x36  // Controls digital self test
#define PCD_VersionReg      0x37  // Shows MFRC522 software version
#define PCD_AnalogTestReg   0x38  // Controls analog self test
#define PCD_TestDAC1Reg     0x39  // Defines test value for TestDAC1
#define PCD_TestDAC2Reg     0x3A  // Defines test value for TestDAC2
#define PCD_TestADCReg      0x3B  // Shows value of ADC I and Q channels

/* ============================================================================
 * COMMAND DEFINITIONS
 * ============================================================================ */

#define PCD_Idle            0x00  // No action, cancels current command
#define PCD_Mem             0x01  // Stores 25 bytes into internal buffer
#define PCD_GenerateRandomID 0x02 // Generates 10-byte random ID number
#define PCD_CalcCRC         0x03  // Activates CRC coprocessor
#define PCD_Transmit        0x04  // Transmits data from FIFO buffer
#define PCD_NoCmdChange     0x07  // No command change, used to modify CommandReg
#define PCD_Receive         0x08  // Activates receiver circuits
#define PCD_Transceive      0x0C  // Transmits data from FIFO and activates receiver
#define PCD_MFAuthent       0x0E  // Performs MIFARE standard authentication
#define PCD_SoftReset       0x0F  // Resets MFRC522

/* ============================================================================
 * PICC (Proximity Integrated Circuit Card) COMMANDS
 * ============================================================================ */

#define PICC_REQIDL         0x26  // Request command, Type A (idle cards)
#define PICC_REQALL         0x52  // Wake-Up command, Type A (all cards)
#define PICC_REQA           0x26  // Alias for REQIDL
#define PICC_WUPA           0x52  // Alias for REQALL
#define PICC_ANTICOLL_CL1   0x93  // Anti-collision/Select, Cascade Level 1
#define PICC_ANTICOLL_CL2   0x95  // Anti-collision/Select, Cascade Level 2
#define PICC_ANTICOLL_CL3   0x97  // Anti-collision/Select, Cascade Level 3
#define PICC_SEL_CL1        0x93  // Alias for ANTICOLL_CL1
#define PICC_HLTA           0x50  // Halt command
#define PICC_MF_AUTH_KEY_A  0x60  // MIFARE Classic authentication with Key A
#define PICC_MF_AUTH_KEY_B  0x61  // MIFARE Classic authentication with Key B
#define PICC_MF_READ        0x30  // MIFARE Classic read block
#define PICC_MF_WRITE       0xA0  // MIFARE Classic write block

/* ============================================================================
 * CORE FUNCTION PROTOTYPES
 * ============================================================================ */

/**
 * @brief Initialize the RC522 device
 * @param handle Pointer to RC522 handle structure (must be pre-initialized with HW functions)
 * @return STATUS_OK on success, STATUS_ERROR on failure
 */
uint8_t RC522_Init(RC522_Handle_t *handle);

/**
 * @brief Perform soft reset of RC522
 * @param handle Pointer to RC522 handle structure
 */
void RC522_Reset(RC522_Handle_t *handle);

/**
 * @brief Turn on the antenna
 * @param handle Pointer to RC522 handle structure
 */
void RC522_AntennaOn(RC522_Handle_t *handle);

/**
 * @brief Turn off the antenna
 * @param handle Pointer to RC522 handle structure
 */
void RC522_AntennaOff(RC522_Handle_t *handle);

/**
 * @brief Get the version of the RC522 chip
 * @param handle Pointer to RC522 handle structure
 * @return Version register value (0x91 or 0x92 for genuine chips)
 */
uint8_t RC522_GetVersion(RC522_Handle_t *handle);

/**
 * @brief Set bit mask in a register (OR operation)
 * @param handle Pointer to RC522 handle structure
 * @param reg Register address
 * @param mask Bit mask to set
 */
void RC522_SetBitMask(RC522_Handle_t *handle, uint8_t reg, uint8_t mask);

/**
 * @brief Clear bit mask in a register (AND NOT operation)
 * @param handle Pointer to RC522 handle structure
 * @param reg Register address
 * @param mask Bit mask to clear
 */
void RC522_ClearBitMask(RC522_Handle_t *handle, uint8_t reg, uint8_t mask);

/**
 * @brief Send REQA (Request Type A) command to detect cards
 * @param handle Pointer to RC522 handle structure
 * @param atqa Buffer to store ATQA response (2 bytes)
 * @return STATUS_OK if card detected, STATUS_TIMEOUT if no card, STATUS_ERROR on error
 */
uint8_t RC522_Request(RC522_Handle_t *handle, uint8_t *atqa);

/**
 * @brief Perform anticollision to get card UID
 * @param handle Pointer to RC522 handle structure
 * @param uid Buffer to store UID + BCC (5 bytes for single size UID)
 * @return STATUS_OK on success, STATUS_ERROR or STATUS_TIMEOUT on failure
 */
uint8_t RC522_Anticollision(RC522_Handle_t *handle, uint8_t *uid);

/**
 * @brief Read 4-byte UID from card
 * @param handle Pointer to RC522 handle structure
 * @param uid Buffer to store 4-byte UID
 * @return STATUS_OK on success, STATUS_ERROR on failure
 */
uint8_t RC522_ReadUID(RC522_Handle_t *handle, uint8_t *uid);

/**
 * @brief Wait for card detection
 * @param handle Pointer to RC522 handle structure
 * @param pollInterval_ms Polling interval in milliseconds
 * @param timeout_ms Timeout in milliseconds
 * @return STATUS_OK when card is detected
 */
uint8_t RC522_WaitForCard(RC522_Handle_t *handle, uint32_t pollInterval_ms, uint32_t timeout_ms);

/**
 * @brief Wait for card removal
 * @param handle Pointer to RC522 handle structure
 * @param pollInterval_ms Polling interval in milliseconds
 * @param timeout_ms Timeout in milliseconds
 * @return STATUS_OK when card is removed
 */
uint8_t RC522_WaitForCardRemoval(RC522_Handle_t *handle, uint32_t pollInterval_ms , uint32_t timeout_ms);

/**
 * @brief Check if a card is present
 * @param handle Pointer to RC522 handle structure
 * @return STATUS_OK if card present, STATUS_TIMEOUT if no card
 */
uint8_t RC522_IsCardPresent(RC522_Handle_t *handle);

/* ============================================================================
 * HIGH-LEVEL CONVENIENCE FUNCTIONS
 * ============================================================================ */

/**
 * @brief Complete initialization: hardware setup + RC522 chip initialization
 * @param handle Pointer to RC522 handle (will be fully initialized)
 * @param stm32Context Pointer to STM32-specific hardware context
 * @return STATUS_OK on success, STATUS_ERROR on failure
 * @note This combines RC522_Wrapper_HardwareInit() and RC522_Init()
 */
uint8_t RC522_FullInit(RC522_Handle_t *handle, RC522_STM32_Context_t *stm32Context);

/**
 * @brief Convenience function: Wait for card and read UID
 * @param handle Pointer to RC522 handle
 * @param uid Buffer to store 4-byte UID
 * @return STATUS_OK on success
 */
uint8_t RC522_WaitAndReadUID(RC522_Handle_t *handle, uint8_t *uid);

/**
 * @brief Convenience function: Complete card detection cycle
 * @param handle Pointer to RC522 handle
 * @param uid Buffer to store 4-byte UID
 * @return STATUS_OK on success
 * @note Waits for card, reads UID, waits for removal
 */
uint8_t RC522_DetectionCycle(RC522_Handle_t *handle, uint8_t *uid);

/**
 * @brief Convenience function: Wait for card and read UID without waiting for removal
 * @param handle Pointer to RC522 handle
 * @param uid Buffer to store 4-byte UID
 * @return STATUS_OK on success
 * @note Waits for card, reads UID, does NOT wait for removal
 */
uint8_t RC522_DetectionNonCycle(RC522_Handle_t *handle, uint8_t *uid);

#endif /* RC522_H */