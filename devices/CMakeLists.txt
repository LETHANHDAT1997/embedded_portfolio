# Tạo thư viện bằng các mã nguồn bên trong thư mục Core
add_library(${LIB_DEVICES_NAME} INTERFACE)

target_include_directories(${LIB_DEVICES_NAME} INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# ---------------------------------------------------------------Thêm các thư mục con chứa driver --------------------------------------------------------------- #
if(USE_HMC5883L STREQUAL "ON")
    add_subdirectory(HMC5883L)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE HMC5883L)
endif()

if(USE_MPU6050 STREQUAL "ON")
    add_subdirectory(MPU6050)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE MPU6050)
endif()

if(USE_QMC5883L STREQUAL "ON")
    add_subdirectory(QMC5883L)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE QMC5883L)
endif()

if(USE_RF24L01 STREQUAL "ON")
    add_subdirectory(RF24L01)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE RF24L01)
endif()

if(USE_RC522 STREQUAL "ON")
    add_subdirectory(RC522)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE RC522)
endif()

if(USE_DHT22 STREQUAL "ON")
    add_subdirectory(DHT22)
    # Thêm các thư mục header cần thiết vào thư viện Lib_Devices
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE DHT22)
endif()

if(USE_SDCARD_DEV STREQUAL "ON")
    add_subdirectory(SDCard)
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE SDCard_Device)
endif()

if(USE_USB_HOST_DEV STREQUAL "ON")
    add_subdirectory(USB_Host)
    target_link_libraries(${LIB_DEVICES_NAME} INTERFACE USB_Host_Device)
endif()
