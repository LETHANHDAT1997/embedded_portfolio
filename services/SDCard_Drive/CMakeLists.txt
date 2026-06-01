# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_SDCard_Drive
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sd_diskio.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sd_fatfs.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_SDCard_Drive 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_SDCard_Drive".
# Bất kỳ target nào liên kết với "Lib_SDCard_Drive" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_SDCard_Drive
    PUBLIC
    ${LIB_MIDDLEWARES_NAME}
    ${LIB_SYSTEM_STARTUP_NAME}
    ${LIB_DEVICES_NAME}
)