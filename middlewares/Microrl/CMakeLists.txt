# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_Microrl
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/microrl.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stm32f446_hal_port.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_Microrl 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Microrl".
# Bất kỳ target nào liên kết với "Lib_Microrl" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_Microrl
    PUBLIC
    Lib_Platform
)