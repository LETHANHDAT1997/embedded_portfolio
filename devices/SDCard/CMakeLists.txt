add_library(SDCard_Device STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sdcard_device.c
)

target_include_directories(SDCard_Device PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(SDCard_Device PRIVATE Lib_Platform)
