/**
 * @file RC522.c
 * @brief Hardware-independent MFRC522 RFID reader driver implementation
 */

#include "rc522.h"
#include "system_log.h"  // For logging macros

/* ============================================================================
 * PRIVATE HELPER FUNCTIONS
 * ============================================================================ */

/**
 * @brief Read a register value
 */
static inline uint8_t ReadReg(RC522_Handle_t *handle, uint8_t reg) 
{
    uint8_t value = 0;
    handle->readReg(reg, &value);
    return value;
}

/**
 * @brief Write a register value
 */
static inline void WriteReg(RC522_Handle_t *handle, uint8_t reg, uint8_t value) 
{
    handle->writeReg(reg, value);
}

/* ============================================================================
 * CORE PUBLIC FUNCTIONS
 * ============================================================================ */

uint8_t RC522_Init(RC522_Handle_t *handle) 
{
    if  (   !handle || !handle->readReg || !handle->writeReg || 
            !handle->delay || !handle->getTick
        )
    {
        return STATUS_ERROR;
    }

    // Perform soft reset
    RC522_Reset(handle);

    // Clear all interrupts
    WriteReg(handle, PCD_ComIrqReg, 0x7F);
    WriteReg(handle, PCD_DivIrqReg, 0x7F);

    // Flush FIFO buffer
    WriteReg(handle, PCD_FIFOLevelReg, 0x80);

    // Configure timer for ~25ms timeout
    WriteReg(handle, PCD_TModeReg, 0x80);       // Timer starts immediately
    WriteReg(handle, PCD_TPrescalerReg, 0xA9);  // 80kHz timer clock
    WriteReg(handle, PCD_TReloadRegH, 0x03);    // Reload value high byte
    WriteReg(handle, PCD_TReloadRegL, 0xE8);    // Reload value low byte (1000 ticks)

    // Configure RF settings
    WriteReg(handle, PCD_TxAutoReg, 0x40);      // 100% ASK modulation
    WriteReg(handle, PCD_RFCfgReg, 0x7F);       // Maximum receiver gain (48dB)
    WriteReg(handle, PCD_DemodReg, 0x4D);       // Enhanced sensitivity for clones

    // Enable antenna
    RC522_AntennaOn(handle);
    handle->delay(10);  // Allow RF field to stabilize

    // Verify initialization by reading version
    uint8_t version = RC522_GetVersion(handle);
    if (version == 0x00 || version == 0xFF) 
    {
        return STATUS_ERROR;  // Communication failure
    }

    return STATUS_OK;
}

void RC522_Reset(RC522_Handle_t *handle) 
{
    WriteReg(handle, PCD_CommandReg, PCD_SoftReset);
    handle->delay(50);  // Wait for reset to complete
}

void RC522_AntennaOn(RC522_Handle_t *handle) 
{
    uint8_t value = ReadReg(handle, PCD_TxControlReg);
    if (!(value & 0x03)) 
    {
        RC522_SetBitMask(handle, PCD_TxControlReg, 0x03);
    }
}

void RC522_AntennaOff(RC522_Handle_t *handle) 
{
    RC522_ClearBitMask(handle, PCD_TxControlReg, 0x03);
}

uint8_t RC522_GetVersion(RC522_Handle_t *handle) 
{
    return ReadReg(handle, PCD_VersionReg);
}

void RC522_SetBitMask(RC522_Handle_t *handle, uint8_t reg, uint8_t mask) 
{
    uint8_t value = ReadReg(handle, reg);
    WriteReg(handle, reg, value | mask);
}

void RC522_ClearBitMask(RC522_Handle_t *handle, uint8_t reg, uint8_t mask) 
{
    uint8_t value = ReadReg(handle, reg);
    WriteReg(handle, reg, value & (~mask));
}

uint8_t RC522_Request(RC522_Handle_t *handle, uint8_t *atqa) 
{
    // Reset RF field for better detection
    RC522_AntennaOff(handle);
    handle->delay(5);
    RC522_AntennaOn(handle);
    handle->delay(5);

    // Clear interrupts and flush FIFO
    WriteReg(handle, PCD_ComIrqReg, 0x7F);
    WriteReg(handle, PCD_FIFOLevelReg, 0x80);

    // Configure for 7-bit frame (REQA command)
    WriteReg(handle, PCD_BitFramingReg, 0x07);

    // Write REQA command to FIFO
    WriteReg(handle, PCD_FIFODataReg, PICC_REQA);
    handle->delay(2);

    // Execute Transceive command
    WriteReg(handle, PCD_CommandReg, PCD_Transceive);
    RC522_SetBitMask(handle, PCD_BitFramingReg, 0x80);  // Start transmission

    // Wait for command completion with timeout
    uint32_t startTick = handle->getTick();
    while ((handle->getTick() - startTick) < 25)  // Subtraction wraps correctly
    {
        uint8_t status2 = ReadReg(handle, PCD_Status2Reg);
        
        if (status2 & 0x01) 
        {  
            // Command complete
            uint8_t errorReg = ReadReg(handle, PCD_ErrorReg);
            
            // Check for errors (protocol, parity, buffer overflow)
            if (errorReg & 0x1D) 
            {
                RC522_AntennaOff(handle);
                handle->delay(5);
                WriteReg(handle, PCD_CommandReg, PCD_Idle);
                return STATUS_ERROR;
            }

            // Check FIFO level (should be 2 bytes for ATQA)
            uint8_t fifoLevel = ReadReg(handle, PCD_FIFOLevelReg);
            if (fifoLevel >= 2) 
            {
                atqa[0] = ReadReg(handle, PCD_FIFODataReg);
                atqa[1] = ReadReg(handle, PCD_FIFODataReg);
                WriteReg(handle, PCD_CommandReg, PCD_Idle);
                handle->delay(2);
                return STATUS_OK;
            }

            RC522_AntennaOff(handle);
            handle->delay(5);
            WriteReg(handle, PCD_CommandReg, PCD_Idle);
            return STATUS_ERROR;
        }
        
        handle->delay(1);
    }

    // Timeout occurred
    RC522_AntennaOff(handle);
    handle->delay(5);
    WriteReg(handle, PCD_CommandReg, PCD_Idle);
    return STATUS_TIMEOUT;
}

uint8_t RC522_Anticollision(RC522_Handle_t *handle, uint8_t *uid) 
{
    // Clear interrupts and flush FIFO
    WriteReg(handle, PCD_ComIrqReg, 0x7F);
    WriteReg(handle, PCD_FIFOLevelReg, 0x80);

    // Configure for full byte frames
    WriteReg(handle, PCD_BitFramingReg, 0x00);

    // Write anticollision command to FIFO
    WriteReg(handle, PCD_FIFODataReg, PICC_SEL_CL1);  // 0x93
    WriteReg(handle, PCD_FIFODataReg, 0x20);           // NVB (Number of Valid Bits)
    handle->delay(2);

    // Execute Transceive command
    WriteReg(handle, PCD_CommandReg, PCD_Transceive);
    RC522_SetBitMask(handle, PCD_BitFramingReg, 0x80);  // Start transmission

    // Wait for command completion with timeout
    uint32_t startTick = handle->getTick();
    while ((handle->getTick() - startTick) < 25)  // Subtraction wraps correctly
    {
        uint8_t status2 = ReadReg(handle, PCD_Status2Reg);
        
        if (status2 & 0x01) 
        {  
            // Command complete
            uint8_t errorReg = ReadReg(handle, PCD_ErrorReg);
            
            // Check for errors
            if (errorReg & 0x1D) 
            {
                RC522_AntennaOff(handle);
                handle->delay(5);
                WriteReg(handle, PCD_CommandReg, PCD_Idle);
                return STATUS_ERROR;
            }

            // Check FIFO level (should be 5 bytes: 4-byte UID + BCC)
            uint8_t fifoLevel = ReadReg(handle, PCD_FIFOLevelReg);
            if (fifoLevel == 5) 
            {
                // Read UID and BCC from FIFO
                for (int i = 0; i < 5; i++) 
                {
                    uid[i] = ReadReg(handle, PCD_FIFODataReg);
                }

                // Verify BCC (Block Check Character)
                uint8_t bccCalc = uid[0] ^ uid[1] ^ uid[2] ^ uid[3];
                if (uid[4] != bccCalc) 
                {
                    RC522_AntennaOff(handle);
                    handle->delay(5);
                    WriteReg(handle, PCD_CommandReg, PCD_Idle);
                    return STATUS_ERROR;
                }

                WriteReg(handle, PCD_CommandReg, PCD_Idle);
                handle->delay(2);
                return STATUS_OK;
            }

            RC522_AntennaOff(handle);
            handle->delay(5);
            WriteReg(handle, PCD_CommandReg, PCD_Idle);
            return STATUS_ERROR;
        }
        
        handle->delay(1);
    }

    // Timeout occurred
    RC522_AntennaOff(handle);
    handle->delay(5);
    WriteReg(handle, PCD_CommandReg, PCD_Idle);
    return STATUS_TIMEOUT;
}

uint8_t RC522_ReadUID(RC522_Handle_t *handle, uint8_t *uid) 
{
    uint8_t rawUid[5];
    
    // Perform anticollision to get UID + BCC
    uint8_t status = RC522_Anticollision(handle, rawUid);
    if (status != STATUS_OK) 
    {
        return status;
    }

    // Copy only the 4-byte UID (exclude BCC at index 4)
    for (int i = 0; i < 4; i++) 
    {
        uid[i] = rawUid[i];
    }

    return STATUS_OK;
}

uint8_t RC522_WaitForCard(RC522_Handle_t *handle, uint32_t pollInterval_ms, uint32_t timeout_ms)
{
    UNUSED(pollInterval_ms);  // Currently not used, but can be implemented for more efficient polling
    uint8_t atqa[2];
    uint32_t deadline = handle->getTick() + timeout_ms;

    while (handle->getTick() < deadline)
    {
        if (RC522_Request(handle, atqa) == STATUS_OK) return STATUS_OK;
        // handle->delay(pollInterval_ms);
    }
    return STATUS_TIMEOUT;
}

uint8_t RC522_WaitForCardRemoval(RC522_Handle_t *handle, uint32_t pollInterval_ms, uint32_t timeout_ms) 
{
    UNUSED(pollInterval_ms);  // Currently not used, but can be implemented for more efficient polling
    uint8_t atqa[2];
    uint32_t deadline = handle->getTick() + timeout_ms;

    while (handle->getTick() < deadline)
    {
        if (RC522_Request(handle, atqa) != STATUS_OK) return STATUS_OK;
        // handle->delay(pollInterval_ms);
    }
    return STATUS_TIMEOUT;
}

uint8_t RC522_IsCardPresent(RC522_Handle_t *handle) 
{
    uint8_t atqa[2];
    return RC522_Request(handle, atqa);
}

/* ============================================================================
 * HIGH-LEVEL CONVENIENCE FUNCTIONS
 * ============================================================================ */

uint8_t RC522_FullInit(RC522_Handle_t *handle, RC522_STM32_Context_t *stm32Context) 
{
    // First initialize hardware layer
    uint8_t status = RC522_Wrapper_HardwareInit(handle, stm32Context);
    if (status != STATUS_OK) 
    {
        //LOG_DEBUG("Hardware init failed!");
        return STATUS_ERROR;
    }

    // Then initialize RC522 chip
    status = RC522_Init(handle);
    if (status != STATUS_OK) 
    {
        //LOG_DEBUG("RC522 Init failed!");
        return STATUS_ERROR;
    }

    // Read and display version
    uint8_t version = RC522_GetVersion(handle);
    if (version != 0x91 && version != 0x92) 
    {
        //LOG_DEBUG("Version: 0x%02X (counterfeit/clone detected)", version);
    } 
    else 
    {
        //LOG_DEBUG("Version: 0x%02X (genuine chip)", version);
    }

    // Verify antenna is on
    uint8_t txCtrl = 0;
    handle->readReg(PCD_TxControlReg, &txCtrl);
    //LOG_DEBUG("TxControlReg: 0x%02X (expect >= 0x03)", txCtrl);

    //LOG_DEBUG("RC522 Full Init complete");
    return STATUS_OK;
}

uint8_t RC522_WaitAndReadUID(RC522_Handle_t *handle, uint8_t *uid) 
{
    // Wait for card detection
    //LOG_DEBUG("Waiting for card...");
    if (RC522_WaitForCard(handle, 100, 100) != STATUS_OK) 
    {
        return STATUS_ERROR;
    }
    //LOG_DEBUG("Card detected");

    // Read UID
    uint8_t status = RC522_ReadUID(handle, uid);
    if (status != STATUS_OK) 
    {
        //LOG_DEBUG("Failed to read UID");
        return STATUS_ERROR;
    }

    //LOG_DEBUG("Card UID: %02X %02X %02X %02X", uid[0], uid[1], uid[2], uid[3]);
    return STATUS_OK;
}

uint8_t RC522_DetectionCycle(RC522_Handle_t *handle, uint8_t *uid) 
{
    // Wait for card and read UID
    uint8_t status = RC522_WaitAndReadUID(handle, uid);
    if (status != STATUS_OK) 
    {
        return STATUS_ERROR;
    }

    // Wait for card removal
    //LOG_DEBUG("Waiting for card removal...");
    if (RC522_WaitForCardRemoval(handle, 100, 100) != STATUS_OK) 
    {
        return STATUS_ERROR;
    }
    //LOG_DEBUG("Card removed");

    return STATUS_OK;
}

uint8_t RC522_DetectionNonCycle(RC522_Handle_t *handle, uint8_t *uid) 
{
    // Wait for card and read UID
    uint8_t status = RC522_WaitAndReadUID(handle, uid);
    if (status != STATUS_OK) 
    {
        return STATUS_ERROR;
    }

    return STATUS_OK;
}