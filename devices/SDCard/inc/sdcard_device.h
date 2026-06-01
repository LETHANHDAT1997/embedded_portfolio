#ifndef __SDCARD_DEVICE_H
#define __SDCARD_DEVICE_H

#include <stdbool.h>

/**
 * @brief Initialize physical SD Card peripheral
 * @return true if initialization succeeded, false otherwise
 */
bool SDCard_Device_Init(void);

/**
 * @brief Check if SD Card is physically inserted
 * @return true if card is present, false otherwise
 */
bool SDCard_Device_IsPresent(void);

#endif /* __SDCARD_DEVICE_H */
