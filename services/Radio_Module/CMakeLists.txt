# Tạo thư viện bằng các mã nguồn bên trong thư mục Radio_Module
add_library(
        Lib_Radio_Module
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/radio_module.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Radio_Module
target_include_directories(
    Lib_Radio_Module 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Radio_Module".
# Bất kỳ target nào liên kết với "Lib_Radio_Module" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_Radio_Module
    PUBLIC
    ${LIB_DEVICES_NAME}
    ${LIB_SYSTEM_STARTUP_NAME}
)
