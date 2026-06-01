add_library(USB_Host_Device STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/usb_host_device.c
)

target_include_directories(USB_Host_Device PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(USB_Host_Device PRIVATE ${LIB_PLATFORM_NAME})
