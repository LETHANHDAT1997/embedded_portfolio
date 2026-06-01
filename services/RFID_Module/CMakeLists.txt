# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_RFID_MODULE
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/rfid_module.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_RFID_MODULE 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_RFID_MODULE".
# Bất kỳ target nào liên kết với "Lib_RFID_MODULE" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_RFID_MODULE
    PUBLIC
    ${LIB_DEVICES_NAME}
    ${LIB_SYSTEM_STARTUP_NAME}
)