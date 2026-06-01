#ifndef __SERVICES_SUPPORT_H
#define __SERVICES_SUPPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_ORIENTATION_SENSOR
    #include "Orientation_Sensor.h"
#endif

#ifdef USE_SD_CARD
    #include "sd_fatfs.h"
#endif

#ifdef USE_USB_DRIVE
    #include "usbh_fatfs.h"
#endif

#ifdef USE_RFID
    #include "rfid_module.h"
#endif

#ifdef USE_RADIO
    #include "radio_module.h"
#endif

#ifdef USE_SHA256_ECDSA_P256_AES_128_CCM
    #include "SHA256_ECDSA_P256_AES_128_CCM_Encryption.h"
#endif

#ifdef __cplusplus
}
#endif

#endif // __SERVICES_SUPPORT_H