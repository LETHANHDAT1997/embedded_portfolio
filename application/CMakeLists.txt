if(USE_APPLICATION STREQUAL "BootLoader_Test")
    # Tạo một thư viện OBJECT để nhóm các module ứng dụng
    add_library(
            ${LIB_APPLICATION_NAME}
            OBJECT
            ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_Test/src/main.c
            ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_Test/src/system_utility_bootloader.c
    )

    # Liên kết thư viện nền tảng vào thư viện ứng dụng
    target_link_libraries(${LIB_APPLICATION_NAME} PRIVATE 
        ${LIB_SERVICES_NAME}
    )

    # Cung cấp đường dẫn include công khai cho thư viện Application
    target_include_directories(
        ${LIB_APPLICATION_NAME} 
        PUBLIC  
        ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_Test/inc
    )

elseif(USE_APPLICATION STREQUAL "BootLoader_TinyCrypt_Test")
    # Tạo một thư viện OBJECT cho BootLoader_TinyCrypt_Test
    add_library(
            ${LIB_APPLICATION_NAME}
            OBJECT
            ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_TinyCrypt_Test/src/main.c
            ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_TinyCrypt_Test/src/system_utility_bootloader.c
    )

    # Liên kết thư viện nền tảng vào thư viện ứng dụng
    target_link_libraries(${LIB_APPLICATION_NAME} PRIVATE 
        ${LIB_SERVICES_NAME}
    )

    # Cung cấp đường dẫn include công khai cho thư viện Application
    target_include_directories(
        ${LIB_APPLICATION_NAME} 
        PUBLIC  
        ${CMAKE_CURRENT_SOURCE_DIR}/BootLoader_TinyCrypt_Test/inc
    )

elseif(USE_APPLICATION STREQUAL "FreeRTOS_Test")
    # Thêm định nghĩa để sử dụng FreeRTOS
    add_library(    
            ${LIB_APPLICATION_NAME}
            OBJECT
            ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_Test/src/main.c
            ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_Test/src/system_utility_app_freertos.c
            ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_Test/src/Application_Process.c
    )

    # Liên kết thư viện nền tảng vào thư viện ứng dụng
    target_link_libraries(${LIB_APPLICATION_NAME} PRIVATE 
        ${LIB_SERVICES_NAME}
    )

    # Cung cấp đường dẫn include công khai cho thư viện Application
    target_include_directories(
        ${LIB_APPLICATION_NAME} 
        PUBLIC  
        ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_Test/inc
    )

else()
    # Tạo một thư viện OBJECT để nhóm các module ứng dụng
    add_library(
            ${LIB_APPLICATION_NAME}
            OBJECT
            ${CMAKE_CURRENT_SOURCE_DIR}/BareMetal_Test/src/main.c
            ${CMAKE_CURRENT_SOURCE_DIR}/BareMetal_Test/src/system_utility_baremetal.c
            ${CMAKE_CURRENT_SOURCE_DIR}/BareMetal_Test/src/Application_Process.c
    )

    # Liên kết thư viện nền tảng vào thư viện ứng dụng
    target_link_libraries(${LIB_APPLICATION_NAME} PRIVATE 
        ${LIB_SERVICES_NAME}
    )

    # Cung cấp đường dẫn include công khai cho thư viện Application
    target_include_directories(
        ${LIB_APPLICATION_NAME} 
        PUBLIC  
        ${CMAKE_CURRENT_SOURCE_DIR}/BareMetal_Test/inc
    )

endif()
