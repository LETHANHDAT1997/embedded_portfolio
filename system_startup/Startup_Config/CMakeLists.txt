# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_Startup_Config
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/WeAct_STM32446/src/startup_stm32f446xx.s
        ${CMAKE_CURRENT_SOURCE_DIR}/WeAct_STM32446/src/system_stm32f4xx.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_Startup_Config 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Startup_Config".
# Bất kỳ target nào liên kết với "Lib_Startup_Config" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_Startup_Config
    PUBLIC
    ${LIB_PLATFORM_NAME}
)