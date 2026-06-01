#ifndef __USB_HOST_DEVICE_H
#define __USB_HOST_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t idVendor;
    uint16_t idProduct;
    uint8_t  bDeviceClass;
} USB_Host_DeviceInfo_t;

/**
 * @brief Initialize physical USB Host peripheral
 * @return true if initialization succeeded, false otherwise
 */
bool USB_Host_Device_Init(void);

/**
 * @brief Pump the background USB Host process (calls USBH_Process)
 */
void USB_Host_Device_Process(void);

/**
 * @brief Check if a USB device is physically connected
 * @return true if connected, false otherwise
 */
bool USB_Host_Device_IsConnected(void);

/**
 * @brief Check if the connected USB device class driver is active and ready
 * @return true if ready, false otherwise
 */
bool USB_Host_Device_IsClassActive(void);

/**
 * @brief Get the hardware information (VID, PID, Class) of the connected USB device
 * @param pInfo Pointer to the struct to copy information into
 */
void USB_Host_Device_GetInfo(USB_Host_DeviceInfo_t *pInfo);

#endif /* __USB_HOST_DEVICE_H */
