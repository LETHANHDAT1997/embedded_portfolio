# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_System_Manager
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/system_manager.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/system_log.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_System_Manager
target_include_directories(
    Lib_System_Manager 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(Lib_System_Manager
    PUBLIC
    ${LIB_PLATFORM_NAME}
    ${LIB_LIBRARIES_NAME}
    ${LIB_MIDDLEWARES_NAME}
)