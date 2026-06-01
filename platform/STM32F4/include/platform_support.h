#ifndef __PLATFORM_SUPPORT_H
#define __PLATFORM_SUPPORT_H
#ifdef __cplusplus
 extern "C" {
#endif

#ifdef STM32F446xx
    #include "weact_stm32446.h"
    #include "usbh_core.h"
    #include "usbh_msc.h"
    #include "usb_host.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* __PLATFORM_SUPPORT_H */
