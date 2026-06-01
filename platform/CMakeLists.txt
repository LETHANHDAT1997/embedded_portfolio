# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        ${LIB_PLATFORM_NAME}
        STATIC
        # Thêm các file nguồn C trong thư viện STM32F4xx_HAL_Driver cần thiết vào thư viện
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_spi.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_hcd.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_usb.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_sdmmc.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_sd.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_mmc.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c
        STM32F4/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_iwdg.c

        # Thêm các file nguồn C trong thư viện STM32_USB_Host_Library cần thiết vào thư viện
        STM32F4/STM32_USB_Host_Library/Core/Src/usbh_core.c
        STM32F4/STM32_USB_Host_Library/Core/Src/usbh_ctlreq.c
        STM32F4/STM32_USB_Host_Library/Core/Src/usbh_ioreq.c
        STM32F4/STM32_USB_Host_Library/Core/Src/usbh_pipes.c
        STM32F4/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc.c
        STM32F4/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc_bot.c
        STM32F4/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc_scsi.c

        # Thêm các file nguồn C trong thư viện BSP cần thiết vào thư viện
        # STM32F4/BSP/WeAct_STM32446/src/startup_stm32f446xx.s
        STM32F4/BSP/WeAct_STM32446/src/stm32f4xx_it.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32f446_UART.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_GPIO.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_I2C.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_SDIO.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_SPI.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_SystemClock.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_TIM.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_USBH_Config.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32446_USBH.c
        STM32F4/BSP/WeAct_STM32446/src/syscalls.c
        STM32F4/BSP/WeAct_STM32446/src/sysmem.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32f446_Flash.c
        STM32F4/BSP/WeAct_STM32446/src/weact_stm32f446_IWDT.c
)

# Thêm các file nguồn C trong thư viện FreeRTOS cần thiết vào thư viện (nếu USE_FREERTOS được bật)
if(USE_FREERTOS STREQUAL "ON")
    target_sources(${LIB_PLATFORM_NAME} PRIVATE
        STM32F4/BSP/WeAct_STM32446/src/stm32f4xx_hal_timebase_tim.c
        STM32F4/RTOS/FreeRTOS/Source/croutine.c
        STM32F4/RTOS/FreeRTOS/Source/event_groups.c
        STM32F4/RTOS/FreeRTOS/Source/freertos.c
        STM32F4/RTOS/FreeRTOS/Source/list.c
        STM32F4/RTOS/FreeRTOS/Source/queue.c
        STM32F4/RTOS/FreeRTOS/Source/stream_buffer.c
        STM32F4/RTOS/FreeRTOS/Source/tasks.c
        STM32F4/RTOS/FreeRTOS/Source/timers.c
        STM32F4/RTOS/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c
        STM32F4/RTOS/FreeRTOS/Source/portable/MemMang/heap_4.c
        STM32F4/RTOS/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c
    )
    
    # Thêm include directories cho FreeRTOS
    target_include_directories(${LIB_PLATFORM_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/RTOS/FreeRTOS/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/RTOS/FreeRTOS/Include/CMSIS_RTOS_V2
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/RTOS/FreeRTOS/Source/portable/GCC/ARM_CM4F
    )
endif()

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    ${LIB_PLATFORM_NAME} 
    PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/include
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/CMSIS/Device/ST/STM32F4xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/STM32F4xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/STM32F4xx_HAL_Driver/Inc/Legacy
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/STM32_USB_Host_Library/Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/STM32_USB_Host_Library/Class/MSC/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F4/BSP/WeAct_STM32446/inc
)

# target_compile_definitions(Lib_Drivers PUBLIC 
# 	USE_HAL_DRIVER 
# 	STM32F407xx
# )