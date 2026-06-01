#include "usb_host_device.h"
#include "usb_host.h"   // Tầng platform BSP
#include "usbh_core.h"  // Tầng platform USB Host Core Library
#include <string.h>

extern USBH_HandleTypeDef hUsbHostFS;
extern ApplicationTypeDef Appli_state;

bool USB_Host_Device_Init(void)
{
    // Khởi tạo phần cứng thông qua BSP
    return BSP_USB_HOST_Init();
}

void USB_Host_Device_Process(void)
{
    // Bơm gói xử lý nền USBH_Process thông qua BSP
    BSP_USB_HOST_Process();
}

bool USB_Host_Device_IsConnected(void)
{
    // Thiết bị được kết nối vật lý
    return (Appli_state >= APPLICATION_START && Appli_state != APPLICATION_DISCONNECT);
}

bool USB_Host_Device_IsClassActive(void)
{
    // Thiết bị đã Enumeration thành công và Active Class Driver (sẵn sàng làm việc)
    return (Appli_state == APPLICATION_READY);
}

void USB_Host_Device_GetInfo(USB_Host_DeviceInfo_t *pInfo)
{
    if (pInfo != NULL)
    {
        memset(pInfo, 0, sizeof(USB_Host_DeviceInfo_t));
        
        // Trích xuất VID và PID từ mô tả thiết bị
        pInfo->idVendor  = hUsbHostFS.device.DevDesc.idVendor;
        pInfo->idProduct = hUsbHostFS.device.DevDesc.idProduct;

        // Trích xuất Class Code
        uint8_t devClass = hUsbHostFS.device.DevDesc.bDeviceClass;
        if (devClass == 0 && hUsbHostFS.device.CfgDesc.bNumInterfaces > 0)
        {
            // Nếu Device Class = 0, thông số Class sẽ nằm ở Interface Descriptor đầu tiên
            devClass = hUsbHostFS.device.CfgDesc.Itf_Desc[0].bInterfaceClass;
        }
        pInfo->bDeviceClass = devClass;
    }
}
