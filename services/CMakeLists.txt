# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(${LIB_SERVICES_NAME} INTERFACE)

target_include_directories(${LIB_SERVICES_NAME} INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

if(USE_ORIENTATION_SENSOR STREQUAL "ON")
    add_subdirectory(Orientation_Sensor)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_Orientation_Sensor)
endif()

if(USE_SD_CARD STREQUAL "ON")
    add_subdirectory(SDCard_Drive)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_SDCard_Drive)
endif()

# add_subdirectory(USB_Drive)
if(USE_USB_DRIVE STREQUAL "ON")
    add_subdirectory(USB_Drive)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_USB_Drive)
endif()

if(USE_RADIO STREQUAL "ON")
    add_subdirectory(Radio_Module)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_Radio_Module)
endif()

if(USE_RFID STREQUAL "ON")
    add_subdirectory(RFID_Module)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_RFID_MODULE)
endif()

if(USE_SHA256_ECDSA_P256_AES_128_CCM STREQUAL "ON")
    add_subdirectory(SHA256_ECDSA_P256_AES_128_CCM_Encryption)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Services".
    target_link_libraries(${LIB_SERVICES_NAME} INTERFACE Lib_SHA256_ECDSA_P256_AES_128_CCM_Encryption)
endif()