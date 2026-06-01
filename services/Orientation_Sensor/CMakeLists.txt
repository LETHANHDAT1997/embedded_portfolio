# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_Orientation_Sensor
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Orientation_Sensor.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_Orientation_Sensor 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Orientation_Sensor".
# Bất kỳ target nào liên kết với "Lib_Orientation_Sensor" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_Orientation_Sensor
    PUBLIC
    ${LIB_DEVICES_NAME}
    ${LIB_SYSTEM_STARTUP_NAME}
    ${LIB_LIBRARIES_NAME}
)