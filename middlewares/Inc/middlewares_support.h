#ifndef __MIDDLEWARES_SUPPORT_H
#define __MIDDLEWARES_SUPPORT_H

#include "platform_support.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_FATFS
    #include "ff.h"
    #include "ff_gen_drv.h"
#endif

#ifdef USE_MICRORL
    #include "microrl.h"
#endif

#ifdef USE_MCUBOOT
    #include "bootutil/bootutil.h"
    #include "bootutil/image.h"
    #include "flash_layout.h"
    #include "app_dfu.h"
    #include "mcuboot_config/mcuboot_config.h"
#endif

#ifdef USE_TINYCRYPT
    #include "tinycrypt.h"
#endif

#ifdef __cplusplus
}
#endif

#endif // __MIDDLEWARES_SUPPORT_H