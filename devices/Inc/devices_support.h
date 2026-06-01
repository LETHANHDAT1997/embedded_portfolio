#ifndef __DEVICES_SUPPORT_H
#define __DEVICES_SUPPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_DHT22
    #include "dht22.h"
#endif
#ifdef USE_HMC5883L
    #include "hmc5883l.h"
#endif
#ifdef USE_MPU6050
    #include "mpu6050.h"
#endif
#ifdef USE_QMC5883L
    #include "qmc5883l.h"
#endif
#ifdef USE_RC522
    #include "rc522.h"
#endif
#ifdef USE_RF24L01
    #include "RF24L01.h"
#endif
#ifdef USE_SDCARD_DEV
    #include "sdcard_device.h"
#endif
#ifdef USE_USB_HOST_DEV
    #include "usb_host_device.h"
#endif

#ifdef __cplusplus
}
#endif

#endif // DEVICES_SUPPORT_H