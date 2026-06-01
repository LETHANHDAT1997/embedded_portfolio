#include "sdcard_device.h"
#include "weact_stm32446.h" // Nối với platform BSP

bool SDCard_Device_Init(void)
{
    // BSP_SD_Init trả về 0 khi thành công (MSD_OK)
    return (BSP_SD_Init() == 0);
}

bool SDCard_Device_IsPresent(void)
{
    // BSP_SD_DETECT_IS_DETECTED trả về true/false dựa trên trạng thái chân GPIO dò thẻ SD
    return (BSP_SD_DETECT_IS_DETECTED() != false);
}
